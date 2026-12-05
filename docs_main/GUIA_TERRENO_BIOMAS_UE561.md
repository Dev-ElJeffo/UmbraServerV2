# GUIA — Terreno por biomas (UE 5.6.1)

Material de landscape gerado por script a partir de um JSON de biomas. Cada bioma tem 4 camadas pintáveis e uma rocha que aparece sozinha nas encostas. Para adicionar um bioma, basta editar o JSON e rodar os scripts; ninguém liga fio no grafo.

## Objetivo

- Novo level de mundo (substituto futuro do `Lvl_Tutorial_`), com landscape de **8 km** e vários biomas no mesmo landscape.
- Texturas do pack em `/Game/Maps/NewLevel/textures` (fontes em `D:\UmbraArt\textures`), empacotadas em 3 mapas por camada.
- Sem mudança de protocolo, servidor, PHP ou Manager.

## Peças

| Peça | Path | O que faz |
|------|------|-----------|
| Config | `tools/ue/terrain_biomes.json` | Biomas, camadas (categoria + número da variação), tiling, rocha, `enabled` |
| Empacotador | `tools/textures/pack_terrain_layers.py` | Gera `T_<Set>_BH/N/ARM.png` em `D:\UmbraArt\terrain\packed\` |
| Gerador UE | `tools/ue/build_terrain_material.py` | Importa as texturas e monta functions, master e MI (roda via MCP) |
| Function de camada | `/Game/Environment/Terrain/Functions/MF_Umbra_TerrainLayer` | Projeção XY em espaço de mundo; **hex-tiling** (Custom HLSL: 3 amostras com deslocamento aleatório por célula hexagonal, sem período visível), brilho macro, contraste da altura |
| Ruído | `/Game/Environment/Terrain/Textures/_Shared/T_Umbra_TerrainNoise` | Ruído tileável gerado pelo empacotador (R macro, G médio, B fino); lido 1× pelo master (brilho macro) e repassado às camadas |
| Function de rocha | `/Game/Environment/Terrain/Functions/MF_Umbra_TerrainRock` | Projeção triplanar (não estica em penhasco) |
| Master | `/Game/Environment/Terrain/Materials/M_Umbra_Landscape` | `LandscapeLayerBlend` em **height blend** desenhado no RVT + rocha automática por bioma (inclinação + altitude) no passe principal |
| Instance | `/Game/Environment/Terrain/Materials/MI_Umbra_Landscape_Mundo` | **Este** vai no landscape; ajustes por parâmetro |
| RVT | `/Game/Environment/Terrain/RVT/RVT_Umbra_Landscape` | Runtime Virtual Texture (BaseColor + Normal + Roughness) com a mistura das camadas já pronta (§5.5) |
| Volume RVT | Actor `RVT_Umbra_Landscape_Volume` no level | Caixa do tamanho do landscape onde o RVT vale; criado pelo gerador |
| Texturas | `/Game/Environment/Terrain/Textures/<Set>/` | `T_<Set>_BH` (cor + altura no alfa), `T_<Set>_N`, `T_<Set>_ARM` |
| Exportador UE | `tools/ue/export_ue_textures.py` + `tools/textures/exr_to_png_blender.py` | Tira do projeto as texturas que já existem no UE (as do `Lvl_Tutorial_`) para o formato do pack (§5.1) |
| LayerInfo | `/Game/Environment/Terrain/LayerInfo/` | Criados por você no painel Paint (passo 2) |

**Mapas empacotados:**

| Textura | Canais | Configuração no UE |
|---------|--------|--------------------|
| `T_<Set>_BH` | RGB = cor, A = altura | sRGB, Default (BC3) |
| `T_<Set>_N` | normal DirectX (como vem do pack) | Normalmap |
| `T_<Set>_ARM` | R = AO, G = roughness (1 − smoothness), B = metallic | Masks, linear |

> O metallic do pack não é confiável (pedra com 0,87 de média), então o material **não** usa o canal B.

**Biomas ligados hoje:** os 9 de 4 papéis (36 camadas + 9 rochas) e o `Classico` (16 camadas + 1 rocha). Várias variações são provisórias e vão ser trocadas (ver §5).

| Bioma | Base | Sec | Solo | Detalhe | Rocha |
|-------|------|-----|------|---------|-------|
| Planicies | Grass 3 | Grass 8 | Mud 6 | Cobble Stone 4 | Cave Wall 10 |
| Floresta | Mystical 2 | Grass 9 | Fall Ground 4 | Roots 8 | Cave Wall 3 |
| Pantano | Swamp 2 | Swamp 5 | Mud 3 | Roots 5 | Cave Wall 3 |
| Montanhas | Snow 1 | Snowy Grass 3 | Snow Ground 5 | Ice 3 | Cave Wall 2 |
| Corrompido | Flesh 7 | Hell 8 | Burned Earth 1 | Skull Floor 1 | Cave Wall 7 |
| Deserto | Sand 3 | Desert 3 | Desert 4 | Volcano 1 | Cave Wall 1 |
| Silenciosas | Grass 17 | Mystical 6 | Ground 2 | Cobble Stone 1 | Cave Wall 4 |
| Costa | Sand 7 | Beach 6 | Beach 1 | Mud 5 | Cave Wall 1 |
| Vulcanico | Burned Earth 2 | Volcano 2 | Lava 4 | Cave Floor 4 | Cave Wall 5 |

Nome de cada camada no landscape: `<Bioma>_<Papel>` (ex.: `Planicies_Base`, `Montanhas_Detalhe`).

**Bioma `Classico` (texturas do `Lvl_Tutorial_`):** papéis livres, uma camada por textura Megascans. Rocha automática: `MS Rock Cliff 1`.

| Camada | Variação | Tile (cm) |
|--------|----------|-----------|
| `Classico_Grama` | MS Lawn Grass 1 | 300 |
| `Classico_GramaSelvagem` | MS Wild Grass 1 | 300 |
| `Classico_Trevo` | MS Clover Grass 1 | 300 |
| `Classico_Samambaia` | MS Wild Ferns 1 | 300 |
| `Classico_Musgo1` | MS Mossy Ground 1 | 300 |
| `Classico_Musgo2` | MS Mossy Ground 2 | 300 |
| `Classico_SoloMusgo` | MS Mossy Soil 1 | 300 |
| `Classico_Leito` | MS Mossy Riverbed 1 | 300 |
| `Classico_SoloArido` | MS Arid Soil 1 | 300 |
| `Classico_Areia` | MS Dry Sand 1 | 300 |
| `Classico_Laje` | MS Flagstone 1 | 300 |
| `Classico_LajeMusgo` | MS Mossy Flagstone 1 | 300 |
| `Classico_Concreto` | MS Concrete 1 | 300 |
| `Classico_Penhasco1` | MS Rock Cliff 1 | 400 |
| `Classico_Penhasco2` | MS Rock Cliff 2 | 400 |
| `Classico_Penhasco3` | MS Rock Cliff 3 | 400 |

> **Ligadas hoje (7):** `Grama`, `Trevo`, `Musgo1`, `SoloMusgo`, `Areia`, `Laje`, `Penhasco1`. As outras 9 estão com `"enabled": false` no JSON: ligar as 16 de uma vez travou a GPU integrada durante a compilação (DXGI_ERROR_DEVICE_RESET, 2026-11-29). Para ligar mais, apague o `"enabled": false` de 3–4 camadas por vez e rode o gerador (§5.3). Camada desligada não aparece no painel Paint, e o que já foi pintado nela volta quando ela for religada.

> Um bioma pode ter **qualquer conjunto de papéis**: cada chave de `"layers"` no JSON vira a camada `<Bioma>_<chave>`. Os 9 biomas originais usam `Base`/`Sec`/`Solo`/`Detalhe`. O limite de 5 camadas pintadas por componente continua valendo (§3), então não misture mais de 5 camadas do `Classico` (ou de qualquer bioma) no mesmo componente.

---

## 0) Pré-requisitos

1. Python 3 com Pillow e numpy (`py -m pip install pillow numpy`).
2. Editor aberto com o MCP EngineWire conectado (o gerador roda pelo MCP).
3. **Máquina com GPU integrada:** ligue os biomas aos poucos. Gerar os 9 de uma vez derrubou o editor por falta de memória de vídeo.

---

## 1) Criar o level de 8 km

1. **File → New Level → Empty Open World** (já vem com World Partition) → **Save As** `/Game/Maps/Lvl_Mundo`.
2. Modo Landscape (**Shift+2**) → aba **Manage** → **New**:
   - **Material:** `MI_Umbra_Landscape_Mundo`
   - **Section Size:** `127x127 Quads`; **Sections Per Component:** `2x2`
   - **Number of Components:** `32 x 32` → **Overall Resolution** `8129 x 8129`
   - **Scale:** `100, 100, 100` (1 m por vértice → 8,1 km de lado)
   - **Enable Edit Layers:** ligado
   - **World Partition Grid Size:** `4` (menos proxies carregados por vez, melhor para a GPU integrada)
3. Para relevo pronto: **Import from File** com heightmap **16 bits, vista de cima, 8129×8129** (PNG/RAW). A arte de referência em perspectiva não serve como heightmap.
4. **Create**.

---

## 2) Criar as camadas (LayerInfo)

O Python do UE 5.6 não consegue gravar o nome do LayerInfo, então essa parte é manual (uma vez por camada):

1. Modo Landscape → aba **Paint** → painel **Target Layers**: aparecem as 8 camadas do material.
2. Em cada camada, clique no **+** → **Weight-Blended Layer (normal)** → salve em `/Game/Environment/Terrain/LayerInfo/` (o nome sugerido `<Camada>_LayerInfo` está ok).
3. Botão direito em `Planicies_Base` → **Fill Layer** (preenche o mundo todo com a base).

---

## 3) Pintar

- **Regra de custo:** no máximo **~4 camadas por componente** (254 m × 254 m). O UE só compila, em cada componente, as camadas pintadas nele: o custo depende do bioma local, não do total.
- **Obrigatório:** Landscape → Details → **Máximo de camadas pintadas por componente = 5**. Cada camada usa 3 texturas e cada rocha de bioma presente mais 3; acima disso o shader do componente passa de **64 SRVs** e o componente cai no material padrão (xadrez). O limite só vale para pintura nova: componente que já estourou precisa de **Clear Layer** nas camadas extras.
- **Rocha:** não se pinta. Ela entra sozinha onde a inclinação passa de `SlopeStart`. A **quantidade** de rocha depende só da inclinação; o **tipo** vem do bioma pintado ali. Onde dois biomas se misturam, as duas rochas se misturam na mesma proporção.
- **Toda área precisa ter alguma camada pintada.** Em pixel sem pintura (peso 0 em tudo, ex.: buraco do pincel) a cor do chão fica indefinida. Na encosta, a rocha de um bioma presente no componente cobre o buraco, mas num componente sem pintura nenhuma não há rocha. Comece com **Fill Layer** de uma `Base` no mapa inteiro (§2.3) e pinte por cima.
- **Encosta = projeção de cima.** As camadas pintadas são projetadas de cima (XY), então numa parede quase vertical elas esticam. Quem cobre a parede é a rocha (triplanar). Se aparecer camada esticada numa encosta pintada, baixe `SlopeStart` ou suba `SlopeSoft` (ver §4).
- **Transição entre biomas:** pinte a borda com as camadas `Base` dos dois lados. O height blend recorta a transição pelo relevo da textura.
- **Sobras do pincel:** pincel com falloff deixa 5–20% de peso de uma camada em volta da pincelada. O `HeightBlend` esconde a maior parte; se aparecerem pontinhos de outra camada, passe **Smooth** (ou pinte de novo com força 1) na área.

## 4) Ajustes na `MI_Umbra_Landscape_Mundo`

| Grupo | Parâmetro | Efeito |
|-------|-----------|--------|
| `00 Global` | `HexContrast` (5) | Nitidez da costura entre as células do hex-tiling: maior = célula mais definida; menor = mistura mais borrada |
| `00 Global` | `SlopeStart` (0,5) | Inclinação em que a rocha começa (0 = plano, 1 = vertical; 0,35 ≈ 50°, 0,5 = 60°, 0,7 ≈ 73°). Maior = mais terreno pintado na subida de morros e na parede de buracos |
| `00 Global` | `SlopeSoft` (0,2) | Largura da transição para a rocha (rocha cheia em `SlopeStart + SlopeSoft`) |
| `00 Global` | `SlopeNoise` (0,2) | Quanto o ruído desloca o início da rocha (0 = borda segue a curva de nível) |
| `00 Global` | `SlopeNoiseCm` (1500) | Tamanho das ondulações da borda da rocha (cm) |
| `00 Global` | `RockEdgeSharp` (3) | Nitidez da borda da rocha (maior = mais seca; ~8 vira linha) |
| `00 Global` | `RockHeightInfl` (1,5) | Quanto o relevo da textura da rocha recorta a borda (≤ 1,6) |
| `00 Global` | `AltitudeStart` (3000) | Altura (cm, Z do mundo) em que a rocha começa a descer para encostas mais suaves: topo de montanha vira pedra |
| `00 Global` | `AltitudeSoft` (3000) | Faixa (cm) até o efeito ficar cheio (cheio em `AltitudeStart + AltitudeSoft`) |
| `00 Global` | `AltitudeSlopeDrop` (0,3) | Quanto o `SlopeStart` desce no alto (0 = desliga; 0,5 = no topo, inclinação 0 já vira pedra) |
| `00 Global` | `DepthStart` (−800) | Altura (cm) abaixo da qual o fundo de buraco/vale vira pedra mais cedo |
| `00 Global` | `DepthSoft` (1500) | Faixa (cm) até o efeito ficar cheio (cheio em `DepthStart − DepthSoft`) |
| `00 Global` | `DepthSlopeDrop` (0,3) | Quanto o `SlopeStart` desce no fundo (0 = desliga) |
| `00 Global` | `HeightBlend` (0,5) | Escala da altura entregue ao height blend. Menor = camada com pouco peso não "fura" a outra em pontinhos; maior = a altura manda mais (1 = comportamento antigo). A transição em 50/50 fica igual |
| `00 Global` | `HeightWeightBias` (1,0) | Soma `peso × bias` à altura de cada camada. Evita o **anel de outra textura** na borda do pincel quando as duas camadas têm altura baixa (neve, areia): sem ele, as duas caem no piso da engine junto com as camadas de peso 0 do componente. Maior = borda mais suave e menos recortada pela altura; 0 = comportamento antigo |
| `00 Global` | `MacroStrength` (0,4) | Variação de brilho em manchas grandes (0 = desliga; 0,4 = ±40%) |
| `00 Global` | `MacroCm` (6000) | Tamanho das manchas de brilho (cm) |
| `NN <Bioma>` | `<Camada>_TileCm` | Tamanho de um ladrilho em cm (padrão 600; rocha 1000) |
| `NN <Bioma>` | `<Camada>_HeightContrast` (3) | Recorte do height blend: maior = borda mais seca; 1 = altura original (borrada) |
| `NN <Bioma>` | `<Camada>_Tint` | Multiplica a cor (acertar tom entre camadas) |
| `NN <Bioma>` | `<Camada>_Roughness` | Multiplica a roughness |
| `NN <Bioma>` | `<Camada>_BH/N/ARM` | Troca a textura sem rodar script |

---

## 5) Trocar texturas (JSON + scripts)

Trocar a textura de uma camada **não apaga a pintura**: o nome da camada (`<Bioma>_<Papel>`) continua o mesmo, só muda o que é desenhado nela.

### 5.1 Onde ficam as fontes

O JSON aponta para uma **variação** do pack pelo texto `"<Categoria> <Número>"`. O empacotador procura em:

```
D:\UmbraArt\textures\<Categoria>\<Categoria>\<Número>\
    <Número>_diffuseOriginal.png   (obrigatório — cor)
    <Número>_normal.bmp            (obrigatório — normal DirectX)
    <Número>_height.bmp            (opcional — sem ele, altura 0,5 e o height blend fica sem recorte)
    <Número>_ao.bmp                (opcional — sem ele, AO 1)
    <Número>_smoothness.bmp        (opcional — sem ele, roughness 0,8)
    <Número>_metallic.bmp          (ignorado pelo material)
```

Exemplo: `"Grass 3"` → `D:\UmbraArt\textures\Grass\Grass\3\3_diffuseOriginal.png`. Extensões aceitas: `.png`, `.bmp`, `.jpg`, `.tga`. Os mapas cinza podem ser RGB (lê o canal R) e de tamanho diferente do diffuse (são redimensionados).

**Textura de fora do pack:** crie uma pasta no mesmo formato, por exemplo `D:\UmbraArt\textures\Custom\Custom\1\`, com os arquivos renomeados para `1_diffuseOriginal.png`, `1_normal.png`, `1_height.png`... e use `"Custom 1"` no JSON. Normal precisa ser **DirectX** (verde para baixo). Se for OpenGL, depois do import marque **Flip Green Channel** na `T_Custom_1_N`.

Para escolher variações, as pranchas de miniaturas estão em `D:\UmbraArt\textures\_pranchas\`.

**Texturas que já estão no projeto UE (ex.: as do `Lvl_Tutorial_`)** — as 16 do material antigo já estão prontas como variações `MS ...`:

| Variação | Origem (`/Game/...`) | Uso sugerido |
|----------|----------------------|--------------|
| `MS Lawn Grass 1` | `Megascans/Surfaces/Lawn_Grass_sbykrep0` | Base de Planícies |
| `MS Wild Grass 1` | `Megascans/Surfaces/Wild_Grass_vboleiclw` | Sec de Planícies |
| `MS Clover Grass 1` | `Megascans/Surfaces/Clover_Patches_On_Grass_sgmkajak` | Sec / variação de grama |
| `MS Wild Ferns 1` | `Megascans/Surfaces/Wild_Grass_And_Ferns_sglhagnk` | Floresta |
| `MS Mossy Ground 1` / `2` | `Megascans/Surfaces/Mossy_Ground_vi1qccumw` / `_vjofbbx` | Floresta / Pântano |
| `MS Mossy Soil 1` | `Megascans/Surfaces/Mossy_Ground_Soil_ujpicaufw` | Solo de Floresta |
| `MS Mossy Riverbed 1` | `Megascans/Surfaces/Mossy_Riverbed_vi2iehemw` | Pântano / margem de rio |
| `MS Arid Soil 1` | `Megascans/Surfaces/Arid_Soil_Ground_wijhbiabw` | Solo / Deserto |
| `MS Dry Sand 1` | `Megascans/Surfaces/Dry_Sand_xfgqfgo` | Deserto / Costa |
| `MS Flagstone 1` / `MS Mossy Flagstone 1` | `Megascans/Surfaces/Flagstone_Floor_*` / `Mossy_Flagstone_Floor_*` | Detalhe (trilhas, ruínas) |
| `MS Concrete 1` | `Megascans/Surfaces/Textured_Concrete_Pavement_wjwibjx` | Detalhe (praças) |
| `MS Rock Cliff 1` / `2` / `3` | `Fab/Megascans/Surfaces/Gouged_Rock_Cliff` / `Layered_Rock_Cliff` / `Mine_Rock_Wall` | `rock` de bioma |

Elas estão na lista `"library"` do JSON (importadas para `/Game/Environment/Terrain/Textures/MS_*` mesmo sem uso). Para usar, basta escrever o nome numa camada ou rocha (§5.2).

Para trazer **outra** textura que já esteja no projeto:
1. Acrescente em `"ue_imports"` do JSON: `"MS Nome 1": {"color": "/Game/.../T_X_D", "normal": "/Game/.../T_X_N", "mask": "/Game/.../T_X_ORDp", "mask_type": "ORDp"}`. Use `"mask_type": "ORM"` para Fab (R AO, G roughness, B metal; a altura sai da luminância da cor); `"ORDp"` para Megascans antigo (B = altura). Ponha o nome também em `"library"`.
2. No editor (via Claude/MCP ou Output Log → Python): `exec(open(r"D:/UmbraServerV2/tools/ue/export_ue_textures.py", encoding="utf-8").read())` → grava em `D:\UmbraArt\textures\_ue_export\<Set>\`.
3. Se saiu `.exr` (Megascans do Bridge guarda a fonte em EXR): `"C:\Program Files\Blender Foundation\Blender 5.2\blender.exe" -b --factory-startup --python tools/textures/exr_to_png_blender.py` (cor linear → sRGB; normal e máscara crus).
4. `py tools/textures/pack_terrain_layers.py` — converte para `D:\UmbraArt\textures\MS Nome\MS Nome\1\` e empacota.
5. Gerador (§5.3).

### 5.2 O que mudar no `tools/ue/terrain_biomes.json`

Cada bioma tem `layers` (4 papéis) e `rock`. Cada valor aceita a forma curta ou a forma com ajustes:

```json
{
  "id": "Planicies",
  "enabled": true,
  "layers": {
    "Base": "Grass 3",
    "Sec": "Grass 8",
    "Solo": "Mud 6",
    "Detalhe": { "set": "Cobble Stone 4", "tile_cm": 350, "height_contrast": 4.0 }
  },
  "rock": { "set": "Cave Wall 10", "tile_cm": 1200 }
}
```

| Campo | Onde | Efeito |
|-------|------|--------|
| `"set"` (ou a string curta) | camada / rocha | Variação do pack (`"<Categoria> <Número>"`) |
| `"tile_cm"` | camada / rocha | Tamanho do ladrilho em cm (padrão `defaults.tile_cm` = 600; rocha `defaults.rock_tile_cm` = 1000) |
| `"height_contrast"` | só camada | Recorte do height blend daquela camada (padrão `defaults.height_contrast`) |
| `defaults.*` | topo do arquivo | Valor inicial dos parâmetros `00 Global` do master (ver §4) |

**Não mude** `id` de bioma nem os nomes dos papéis (`Base`, `Sec`, `Solo`, `Detalhe`) num bioma já pintado: isso renomeia a camada e a pintura dela fica órfã.

### 5.3 Rodar

1. **Empacotar** (no terminal, na raiz do repo):
   ```
   py tools/textures/pack_terrain_layers.py
   ```
   Gera só as variações que ainda não existem em `D:\UmbraArt\terrain\packed\<Set>\`. Se você **substituiu os arquivos** de uma variação que já existia (mesmo nome), use `--force`.
2. **Abra um level SEM landscape** (ex.: `Lvl_TestAuth`, ou **File → New Level → Empty Level** sem salvar). Com o level do mundo aberto, cada nó que o script liga faz o landscape recompilar o material em todos os componentes com o grafo pela metade, e isso estoura a memória de vídeo (o editor caiu assim em 2026-11-29). O script **aborta sozinho** se encontrar um landscape no level aberto.
3. **Gerar o material** (peça ao Claude para rodar via MCP, ou cole no **Output Log → Python** do editor):
   ```python
   UMBRA_TERRAIN_ARGS = {"reimport": False, "functions": False}
   exec(open(r"D:/UmbraServerV2/tools/ue/build_terrain_material.py", encoding="utf-8").read())
   ```

   | Situação | `reimport` | `functions` |
   |----------|-----------|-------------|
   | Trocou para uma variação nova (ainda não importada) | `False` | `False` |
   | Substituiu os arquivos de uma variação já importada (rodou `--force`) | `True` | `False` |
   | Mudou só `tile_cm`/`height_contrast`/`defaults` | `False` | `False` |
   | Mudou o código das functions (pedido ao Claude) | `False` | `"layer"` ou `True` |

   `reimport: True` reimporta **todas** as variações usadas (demora alguns minutos). Variação nova é importada mesmo com `False`.
4. Abra o level do mundo: o landscape compila o material novo uma vez (aguarde a barra de shaders terminar). Confira no viewport e no **Output Log** (`[terrain] M_Umbra_Landscape ok (...)`).
5. **Só trocar texturas ou `tile_cm`** (sem camada/bioma novo), com qualquer level aberto, inclusive o do mundo:
   ```python
   UMBRA_TERRAIN_ARGS = {"mi_only": True}
   exec(open(r"D:/UmbraServerV2/tools/ue/build_terrain_material.py", encoding="utf-8").read())
   ```
   Atualiza só os parâmetros da `MI_Umbra_Landscape_Mundo`, sem recompilar o master (leva alguns minutos para repassar aos 1024 componentes).
6. **Só quando precisar ajustar o RVT/volume** (primeira vez, landscape mudou de tamanho), com o level do mundo aberto:
   ```python
   UMBRA_TERRAIN_ARGS = {"only_level": True}
   exec(open(r"D:/UmbraServerV2/tools/ue/build_terrain_material.py", encoding="utf-8").read())
   ```
   Esse modo não mexe no material, então é leve. Salve o level depois.

### 5.4 Cuidados

- **Override na MI ganha do JSON.** Se você trocou `<Camada>_BH/N/ARM` ou `_TileCm` direto na `MI_Umbra_Landscape_Mundo`, a mudança no JSON não aparece. Clique na **seta de reset** do parâmetro na MI.
- **Teste rápido sem script:** trocar `<Camada>_BH/N/ARM` na MI mostra na hora. Quando gostar, passe para o JSON e resete o parâmetro na MI, para o JSON continuar sendo a fonte.
- **Variação órfã:** a variação que sai do JSON continua em `/Game/Environment/Terrain/Textures/<Set>/`. Pode apagar pelo Content Browser depois de conferir que nada mais usa (botão direito → **Reference Viewer**).
- **GPU integrada:** gerar com os 9 biomas ligados é seguro só com `functions: False` ou `"layer"`. Feche abas de material antes de rodar e **não tire screenshot/captura logo depois** de recompilar (o editor caiu assim com a VRAM estourada). Rode `scalability 0` no console antes.

### 5.5 RVT (Runtime Virtual Texture) — performance

Sem RVT, cada pixel do chão calcula a mistura de até 5 camadas × hex-tiling (3 leituras) × 3 texturas, todo frame. Com RVT, essa mistura é desenhada **uma vez** em páginas de 256 px que ficam em cache; o passe principal só lê o RVT (3 leituras) e calcula a rocha das encostas.

| O quê | Onde |
|-------|------|
| Liga/desliga | `"rvt": {"enabled": true}` no JSON e rodar o gerador (§5.3) |
| Tamanho | `tile_count` 12 (4096 páginas, o máximo) × `tile_size` 2 (256 px) = 1048576 px → ~0,8 cm por pixel em 8 km. Com 10 (~3 cm/px) o chão fica borrado de perto. Só as páginas visíveis ocupam memória |
| Asset | `/Game/Environment/Terrain/RVT/RVT_Umbra_Landscape` (BaseColor + Normal + Roughness) |
| Landscape | **Draw in Virtual Textures** = `RVT_Umbra_Landscape`; **Draw in Main Pass** = `Always` (o gerador ajusta) |
| Volume | Actor `RVT_Umbra_Landscape_Volume`, do tamanho do landscape, sempre carregado (fora do World Partition) |

O que **você** faz depois de rodar o gerador com RVT pela primeira vez:
1. **Salvar o level** (Ctrl+S): o gerador muda o landscape e cria o volume, mas não salva o level.
2. Conferir no **Outliner** que existe `RVT_Umbra_Landscape_Volume`. O gerador dá ao volume a **altura máxima que o heightmap alcança** (±256 m × escala Z, ou seja −26600 a +26600 cm com escala 100, já com 10 m de folga), então esculpir mais alto não sai do RVT. **Não use Set Bounds**: ele ajusta a caixa ao relevo de hoje, e o que for esculpido acima depois para de mostrar a pintura. Se o landscape mudar de tamanho/escala, rode o gerador de novo com o level aberto.
3. Conferir o custo: **Show → Visualize → Virtual Texture Pending Mips** (deve zerar parado) e `stat GPU` antes/depois.

Notas:
- A **rocha não vai no RVT** de propósito: o RVT é projetado de cima e esticaria em parede vertical. Ela continua triplanar no passe principal, só nas encostas.
- O AO das camadas é multiplicado na cor antes de gravar no RVT (o formato não tem canal de AO).
- Desligar o RVT (`"enabled": false`) volta ao material antigo; nesse caso, apague o volume e limpe **Draw in Virtual Textures** no landscape.

---

## 6) Adicionar bioma

1. Em `tools/ue/terrain_biomes.json`: mude `"enabled"` para `true` (ou crie um bloco novo com `id`, `layers` e `rock`, como em §5.2).
2. Empacote: `py tools/textures/pack_terrain_layers.py` (só gera o que falta; `--force` refaz).
3. Peça ao Claude para rodar o gerador via MCP (ou rode no Python do editor):
   ```python
   UMBRA_TERRAIN_ARGS = {"reimport": False}
   exec(open(r"D:/UmbraServerV2/tools/ue/build_terrain_material.py", encoding="utf-8").read())
   ```
   O master é refeito no mesmo asset: o landscape continua apontando para ele. Os ajustes feitos na **MI** são mantidos; ajustes feitos direto no **master** se perdem.

   Opção `"functions"`: `True` (padrão) recria as duas functions; `"layer"` recria só a de camada; `False` refaz só o master. Se o editor recusar apagar uma function ("não consegui apagar"), reinicie o editor e rode de novo — alguma aba ou script anterior ainda segura o asset.
4. **As camadas novas não aparecem sozinhas** no painel Paint: no UE 5.5+ a lista de camadas de destino fica salva no landscape. Em **Pintar → Camadas de destino**, na linha **Camadas**, clique em **Create Layers from Assigned Materials** (ícone ao lado do **+**). Sem esse botão, use o **+** e digite o nome exato (`<Bioma>_<Papel>`).
5. Crie os LayerInfo das camadas novas (passo 2).

**Ligue um bioma por vez** e confira o editor antes do próximo.

---

## 7) O que os scripts já fazem (não precisa de Graph)

| Peça | Comportamento |
|------|---------------|
| `pack_terrain_layers.py` | Junta diffuse + altura (BH), copia a normal, monta AO/roughness (ARM) |
| `build_terrain_material.py` | Importa com sRGB/compressão certos, `Shared: Wrap` nos samplers, parâmetros por camada com grupo, `LandscapeLayerBlend` height blend com altura escalada por `HeightBlend`, rocha automática (quantidade pela inclinação, tipo = média das rochas dos biomas pela proporção pintada), cada rocha atrás de `LandscapeLayerSwitch` (só compila onde o bioma existe) |

> Não edite o grafo do `M_Umbra_Landscape` à mão: a próxima execução do gerador apaga a mudança. Ajuste pela MI ou peça a mudança no script.

## 8) QA

| Cenário | Esperado |
|---------|----------|
| Fill `Planicies_Base` | Grama em todo o mapa, sem repetição evidente de longe |
| Pintar `Planicies_Detalhe` (Cobble) numa trilha | Pedras recortadas pela altura, não um degradê |
| Encosta íngreme na área de Planícies | `Cave Wall 10` sem esticar |
| Encosta na área de Montanhas | `Cave Wall 2` |
| Componente sem Montanhas | Shader do componente sem as amostras da rocha das Montanhas (stat do material menor) |
| Morro pintado metade com um bioma, metade com outro | Rocha na encosta toda, misturando as duas rochas, sem faixa reta sem rocha |
| Trocar `Planicies_Solo` no JSON e rodar §5.3 | Textura nova na área já pintada, pintura preservada |
| Morro com topo acima de `AltitudeStart` | Encosta média do topo vira pedra; a base continua com a camada pintada |
| RVT ligado, `stat GPU` comparado com RVT desligado | Base pass do landscape menor; chão igual de perto (sem borrão) |
| PIE ≥ 2 players andando de um bioma ao outro | Sem pop de material, FPS estável |

## 9) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Editor fecha com "Out of video memory" | Material grande demais compilando na GPU integrada | Desligar biomas no JSON e regenerar; fechar outros apps |
| Componente com xadrez cinza e log "too many SRVs: 65 (only 64 supported)" | Camadas demais pintadas no mesmo componente | **Máximo de camadas pintadas por componente = 5**; **Clear Layer** nas camadas extras daquela área |
| Camada não aparece no painel Paint | Bioma com `enabled: false`, gerador não rodou, ou o landscape não importou as camadas novas do material | Ligar e regenerar; **Create Layers from Assigned Materials** em Pintar → Camadas |
| Camada pinta mas fica preta/cinza | LayerInfo criado com outro nome | Recriar pelo **+** da própria camada |
| Relevo da normal invertido | Variação com normal em OpenGL | Na `T_<Set>_N`: **Flip Green Channel** |
| Textura repete muito de perto | `TileCm` pequeno | Aumentar `<Camada>_TileCm` na MI |
| Padrão repetido ainda visível | Hex-tiling fraco | Subir `HexContrast` (6–8); subir `MacroStrength` |
| Costuras/manchas em hexágono | `HexContrast` alto demais | Baixar `HexContrast` (3–4) |
| Transição entre camadas borrada | Pouco contraste na altura | Subir `<Camada>_HeightContrast` (4–6) |
| Transição serrilhada/dura demais | Contraste alto | Baixar `<Camada>_HeightContrast` (1,5–2) |
| Rocha aparece em morro suave | `SlopeStart` baixo | Subir `SlopeStart` |
| Borda da rocha em linha reta | `SlopeNoise` 0 ou `RockEdgeSharp` alto | Subir `SlopeNoise` (0,2–0,3); baixar `RockEdgeSharp` (2–3) |
| Halo claro/borrado no pé da rocha | `RockEdgeSharp` baixo | Subir `RockEdgeSharp` (4–5) |
| Parede vertical com a camada esticada e sem rocha | Componente sem nenhuma camada pintada (peso 0) | **Fill Layer** de uma `Base` ou pintar a área (§3) |
| Faixa reta sem rocha numa encosta | Material antigo (rocha × peso do bioma) com dois biomas misturados | Regenerar com o script atual (§5.3) |
| Pontinhos de outra camada espalhados | Sobra de peso baixo do pincel "furando" pelo height blend | Baixar `HeightBlend` (0,3–0,4) ou **Smooth** na pintura |
| Troquei no JSON e nada mudou | Override do parâmetro na MI, ou faltou `reimport: True` depois de `--force` | Resetar o parâmetro na MI; rodar de novo com `reimport: True` |
| `textura empacotada ausente` no gerador | Não rodou o empacotador, ou nome da pasta/arquivo fora do padrão | Conferir §5.1 e rodar `pack_terrain_layers.py` |
| `[pack] <Set>: faltando ['diffuseOriginal']` | Arquivo com nome diferente de `<N>_diffuseOriginal` / `<N>_normal` | Renomear os arquivos da variação |
| Pintar uma camada muda o **componente inteiro** (quadrado), com o círculo do pincel diferente do resto e anel na borda; mudar `HeightBlend`/`HeightWeightBias` não resolve | Terreno **sem pintura** (soma dos pesos = 0). Nesses pixels o height blend da engine coloca todas as camadas do componente no mesmo piso (0,0001) e mistura todas em partes iguais; pintar uma camada nova no componente faz ela entrar nessa mistura no quadrado todo | **Fill Layer** de uma base (`Planicies_Base`) no landscape inteiro antes de pintar os biomas (§2, passo 3). Com o chão todo preenchido, pincel só troca peso onde passa |
| Pintura "para" a partir de certa altura (morro mantém a textura antiga) | Relevo acima/abaixo da caixa do `RVT_Umbra_Landscape_Volume`: o RVT é capturado de cima e corta o que sai da caixa | Rodar o gerador com o level do mundo aberto (ajusta a caixa para a altura máxima) e salvar o level |
| Anel de outra textura (ex.: grama) na borda entre duas camadas | Altura baixa nas duas camadas → piso do height blend → todas as camadas do componente aparecem | `HeightWeightBias` ≥ 1 (padrão). Se ainda aparecer, subir para 1,5–2 na MI |
| Terreno preto ou borrado/sem detalhe com RVT | Volume ausente/fora do landscape, ou level não salvo | Conferir `RVT_Umbra_Landscape_Volume` e **Set Bounds** (§5.5); salvar o level |
| Chão "pisca" ou aparece baixa resolução ao andar | Páginas do RVT ainda sendo desenhadas (pool pequeno) | Normal nos primeiros frames; se persistir, `r.VT.PoolSizeScale 2` no console para testar |
| Chão todo borrado de perto | `scalability 0` baixa a qualidade de textura (`sg.TextureQuality 0` = mips 4× menores) e/ou RVT pequeno | No console: `sg.TextureQuality 2` (mantém o resto baixo); conferir `tile_count` 12 no RVT |
| Material não compila: "only one Runtime Virtual Texture Output node" (ou o grafo fica cada vez maior) | O `delete_all_material_expressions` da API não apagava os nós do master: cada rodada somava um grafo inteiro (2147 nós em vez de ~1100) | Já corrigido no gerador: limpa por caminho (`<Material>:<Expressão>`) e mantém um único RVT Output. O log mostra `master: N expressões órfãs apagadas` |
| Editor cai (GPU reset / "Out of video memory") ao rodar o gerador | Level do mundo aberto: o landscape recompila o material a cada nó ligado (centenas de "Missing Saturate input") | Gerar com um level **sem landscape** aberto (§5.3; o script já aborta). Ligar camadas novas aos poucos com `"enabled": false` |
| Camada `MS ...` criada no painel Paint com "?" | Variação de textura não é camada: a camada é sempre `<Bioma>_<Papel>` | Apagar a camada (X) e pôr a variação numa camada pelo JSON (§5.2) |
| Tudo virou pedra no alto/no fundo | `AltitudeSlopeDrop`/`DepthSlopeDrop` alto ou `AltitudeStart`/`DepthStart` perto do chão | Baixar o drop (0,1–0,2) ou afastar o Start |
| `[export] falha ao exportar` | Formato-fonte sem exportador (png/tga/exr) | Mandar o path do asset para o Claude ver o formato |
| Cor da variação `MS ...` escura/lavada | EXR convertido sem/duas vezes sRGB | Rodar de novo `exr_to_png_blender.py` e `pack_terrain_layers.py --force` |
| Mudança no grafo do master sumiu | Gerador recriou o grafo | Ajustar na MI ou no script |

## 10) Referência

- `tools/ue/terrain_biomes.json`
- `tools/textures/pack_terrain_layers.py`
- `tools/ue/build_terrain_material.py`
- Material antigo (referência): `/Game/MSPresets/_M_MS_TutorialLandscapeMaterial/M_MS_Tutorial_Landscape_Material`

**Fim do guia.**
