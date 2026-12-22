# GUIA — Pipeline de modelo pronto + equipamentos riggados + tecido (Blender → UE 5.6.1)

Roteiro para pegar um **modelo de personagem já pronto** (ex.: saído de gerador/IA, em glTF/FBX, com textura embutida) e as **peças de armadura já posicionadas nele**, riggar tudo no esqueleto do Manequim do UE5, exportar, importar no UE com materiais e ícones e, quando houver saia/capa, ativar o **tecido Chaos**.

Usado na **Barbarian v2** (à mão, 18/12/2026) e, já automatizado, no **Alchemist** e no **Martial** (19/12/2026) e na **DarkMage**, na **Templar** e no **Assassin** (20/12/2026). Os pontos marcados **[refinar]** ainda vão mudar.

Complementa:

- `GUIA_PIPELINE_PERSONAGENS_UE561.md`: pipeline a partir das basemeshes, com scripts, funções da lib e retargeting.
- `GUIA_SAIA_TECIDO_CHAOS_UE561.md`: passo a passo detalhado do tecido no editor em português.

## Objetivo

- O corpo, a cabeça e cada peça de equipamento saem como **SKMs separados no `SK_Mannequin`** (88 ossos). No jogo, eles entram como followers do Leader Pose.
- O corpo tem os slots de região `Torso`, `Arms`, `Hands`, `Legs` e `Feet`, usados pelo `hide_body_slots` dos itens.
- Cada peça ganha textura, Material Instance e ícone de inventário.
- Partes soltas (saia, capa) usam **Chaos Cloth** no próprio SKM da peça.
- **Não muda:** C++, protocolo, PHP e SQL. O sistema modular já existente cobre tudo (§7).

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `classes.torso_mesh_path` | Manager → **Classes** | SKM do corpo da classe |
| `appearance_parts` (`head`) | Manager → **Appearance Parts** | Cabeça da classe |
| `item_templates.mesh_path` / `hide_body_slots` | Manager → **Itens** | SKM da peça e slots do corpo que ela esconde |
| `item_templates.icon_path` | Manager → **Itens** | `/Game/.../ICO_*` (Texture2D) |

SQL: nenhum.

---

## 0) Pré-requisitos

1. **Blender 5.2** aberto com o **Blender MCP** conectado (este fluxo roda na sessão viva, não em background).
2. **Unreal Editor** aberto com o **EngineWire MCP** (`http://127.0.0.1:3000/mcp`). Se o MCP der *Dynamic Client Registration rejected*, recarregue o token de `UmbraEternumUE/Saved/MCP/capability-token` e reconecte com `/mcp`.
3. Referência do rig: `Downloads/Quinn_Base_to_animate.blend` (objetos `SKM_Quinn_Simple*` e `root`), carregado pela lib (`QUINN_BLEND`).
4. Lib: `tools/blender/umbra_char_lib.py` (importada como `L` no MCP).

**Pastas:**

| O quê | Onde |
|-------|------|
| `.blend` de trabalho + backup | pasta de origem do modelo (`*_backup_antes_rig.blend` **antes** de mexer) |
| FBX | `D:\UmbraArt\characters\<classe>_<g>\export_v<N>\SK_Umbra<G>_<Classe>_<Parte>.fbx` |
| Texturas | `...\export_v<N>\textures\T_<Cls>_<G>_<Parte>_{BC,ORM,N}.png` |
| Ícones | `...\export_v<N>\icons\ICO_<Cls>_<G>_<Parte>.png` |
| UE | `/Game/Characters/Umbra/<Classe>V<N>/` (+ `textures/`, `Materials/`) |

---

## 1) Blender — preparar e riggar (script)

Tudo roda em segundo plano por `tools/blender/umbra_gear_rig.py`, sempre sobre uma **cópia** do `.blend` (o original não é alterado). Para uma classe nova, acrescentar um bloco em `CLASSES`: nome dos objetos, altura final, regra de peso de cada peça e alturas do tecido.

```bat
set B="C:\Program Files\Blender Foundation\Blender 5.2\blender.exe"
set D=D:\UmbraArt\characters\alchemist_m
copy <origem>.blend %D%\alchemist_src.blend
%B% -b %D%\alchemist_src.blend --python tools\blender\umbra_gear_rig.py -- alchemist rig
%B% -b %D%\alchemist_rig.blend --python tools\blender\umbra_gear_rig.py -- alchemist qa <prefixo_png>
%B% -b %D%\alchemist_rig.blend --python tools\blender\umbra_gear_rig.py -- alchemist export
%B% -b %D%\alchemist_rig.blend --python tools\blender\umbra_gear_rig.py -- alchemist textures
%B% -b %D%\alchemist_rig.blend --python tools\blender\umbra_gear_rig.py -- alchemist icons
```

| Etapa do `rig` | O que faz |
|---|---|
| Preparo | Aplica transforms, escala tudo junto (Alchemist: 2,83 m → **1,85 m**), pés em Z = 0, centraliza no rig, solda vértices mantendo as normais |
| Pescoço | Junta cabeça e corpo, solda o anel e usa o **mesmo** campo de pesos dos dois lados (não abre ao virar a cabeça) |
| Esqueleto | Encaixa o Manny no corpo; dedos por proeminência; gira as mãos da malha (com as luvas) para o padrão do UE |
| Corpo em pedaços | Perna, short e tronco soltos são tratados como vizinhos na limpeza dos pesos |
| Pesos das peças | Herdados do corpo, com regra por tipo (`chest`, `pants`, `arms`, `legs`, `belt`, `head`); fivelas, frascos e bolsas ficam rígidos; colete sem manga não segue o braço |
| Slots | `Torso/Arms/Hands/Legs/Feet` no corpo |
| Tecido | Seção `Cloth`, seção `ClothProxy` e máscara na cor de vértice (§1.1) |

**Regras que não podem ser quebradas:**

- O UE toca animação com **rotação local absoluta**. Se a mão ou o pé da malha estiver torto, gira-se a **malha**, nunca o osso.
- O equipamento herda os pesos do corpo. Nunca rigue a peça sozinha, porque ela atravessaria o corpo nas dobras.
- Ao reexportar um SKM que **já existe no UE**, confira quantos ossos o original tinha. Se tinha 123 ossos (com leaf bones), exporte com `add_leaf_bones=True`.

### 1.1 Saia, sobretudo e outras partes soltas

O script cria três coisas na peça (`Coat` no Alchemist, `Skirt` no Martial):

| Seção | O que é |
|---|---|
| material original | parte presa (jaqueta, cinto): skin normal |
| `Cloth` | parte solta **visível** |
| `ClothProxy` | **malha de simulação**: grade de uma camada (380–500 vértices) que segue a superfície externa, com a fenda de trás e as fitas separadas. Só existe para criar o tecido; some do mesh no §4 |

- **Por que a proxy:** a parte visível tem espessura (duas camadas) e enfeites soltos (placas, fitas). Simulada direto, cada ilha vira um pano independente, que cai, atravessa e gera pontas. Com a proxy, tudo acompanha uma grade única e regular.
- **Max Distance sem pintura:** vai gravado no **canal vermelho da cor de vértice** (0 = preso no cinto, 1 = barra). No editor, é só copiar com fator `30` (cm).

> **Correção (19/12/2026):** uma versão anterior deste guia culpava as costuras de UV pelos spikes da Barbarian. Está errado: o UE **solda** os vértices de mesma posição ao criar o tecido (`ClothingAssetFactory.cpp`, "We need to weld the mesh verts"). A causa mais provável são as ilhas soltas e a dupla camada dentro da seção. Ainda não foi confirmada no editor.

### 1.2 Peças entregues depois do rig (elmo, cabelos) — etapa `extras`

Quando a classe já foi riggada e importada, peças novas **não** pedem rodar o `rig` de novo:

1. Salve as peças no `.blend` de origem da classe, na mesma posição do modelo original. Copie o arquivo para `D:\UmbraArt\characters\<classe>_<f|m>\<classe>_extras_src.blend`.
2. Em `CLASSES["<classe>"]["extras"]` (`tools/blender/umbra_gear_rig.py`), configure:
   - `src`: o nome do arquivo;
   - `ref`: uma peça já riggada que também existe no arquivo novo, como `("Boots", "Mesh_0.002")`. Ela dá o deslocamento exato;
   - `pieces` e `rules`: as peças novas e a regra de cada uma.
3. Antes de rodar, faça backup do `<classe>_rig.blend` e rode:
   `blender -b <classe>_rig.blend --python tools/blender/umbra_gear_rig.py -- <classe> extras`
   - o relatório mostra `erro_ref_mm`, que tem que ser ≈ 0;
   - o elmo fica 100% no osso `head`;
   - o cabelo usa a regra `hair`: cabeça no alto, e o que desce ao ombro passa para `neck`/`spine_05`/`spine_04`, nunca para o braço.
4. Exporte só as peças novas: `export Helmet,Hair1,...`, `textures Helmet` e `icons Helmet`.

| Regra | Uso |
|-------|-----|
| `head` | Elmo, tiara, óculos: rígido na cabeça |
| `hair` | Cabelo: mechas não viram "ilha rígida" (cada mecha tem ~20 vértices), e a suavização é mais forte |

**Cabelo no UE:**
- vai para `/Game/Characters/Umbra/<Classe>V2/Hair/`, com material `MI_Hair_*`;
- o FBX leva a cor de vértice `HairGrad`, então importe com **Vertex Color = Replace**;
- o cadastro fica em `player_appearance_parts` (`part_type = 'hair'`, `class_id` da classe);
- a cor é escolhida pelo jogador (`GUIA_COR_CABELO_PELE_UE561.md`).

**Peças já encaixadas no personagem riggado (`in_place`):** se o artista montou o elmo/cabelos em cima do `<classe>_rig.blend` (mesma escala, mesma cabeça), use `"in_place": True` no lugar de `ref`. O script não escala nem desloca; só pesa e liga ao esqueleto. Confira antes que a caixa das peças bate com a `<Classe>_Head` riggada.

**`HairGrad` gerada:** se a malha de cabelo vier **sem** a cor de vértice `HairGrad`, a etapa `extras` gera pela distância até a cabeça riggada (0 no couro cabeludo, 1 no 98º percentil). O relatório mostra `"hairgrad": {"gerada": true, ...}`; quando a origem já tem, mostra `"da origem"`.

**Classe riggada fora deste script** (Barbarian, pelo `umbra_barbarian_v2_fix.py`): a config tem `rig_blend` (`v2/barbarian_rig.blend`) e `export_sub` (`export_v2`). **Não** rode a etapa `rig` nela; só `extras`/`qa`/`export`/`textures`/`icons`.

Templar (2026-12-21): tiara alada + 5 cabelos. Arquivo `templar_extras_src.blend`, SQL `set_templar_hair_helmet.sql`.

Barbarian (2026-12-21): elmo com chifres + 5 cabelos, `in_place` e `HairGrad` gerada. Arquivo `v2/barbarian_extras_src.blend`, SQL `set_barbarian_hair_helmet.sql` (apaga os 8 cabelos antigos `barbarianhair01..08`). O elmo não esconde o cabelo por padrão: decidir caso a caso no Manager (`hide_hair` do visual do item).

DarkMage (2026-12-21): chapéu de bruxa + 5 cabelos, `ref` = cabeça (`("Head", "Mesh_0.022")`, deslocamento de ~8 cm em Y). Hair1 e Hair5 são as malhas dos cabelos 1 e 5 da Templar (já com `HairGrad`); Hair2–4 com a `HairGrad` gerada. Arquivo `darkmage_extras_src.blend`, SQL `set_darkmage_hair_helmet.sql`. O roxo do chapéu fica quase igual ao original (a DarkMage já é roxa), como no resto do conjunto dela.

Martial (2026-12-21): faixa com joia + 6 cabelos de pacote (1 curto, 2 curto + barba, 3 longo, 4 longo + barba, 5 careca + barba, 6 careca com costeleta), `ref` = cabeça (`("Head", "Mesh_0.002")`). Nenhum cabelo passa da nuca, então todos usam a regra **`head`** (a barba gira com a cabeça); a `HairGrad` é gerada também em peça `Hair*` com regra `head`. Os cabelos do pacote vinham presos a um vazio (`Sketchfab_model`) com rotação/escala: a etapa `extras` calcula a posição pela cadeia de pais (`_world_from_basis`), porque objeto recém-carregado de outro `.blend` ainda tem `matrix_world` = identidade. Arquivo `martial_extras_src.blend`, SQL `set_martial_hair_helmet.sql`.

Alchemist (2026-12-22): só 5 cabelos (o elmo continua sendo os óculos), `ref` = cabeça (`("Head", "Mesh_0.001")`), escala 0,654 do modelo de origem; regra `head` (nenhum passa do queixo). O Hair3 tem dois slots (mechas + touca), os dois com `MI_Hair_*`. Arquivo `alchemist_extras_src.blend`, SQL `set_alchemist_hair.sql`.

Assassin (2026-12-22): 5 cabelos (1 topete, 2 penteado para trás, 3 ondulado, 4 repartido, 5 longo até os ombros), `ref` = cabeça (`("Head", "Mesh_0.001")`), escala 1,55. Os 4 curtos usam `head`; o longo usa `hair` (acompanha pescoço e costas). O capuz cobre a cabeça: `hide_hair = true` nos 4 capuzes (decisão do usuário). Arquivo `assassin_extras_src.blend`, SQL `set_assassin_hair.sql`.

**Shape keys:** a etapa `extras` apaga as shape keys das peças (`shape_key_clear`). Expressões de pacote de cabelo (`mouthOpen`, `V_None`...) não seguem a escala/deslocamento e virariam morph target quebrado no UE. Por isso os cabelos 1, 2, 4 e 5 do Martial foram reexportados e reimportados (2026-12-22).

| Sintoma | Causa | Ação |
|---------|-------|------|
| Peças extras vão parar nos pés (z ≈ 0) e pesam em `foot_*` | Transformação do objeto/pai perdida ao carregar | Conferir se o `umbra_gear_rig.py` usa `_world_from_basis`; restaurar o backup do rig e rodar `extras` de novo |
| Relatório do `extras` mostra a altura de origem, mas a peça está certa | Malha avaliada lida antes de atualizar a cena (corrigido com `view_layer.update()`) | Conferir a malha no `.blend` ou no QA; nada a refazer |
| Morph target estranho no SK de cabelo (`mouthOpen`...) | Shape key de pacote importada como morph | Rodar `extras` de novo (o script já apaga) e reexportar/reimportar a peça |
| Barba estica para o peito ao virar a cabeça | Regra `hair` pegou peso de `spine_04` perto do queixo | Usar a regra `head` quando o cabelo não passa da nuca |

---

## 2) Texturas e ícones (Claude)

**Texturas embutidas no modelo (glTF):**

1. Extrair BaseColor, metallicRoughness e Normal para `textures/` (4K).
2. **ORM: forçar o canal R = 1.** O glTF usa R≈0 (sem oclusão). Lido como ORM, isso vira AO = 0, e a frente do personagem fica **preta**.
3. As normais do glTF são **OpenGL**, então no UE é preciso ligar **Flip Green Channel**.

**Ícones** (256 px, fundo transparente, Eevee):

- câmera **ortográfica**, yaw −30°, pitch 15°, folga 1.12;
- uma peça por render, com as outras escondidas (`hide_render`);
- saída `icons/ICO_<Cls>_<G>_<Parte>.png`.

- Peça **sem normal map**: o importador usa `/Engine/EngineMaterials/FlatNormal`. A normal padrão do master tem relevo e deixa a pele "quebrada".

> Pintar e refazer as texturas fica com o usuário (TextureCraft). O Claude só extrai e ajusta canais.

---

## 3) UE — importação (Claude via MCP, ou usuário à mão)

Script: `tools/ue/import_class_gear.py` (definir `CLS`, `SHORT`, `TAG`, `KIND`, `PARTS`). Rodar **2 peças de textura por vez**, com pausa: o editor fica sem responder enquanto comprime 4K.

**SKMs** (cada FBX):

| Opção | Valor |
|-------|-------|
| **Skeleton** | `SK_Mannequin` |
| **Import Uniform Scale** (em *Skeletal Mesh Import Data*) | `1` |
| **Import Animations** | desmarcado |
| **Create Physics Asset** | desmarcado (o PA de colisão é feito no §4) |
| **Material Import Method** | *Do Not Create Material* |
| **Normal Import Method** | *Import Normals and Tangents* |
| **Vertex Color Import Option** | **Replace** (é a máscara do tecido) |

**Texturas:**

| Tipo | sRGB | Compression | Outros |
|------|------|-------------|--------|
| `_BC` | ligado | Default | — |
| `_ORM` | **desligado** | **Masks** | — |
| `_N` | desligado | **Normalmap** | **Flip Green Channel** ligado |
| `ICO_*` | ligado | **UserInterface2D / Editor Icon** | Texture Group **UI**, Mip Gen **NoMipmaps** |

**Materiais:**

- `MI_<Cls>_<G>_<Parte>` com parent **`/Game/Characters/Umbra/Materials/M_Umbra_PBR_Master`**, parâmetros `BaseColor`, `ORM` e `Normal`;
- o MI do corpo vai nos **5 slots** do corpo;
- a peça com tecido usa o mesmo MI nos dois slots (original + `Cloth`).

**Armadilha:** depois de um **reimport**, o slot novo (`Cloth`) volta com **WorldGridMaterial**. É preciso reatribuir o MI.

Python no editor (nomes corretos):

- `get_editor_property("material_interface")` no `SkeletalMaterial` (não `.material`);
- `import_uniform_scale` fica em `skeletal_mesh_import_data`, não no `FbxImportUI`.

---

## 4) UE — ativar o tecido (usuário)

O Editor não expõe a criação do tecido para script, então esta parte é manual. **Não precisa pintar.**

| | Alchemist | Martial | DarkMage | Templar — capa | Templar — pano da saia | Assassin |
|---|---|---|---|---|---|---|
| SKM | `/Game/Characters/Umbra/AlchemistV2/SK_UmbraM_Alchemist_Coat` | `/Game/Characters/Umbra/MartialV2/SK_UmbraM_Martial_Skirt` | `/Game/Characters/Umbra/DarkMageV2/SK_UmbraF_DarkMage_Skirt` | `/Game/Characters/Umbra/TemplarV2/SK_UmbraF_Templar_Chest` | `/Game/Characters/Umbra/TemplarV2/SK_UmbraF_Templar_Skirt` | `/Game/Characters/Umbra/AssassinV2/SK_UmbraM_Assassin_Skirt` |
| Physics Asset (pronto) | `PHYS_Alch_M_ClothCollision` | `PHYS_Mart_M_ClothCollision` | `PHYS_Dark_F_ClothCollision` | `PHYS_Temp_F_ClothCollision` | `PHYS_Temp_F_ClothCollision` | `PHYS_Assa_M_ClothCollision` |
| Nome do tecido | `CD_Alch_M_Coat` | `CD_Mart_M_Skirt` | `CD_Dark_F_Skirt` | `CD_Temp_F_Cape` | `CD_Temp_F_Tabard` | `CD_Assa_M_Skirt` |
| **Scaling Factor** (passo 7) | `30` | `30` | `30` | `60` (a capa é longa) | `30` | `30` |

> **Templar:** são **dois** tecidos, um em cada malha. Faça os passos 1 a 10 inteiros no `Chest` (capa) e depois repita no `Skirt` (pano). Enquanto o passo 2 não é feito, a capa aparece com **manchas brancas e douradas**: é a grade de simulação por cima dela. Some com **Remove from Mesh**.

1. Abra o SKM. Em **Material Slots**, marque **Isolar** no **Elemento 2** (`ClothProxy`): só a grade de simulação fica visível.
2. Na viewport, clique na grade com o botão esquerdo e depois com o **direito** → **Criar dados de tecido a partir da seção**:
   - **Asset Name** = nome da tabela;
   - **Remove from Mesh** = **marcado** (tira a grade do visual);
   - **Physics Asset** = o da tabela;
   - **Create**.
3. Desmarque **Isolar**. Clique com o botão direito na **aba** do sobretudo/saia (seção 1, `Cloth`) → **Aplicar dados de tecido** → o `CD_*`.
4. **Abrir o painel do tecido.** Na barra de ferramentas do editor da malha, clique em **Ativar pintura de tecido**. Abre uma aba ao lado dos detalhes. (O nome do botão engana: aqui ele só serve para abrir o painel, nada será pintado.)
5. **Escolher o tecido.** No topo da aba há a lista **Dados de vestuário** (*Clothing Data*), com um único item: o tecido criado no passo 2. Se o nome ficou no padrão, é `<nome da malha>_Clothing_0`, e tudo bem. **Clique nele** para selecionar.
6. **Achar a máscara.** Logo abaixo aparece a lista **Máscaras** (*Masks*), com uma linha só. Na coluna **Target/Alvo** está escrito **Max Distance**; a coluna do nome pode estar como `None`. É essa linha.
7. **Copiar os valores prontos.** Botão **direito** nessa linha → passe o mouse em **Copiar da cor do vértice** → abre uma janelinha:
   - **Color Channel** (Canal de cor): `Red` (vermelho);
   - **Scaling Factor**: troque `1` pelo valor da tabela (`30`; na capa da Templar, `60`) e tecle **Enter**;
   - clique no botão **Copy** (Copiar). A janelinha fecha sozinha.
8. **Conferir.** A parte do tecido mostra um degradê: escuro na altura do cinto (preso), claro na barra (solto). Tudo de uma cor só = o passo 7 não pegou; repita.
9. **Sair.** Clique de novo no botão do passo 4 (agora **desativar pintura**). Só aqui os valores passam a valer.
10. **Salvar** (Ctrl+S) e escolher uma corrida em **Animação de Prévia**. Não mexa em nenhuma configuração neste primeiro teste.

> **Reimportou o FBX?** A seção `ClothProxy` volta e o tecido precisa ser refeito (passos 1–10).

### 4.1 Ajuste de peso (só depois do primeiro teste)

Fica na mesma aba, abaixo das máscaras, com o tecido selecionado. Os valores de fábrica servem para o primeiro teste.

| Campo (categoria) | Fábrica | Se ficou **leve demais** |
|-------|----------------|--------------------------|
| **Mass Mode** (Mass Properties) | Density | manter em **Density** |
| **Density** | 0.35 | **0.6** (couro pesado, segundo a própria engine) |
| **Damping Coefficient** (Environmental Properties) | 0.01 | **0.05** (balança menos); acima de 0.1 fica em câmera lenta |
| **Bending Stiffness** (Material Properties) | 1.0 | manter (valor menor amolece) |
| **Collision Thickness** (Collision Properties) | 1.0 | manter; `1.5`–`2` se a perna atravessar |

Mude **uma linha por vez** e teste com a mesma animação de prévia.

> **Correção:** versões anteriores mandavam usar **Uniform Mass** = 0.02–0.10. Está errado: a faixa da engine vai até 0.001 e ela desaconselha esse modo. Quem já mudou (Barbarian) deve voltar **Mass Mode** para **Density**.

---

## 5) Manager (usuário)

1. **Itens:**
   - `mesh_path` = `/Game/Characters/Umbra/<Classe>V<N>/SK_Umbra<G>_<Classe>_<Parte>.SK_...`;
   - `icon_path` = `/Game/.../ICO_*`;
   - marcar em **hide_body_slots** só os slots que a peça cobre **por inteiro** (senão abre buraco):

   | Peça | Esconder |
   |---|---|
   | `Alchemist_Boots`, `Martial_Boots`, `DarkMage_Boots`, `Templar_Boots`, `Assassin_Boots` | `Feet` |
   | `Assassin_Chest` | `Torso` |
   | `Assassin_Pants` | `Legs` |
   | `Alchemist_Gloves`, `DarkMage_Gloves`, `Templar_Gloves` (mão fechada) | `Hands` |
   | `Martial_Gloves`, `Assassin_Gloves` (sem dedos) | nada |
   | `Alchemist_Coat` (peito e antebraço à mostra), `Martial_Chest` (sem manga), `DarkMage_Chest` (manga 3/4), `Templar_Chest`, `Templar_Skirt` e `Assassin_Hood` (capuz) | nada (capuz e saia do Assassin usam material two-sided, para mostrar o lado de dentro) |
   | calças | nada (a canela aparece se estiver sem bota) |
   | `Belt`, `Goggles`, `Skirt` | nada
2. **Classes / Appearance Parts:** corpo e cabeça novos, se for trocar a base da classe. Para a **DarkMage** (classe 3):
   - **Classes** → `DarkMage` → **torso_mesh_path** = `/Game/Characters/Umbra/DarkMageV2/SK_UmbraF_DarkMage_Body.SK_UmbraF_DarkMage_Body` → salvar. Os campos de pés, braços e pernas são antigos e o jogo ignora;
   - **Appearance Parts** → novo: tipo `head`, **part_id `1`** (0 = sem cabeça), classe `DarkMage`, socket `head`, mesh `/Game/Characters/Umbra/DarkMageV2/SK_UmbraF_DarkMage_Head.SK_UmbraF_DarkMage_Head`.
   - Na **Templar** (classe 2) e no **Assassin** (classe 5), corpo e cabeça vêm do `set_templar_v2_model.sql` e do `set_assassin_v2_model.sql`: não precisa cadastrar à mão.
   - Os itens nível 50 já saem prontos do `update_level50_sets_visual_v2.sql` (a saia é o item **Calça**).

---

## 6) Troubleshooting

| Sintoma | Causa | Ação |
|---------|-------|------|
| Personagem **preto de frente** | ORM com R≈0 (AO = 0) | Reescrever o PNG com R = 1 e reimportar (§2) |
| Relevo invertido | Normal OpenGL | **Flip Green Channel** na `_N` |
| "Esconder no corpo" não esconde | O corpo não tem os slots `Torso/Arms/Hands/Legs/Feet` | `assign_body_slots` + reexport + reimport |
| **Spikes** no tecido durante a animação | Provável: ilhas soltas ou dupla camada simuladas direto (sem proxy); PA errado também empurra vértices para fora | Usar `ClothProxy` (§1.1); conferir o **Physics Asset** do `CD_*` |
| A grade de simulação aparece no jogo | **Remove from Mesh** desmarcado ao criar | Apagar o `CD_*`, reimportar e refazer o §4 |
| Tecido **leve demais** / flutuando | Massa e damping baixos | §4.1 |
| Tecido **inflado** parado, antes de qualquer movimento | Cápsulas geradas pelo UE gordas demais. Na DarkMage a da bacia saiu com 27 cm de raio, até o joelho | No `PHYS_*`, estreitar as cápsulas até caberem no corpo (DarkMage: bacia 9,8 deitada; coxa 8,4 e 6,9 cm). Nenhum ponto solto da `ClothProxy` pode ficar dentro delas |
| As pernas atravessam a saia | Saia só por pesos (sem tecido), ou PA errado no Clothing Data | Usar tecido Chaos; conferir **Physics Asset** = `PHYS_*Collision` |
| As **costas** atravessam a capa | Uma cápsula só na coluna não chega à superfície da armadura (no Templar faltavam até 8 cm na cintura) | Várias cápsulas deitadas, de 8 em 8 cm de altura, seguindo o perfil das costas (Templar: 14, com raio de até 6 cm). O `PHYS_*` é editado no lugar: não precisa refazer o tecido |
| Slot `Cloth` com grade xadrez | Reimport resetou o material | Reatribuir o MI (§3) |
| Reimport recusa a malha / ossos diferentes | O original tinha leaf bones (123 ossos) | Reexportar com `add_leaf_bones=True` |
| Saia some ou estoura ao teleportar | Salto grande de posição | Thresholds de teleporte do Clothing (300/60), ver o guia da saia §6 |

---

## 7) O que o C++ já faz (não precisa de Graph)

- O `UmbraPlayerAppearanceComponent::ApplyLeaderPoseSkeletalPart` cria cada peça como follower (`SetLeaderPoseComponent(BodyMesh)`). O follower **simula o próprio tecido** Chaos sem nenhum código novo.
- O `hide_body_slots` (opcode 117) esconde as seções do corpo pelo **nome do slot** (`ShowMaterialSection`).
- Mesh, ícone e material chegam como soft path do Manager. Não há tabela local.

---

## 8) QA

1. **Blender:** `roundtrip_check` dá **0 cm**; o `deform_test` com uma action do Quinn não mostra pontas nem afundamentos.
2. **SKM no UE:** Animação de Prévia (andar, correr, ataque):
   - as peças acompanham o corpo;
   - a saia não atravessa as pernas;
   - não aparecem spikes.
3. **PIE com 2 players:**
   - equipar e desequipar cada peça;
   - o slot do corpo some e volta;
   - o outro player vê o tecido simulando.
4. **Ícones:** aparecem no inventário com fundo transparente.

---

## 9) A refinar (próximas rodadas)

- [x] Script único de rig, texturas e ícones: `tools/blender/umbra_gear_rig.py`.
- [x] Malha de simulação (proxy) + Max Distance na cor de vértice, sem pintura manual.
- [ ] Refazer a saia da Barbarian com proxy (hoje a seção `Cloth` é simulada direto).
- [ ] Fechar os valores de config do tecido por tipo de material (couro/pelo pesado, pano leve, capa).
- [x] Importador UE: `tools/ue/import_class_gear.py` (o PA de colisão é criado à parte, por `edit_physics_asset`).
- [x] DarkMage: pipeline e 4 cores prontos (falta ativar o tecido no editor, §4).
- [x] Templar: pipeline, 4 cores, armas e 35 animações prontos (faltam os dois tecidos no editor, §4).
- [x] Assassin: pipeline, 4 cores, adagas e 34 animações prontos (falta o tecido da saia no editor, §4).

## Referência

| Peça | Arquivo |
|------|---------|
| Pipeline por classe | `tools/blender/umbra_gear_rig.py` |
| Lib Blender | `tools/blender/umbra_char_lib.py` |
| Importador UE | `tools/ue/import_class_gear.py` |
| Pipeline das bases | `docs_main/GUIA_PIPELINE_PERSONAGENS_UE561.md` |
| Tecido (passo a passo no editor) | `docs_main/GUIA_SAIA_TECIDO_CHAOS_UE561.md` |
| Personagem modular | `docs_main/GUIA_PERSONAGEM_HEAD_BODY_UE561.md` |
| Leader Pose / slots | `UmbraEternumUE/Source/UmbraEternumUE/Components/UmbraPlayerAppearanceComponent.cpp` |
