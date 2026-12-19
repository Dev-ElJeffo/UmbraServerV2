# GUIA — Pipeline de personagens por classe (Blender + TextureCraft → UE 5.6.1)

Fluxo para produzir os modelos das 6 classes a partir de basemeshes: geometria, UV, rig compatível com o Manequim do UE5, texturização no TextureCraft e exportação. A parte repetitiva (encaixe do esqueleto, pesos, divisão em slots, export e conferência) é feita por script em `tools/blender/`; **não há Blueprint nem código de jogo novo** — o personagem entra pelo sistema modular que já existe (`GUIA_PERSONAGEM_HEAD_BODY_UE561.md`).

## Objetivo

- Cada classe ganha **body** (com a roupa inicial) e **cabeça** próprios, no mesmo Skeleton do jogo (`SK_Mannequin`), tocando as animações já existentes (ex.: Barbarian F).
- Cabeça separada do corpo com **encaixe padrão no pescoço**: variações futuras de cabeça usam o mesmo anel de vértices.
- Body dividido nos slots `Torso`, `Arms`, `Hands`, `Legs`, `Feet` para o `hide_body_slots` dos equipamentos.
- **Não muda:** protocolo (opcode 117 já leva `hide_body_slots`), C++, PHP, Manager.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `classes.skeletal_mesh_path` | Manager → **Classes** → "skeletal_mesh_path (rig master)" | Continua o mesmo (líder do Leader Pose) |
| `classes.torso_mesh_path` | Manager → **Classes** → "body_mesh_path" | SKM do body da classe |
| `appearance_parts` (`part_type = head`) | Manager → **Appearance Parts** | Cabeça padrão da classe (`part_id = 1`, `class_id` da classe) |

SQL: nenhum.

---

## 0) Pré-requisitos

1. **Blender 5.2** em `C:\Program Files\Blender Foundation\Blender 5.2\` (o script roda em background, sem abrir a janela).
2. **TextureCraft 0.6.1** em `C:\Program Files\TextureCraft\` e MCP registrado no Claude Code (escopo user):
   - `texturecraft` (headless, arquivos só dentro de `D:\UmbraArt`);
   - `texturecraft-app` (bridge: abrir `texturecraft.exe --control 7878` antes).
3. Referências (fora do repo):
   - basemeshes: `D:\UmbraArt\characters\_basemesh\Basemeshes_01.blend` (Par A: `Female_Female_Body001_0`, `Male_Male_Body001_0`);
   - Quinn: `Downloads\Quinn_Base_to_animate.blend` (rig + animações da Barbarian);
   - Manny: `D:\UmbraArt\characters\_basemesh\SKM_Manny_Simple.FBX` (exportado do UE).

**Pastas de arte** (fora do git):

| Pasta | Conteúdo |
|-------|----------|
| `D:\UmbraArt\characters\_base\` | `base_<gênero>.blend` → `_skin.blend` (rig+pesos) → `_final.blend` (cabeça separada, slots) |
| `D:\UmbraArt\characters\_base\export\` | `SK_UmbraF_Base_Body.fbx`, `SK_UmbraF_Base_Head.fbx`, `SK_UmbraM_Base_*.fbx` |
| `D:\UmbraArt\characters\<classe>\` | `.blend`, `.tcraft`, `textures\`, `export\` de cada classe |

---

## 1) Etapas do pipeline

| # | Etapa | Quem | Como |
|---|-------|------|------|
| 0 | Base por gênero | Claude (script) | `-- all female` / `-- all male` (ver §1.1) |
| 1 | Geometria da classe (corpo + roupa inicial) | Claude no Blender (MCP); refino artístico opcional do usuário | Sobre o `base_<gênero>_final.blend`; alvo **30–40k tris** no total |
| 2 | UV | Claude | Ilhas em 0–1, densidade uniforme; body+roupa 2048, cabeça 2048 |
| 3 | Rig + pesos | Claude (script) | `rig_body()` de novo sobre o modelo da classe |
| 4 | Textura | Claude prepara; **usuário pinta** | TextureCraft: bake + camadas base; pintura no app (§3) |
| 5 | Slots | Claude (script) | `assign_body_slots()` — todos os slots usam o mesmo material/textura |
| 6 | Export + conferência | Claude (script) | FBX + ida e volta (erro esperado 0 cm) + render de QA |
| 7 | UE + Manager | **Usuário** | §2 e §4 |

### 1.1 Comandos (o Claude roda; ficam aqui para referência)

```bat
set B="C:\Program Files\Blender Foundation\Blender 5.2\blender.exe"
%B% -b --factory-startup --python tools\blender\umbra_char_build.py -- all female <pasta_png_qa>
%B% -b --factory-startup --python tools\blender\umbra_char_build.py -- all male
```

Etapas soltas: `base`, `rig`, `final`, `qa` (ver o cabeçalho de `umbra_char_build.py`).

### 1.2 O que o script já faz (não precisa mexer à mão)

| Função (`tools/blender/umbra_char_lib.py`) | O que faz |
|---|---|
| `build_base` / `clean_body` | Importa o Par A, funde as costuras de UV do glTF (13 ilhas → 1), tris→quads, marca a ilha da cabeça, pés em Z=0 |
| `fit_joints` / `build_fitted_rig` | Copia o `root` do Quinn/Manny (88 ossos, mesmos nomes/eixos) e encaixa cada articulação no corpo: tronco/pernas por cortes transversais; punho = corte mais estreito do antebraço; dedos pelo eixo geodésico (polegar = dedo fora da fileira dos nós) |
| `align_hands_to_rig` | Gira a mão da malha (pronação) para o referencial do Manequim — o UE toca animação com rotação **local absoluta**, então o roll dos ossos não pode mudar; quem se ajusta é a malha |
| `transfer_weights_spread` + `weight_outliers` | Pesos copiados do Quinn/Manny posado no corpo, em **pose aberta** (braços/pernas afastados); limpeza: região contínua por osso, braço fora do tronco, filtro hierárquico, suavização, máx. 8 influências |
| `split_head` | Separa a cabeça na costura do pescoço; normais da borda copiadas da malha unida (sem vinco de luz) |
| `assign_body_slots` | Slots `Torso/Arms/Hands/Legs/Feet` por planos do rig (punho, ombro, tornozelo, cintura) |
| `export_fbx_ue` / `roundtrip_check` | FBX com os mesmos ajustes do export de animação validado; reimporta e mede o desvio |
| `deform_test` | Toca uma action do Quinn **no estilo do UE** (rotação local absoluta) e renderiza |

**Encaixe do pescoço (regra para cabeças futuras):** o anel de borda do body tem **18 vértices (F)** / **28 (M)**; toda cabeça nova precisa terminar exatamente nesse anel (mesmas posições). O `split_head` garante isso para a cabeça base; variações partem da cabeça base sem mexer na borda.

---

## 2) Editor UE — importar os personagens

**Pastas:**

| Asset | Path |
|-------|------|
| Bases (teste) | `/Game/Characters/Umbra/Base/` |
| Classe | `/Game/Characters/Umbra/<Classe>/` (ex.: `/Game/Characters/Umbra/Barbarian/`) |

**Import de cada FBX (body e cabeça):**

1. Arrastar o FBX para a pasta → **Import**.
2. **Skeleton** = `SK_Mannequin` (`/Game/Characters/Mannequins/Meshes/SK_Mannequin`).
3. **Import Uniform Scale** = `1`; **Import Animations** desmarcado.
4. **Normal Import Method** = *Import Normals and Tangents* (preserva a costura do pescoço).
5. **Material Import Method** = *Do Not Create Material* (os materiais vêm do §3).
6. Abrir o SKM → **Asset Details → Material Slots**: conferir os nomes `Torso`, `Arms`, `Hands`, `Legs`, `Feet` (body) e `Head` (cabeça).

**Retargeting do Skeleton (uma vez):** os personagens têm proporções próprias (pernas, braços). Para as animações não forçarem as proporções do Quinn:

1. Abrir `SK_Mannequin` → aba **Skeleton Tree** → engrenagem → **Show Retargeting Options**.
2. Botão direito em `root` → **Recursively Set Translation Retargeting Skeleton**.
3. `pelvis` → **AnimationScaled**; `root` → **Animation**.
4. Salvar. Quinn/Manny continuam iguais (mesmo esqueleto).

---

## 3) TextureCraft — texturização

**Claude faz:** exporta o modelo (GLB/FBX) para `D:\UmbraArt\characters\<classe>\tcraft\`, cria o projeto `.tcraft`, faz o bake (AO, curvatura, espessura) e monta as camadas base por região.

**Usuário faz (no app):**

1. Abrir `texturecraft.exe --control 7878` (assim o Claude acompanha pelo `texturecraft-app`).
2. **File → Open** o `.tcraft` da classe; pintar sobre as camadas base.
3. **File → Save**. O Claude exporta com o preset **`Unreal Engine (Packed)`**:

| Arquivo | Canais | Uso no UE |
|---------|--------|-----------|
| `*_BaseColor.png` | RGB = cor, A = opacidade | sRGB ligado |
| `*_OcclusionRoughnessMetallic.png` | R = AO, G = Roughness, B = Metallic | **sRGB desligado**, compressão *Masks* |
| `*_Normal.png` | normal **DirectX** | compressão *Normalmap* |

**Regras aprendidas no teste da base feminina (`D:\UmbraArt\characters\_base\tcraft\UmbraF_Base.tcraft`):**

- Exportar para o TextureCraft uma cópia com **body + cabeça unidos e um material só** (o atlas do Par A é um só; 0% de sobreposição). Um conjunto de texturas serve os 6 slots no UE.
- Ponto de partida: material **Skin** da biblioteca (projeção tri-planar, sem costura) + camada "Rubor cavidades" (curvatura em modo *cavities*, ~60%).
- **Não** usar ruído procedural em espaço de UV (gera costura nas bordas das ilhas) nem a AO do bake como máscara de cor (o ruído do bake vira pontinhos). A AO já vai no canal R do ORM.

**Material no UE:** um `MI_<Classe>_Body` (e `MI_<Classe>_Head`) aplicado em **todos** os slots do body — os 5 slots compartilham a mesma textura.

---

## 4) Manager — cadastrar a classe

1. **Classes** → classe → grupo **Corpo** → **body_mesh_path** = `/Game/Characters/Umbra/<Classe>/SK_<Classe>_Body.SK_<Classe>_Body` → **Salvar**.
2. **Appearance Parts** → **Novo**: `part_type = head`, `part_id = 1`, `class_id = <id da classe>`, `mesh_path = /Game/Characters/Umbra/<Classe>/SK_<Classe>_Head.SK_<Classe>_Head`, `attach_socket = head` → **Salvar**.
3. Personagens existentes da classe precisam de `players.head = 1` para ver a cabeça (o `0` é "sem peça").

Mapa das classes (`GUIA_ARMAS_POR_CLASSE.md`):

| class_id | Classe | Gênero | Arma |
|----------|--------|--------|------|
| 1 | Barbarian | F | machado 2 mãos |
| 2 | Templar | F | espada (escudo futuro) |
| 3 | Dark Mage | F, élfica | foice |
| 4 | Alchemist (`Cleric` no DB) | M | cajado |
| 5 | Assassin | M | adagas |
| 6 | Martial (`Monk` no DB) | M | cestus |

---

## 4.1) Armadura inicial da Barbarian F (primeiro conjunto)

Gerada por `build_armor_barbarian_f()` a partir do corpo base (cascas que herdam os pesos; ombreira, espetos e fivela com peso fixo). Arquivos em `D:\UmbraArt\characters\barbarian_f\export\`.

| SKM | Conteúdo | Tris | Materiais (slots) | Slot do item | `hide_body_slots` |
|-----|----------|------|-------------------|--------------|-------------------|
| `SK_Barb_F_Chest` | top de couro, manto de pele, ombreira esquerda com 3 espetos de osso | ~3,0k | `M_Barb_Leather`, `M_Barb_Fur`, `M_Barb_Bone` | `chest` | — |
| `SK_Barb_F_Legs` | short, cinto com fivela, tangas frente/trás | ~2,4k | `M_Barb_Leather`, `M_Barb_LeatherDark`, `M_Barb_Metal` | `chest` (2ª peça do Peitoral) | — |
| `SK_Barb_F_Boots` | botas de couro com punho de pele | ~3,1k | `M_Barb_Leather`, `M_Barb_Fur` | `feet` | `Feet` |
| `SK_Barb_F_Bracers` | braçadeiras de couro escuro | ~0,6k | `M_Barb_LeatherDark` | `hands` | — |

Materiais no UE: `M_Umbra_PBR_Master` (`/Game/Characters/Umbra/Materials/`, parâmetros `BaseColor`, `ORM`, `Normal`) + `MI_Barb_F_<Material>` em `/Game/Characters/Umbra/Barbarian/Armor/`, já aplicadas nos slots.

**Editor UE:**

1. Pasta `/Game/Characters/Umbra/Barbarian/Armor/`; importar os 4 FBX com **Skeleton** = `SK_Mannequin` (mesmos ajustes da §2).
2. Importar as 15 texturas `T_Barb_F_<Material>_{BC,ORM,N}.png` (ORM: sRGB desligado + *Masks*; N: *Normalmap*).
3. Uma `MI_Barb_F_<Material>` por material (mesmo material-mãe da pele), aplicada no slot de mesmo nome em cada SKM.

**Manager → Items** (o jogo agrupa a armadura em Elmo, **Peitoral = tronco inteiro**, Luvas e Botas):

| Item (slot) | Peças visuais (path `/Game/Characters/Umbra/Barbarian/Armor/...`) | Esconder no corpo |
|-------------|------------------------------------------------------------------|-------------------|
| Peitoral da Barbarian (Peitoral) | `SK_Barb_F_Chest` ("Parte de cima") + `SK_Barb_F_Legs` ("Parte de baixo"), ambas no slot Peitoral | — |
| Botas da Barbarian (Botas) | `SK_Barb_F_Boots` | Pés |
| Braçadeiras da Barbarian (Luvas) | `SK_Barb_F_Bracers` | — |

Como o item pode ser usado por outras classes, cadastre as peças no **override da Barbarian** (ou no padrão, se o item for exclusivo dela).

**Projeto de textura:** `D:\UmbraArt\characters\barbarian_f\tcraft\Barb_F_Armor.tcraft` (5 conjuntos: Leather Worn e Leather Black com escala de projeção 3,5; Wool tingido; Bone; Iron Rusted; sujeira/desgaste por gerador). Pintura de detalhe fica com o usuário.

## 5) Fichas das classes (direção de arte — a confirmar com o usuário)

| Classe | Silhueta / roupa inicial | Observação técnica |
|--------|--------------------------|--------------------|
| Barbarian F | Tribal/nórdica: peles, couro, ombreira de osso, pintura de guerra; corpo mais musculoso | Piloto: já tem animações para testar deformação |
| Templar F | Placa leve + tabardo, cota de malha, detalhes dourados | Placas rígidas: pesos 100% num osso por peça |
| Dark Mage F élfica | Manto escuro com capuz, runas emissivas; orelhas élficas na cabeça | Manto **aberto em painéis** (o Manequim não tem ossos de saia) |
| Martial M | Calça larga, faixas nas mãos, tronco parcialmente exposto | Pele visível: `Torso` do body aparece |
| Assassin M | Couro justo escuro, capuz e máscara de pano, cintos de lâminas | Capuz na cabeça (`hide_hair`) |
| Alchemist M | Casaco de couro, cintos com frascos, óculos | Casaco em painéis, como o manto |

---

## 6) QA (PIE)

| Teste | Esperado |
|-------|----------|
| Persona do body com `A_Barb_F_Idle_Combat` | Mãos fecham no cabo; sem membrana entre mão e quadril |
| Persona com `AM_Barb_F_RuinStrike` | Joelho e quadril sem rasgo; pescoço sem fresta |
| PIE com 2 clients, personagem da classe | Body + cabeça aparecem nos dois; log `[Appearance] Montou slot=7` |
| Equipar peito com `hide_body_slots=Torso` | Peito do body some por baixo; braços continuam |
| Equipar luva com `hide_body_slots=Hands` | Mãos do body somem; corte limpo no punho |

---

## 7) Troubleshooting

| Sintoma | Causa | Ação |
|---------|-------|------|
| Personagem gigante/minúsculo | Escala do import | **Import Uniform Scale = 1** e reimportar |
| Log `Skeleton asset diferente` | Importou sem escolher o Skeleton | Reimportar com `SK_Mannequin` |
| Pernas/braços "esticados" para o tamanho do Quinn | Retargeting de translação em *Animation* | §2 → *Recursively Set Translation Retargeting Skeleton* |
| Fresta ou linha de luz no pescoço | Normais recalculadas no import | **Normal Import Method** = *Import Normals and Tangents* |
| Região não some com o equipamento | Nome do slot diferente | Conferir o **Material Slot Name** (maiúsculas importam) |
| Mão torcida no punho tocando animação | Mão da malha com pronação diferente do Manequim | Rodar o `rig` de novo (o `align_hands_to_rig` corrige); conferir o relatório `hands` |

**Pontos conhecidos da base (para retoque, se aparecer):** dobra na frente da axila da base feminina quando o braço cruza o peito (braço do Par A encosta no seio); fronteira `Arms`/`Torso` serrilhada no ombro (nas classes, a fronteira segue a borda da roupa). A cabeça do Par A **não tem olhos** (só as cavidades) — os olhos entram na etapa da cabeça de cada classe.

---

## 8) Referência

| Peça | Arquivo |
|------|---------|
| Biblioteca do pipeline | `tools/blender/umbra_char_lib.py` |
| Driver (linha de comando) | `tools/blender/umbra_char_build.py` |
| Personagem modular (head + body) | `docs_main/GUIA_PERSONAGEM_HEAD_BODY_UE561.md` |
| Animações da Barbarian (export validado) | `docs_main/ANIMACOES_BARBARIAN_F_PROMPTS.md` |
| Appearance Parts | `docs_main/GUIA_MANAGER_APPEARANCE_PARTS_UE561.md` |
| Modelo pronto + equipamentos + tecido | `docs_main/GUIA_PIPELINE_MODELO_PRONTO_EQUIPAMENTO_UE561.md` |
