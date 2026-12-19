# GUIA — Saia com tecido Chaos (Barbarian v2) (UE 5.6.1)

A saia da Barbarian (`SK_UmbraF_Barbarian_Pants`) passa a ter as abas simuladas como **tecido Chaos**. A perna empurra a aba por colisão com cápsulas, e a aba balança sem atravessar. Não há osso novo nem Blueprint. O **C++ já monta a peça** como seguidora do mesh principal (Leader Pose), e seguidoras simulam o próprio tecido.

> **Atualização (19/12/2026): a saia agora usa a malha de simulação `ClothProxy`**, como o Alchemist e o Martial. O passo a passo atual é o de baixo; os §0, §1 e §3 (criar a partir da seção `Cloth` e pintar à mão) ficam só como histórico. Gerado por `tools/blender/umbra_barbarian_v2_fix.py`, que também corrige o olho sem peso e a emenda do pescoço.

## Passo a passo atual

1. Abra `/Game/Characters/Umbra/BarbarianV2/SK_UmbraF_Barbarian_Pants`.
2. **Tirar o tecido antigo:** clique com o botão esquerdo numa aba da saia, depois com o **direito** → **Remover dados de tecido** (*Remove Clothing Data*). Em **Detalhes do ativo**, categoria **Vestuário** (*Clothing*), apague o item `SK_UmbraF_Barbarian_Pants_Clothing_0` na **lixeira**.
3. Em **Material Slots**, marque **Isolar** no **Elemento 2** (`ClothProxy`). Clique na grade com o esquerdo e depois com o **direito** → **Criar dados de tecido a partir da seção**: **Remove from Mesh** marcado, **Physics Asset** = `PHYS_Barb_F_SkirtCollision` → **Create**.
4. Com **Isolar** desmarcado, botão direito numa aba da saia (**Seção 1**) → **Aplicar dados de tecido...** → o tecido novo.
5. **Ativar pintura de tecido** → selecione o tecido → botão direito na linha **Max Distance** → **Copiar da cor do vértice** → **Vermelho**, fator **30** → **Copiar**. Saia do modo de pintura e salve.

> **Saia deformada, estufada em "pirâmide"?** O tecido ficou com o Physics Asset errado. O painel de criação já vem preenchido com `SK_UmbraF_Barbarian_Pants_PhysicsAsset`, cujas cápsulas (16–19 cm) envolvem a própria saia e empurram o pano. Com o tecido selecionado no painel de pintura, troque **Physics Asset** por `PHYS_Barb_F_SkirtCollision`.
>
> Em 19/12/2026 as cápsulas `thigh_twist_01/02_*` do `PHYS_Barb_F_SkirtCollision` foram reduzidas para 8,6 e 7,8 cm, centradas na coxa: em repouso, nenhum ponto solto da grade fica dentro delas.

As presas, os rebites e a tira diagonal agora fazem parte do tecido e acompanham as abas.

---

## Objetivo

- Andando ou correndo, a coxa empurra a aba da frente e as pernas não atravessam a saia.
- **Não muda:** protocolo, servidor, Manager, esqueleto (`SK_Mannequin`) e animações.
- Por que não deu só com pesos: com peso fixo ou a aba segue a coxa e o tecido estica entre o cinto e a aba, ou a aba segue o quadril e a perna atravessa.

## Dados / Manager

Nada novo. A calça continua cadastrada no item, em **Peças visuais**, com o mesmo path:
`/Game/Characters/Umbra/BarbarianV2/SK_UmbraF_Barbarian_Pants.SK_UmbraF_Barbarian_Pants`.
Em **Esconder no corpo**, deixe tudo desmarcado (a saia é aberta; `Legs` sumiria com as coxas).

---

## 0) Pré-requisitos

1. FBX novo, já exportado: `D:/UmbraArt/characters/barbarian_f/export_v2/SK_UmbraF_Barbarian_Pants.fbx`. A malha tem **dois slots de material**:

   | Slot | Conteúdo | Simula? |
   |------|----------|---------|
   | `Material_0_003` | cinto, alça diagonal, garras e fivelas | Não (skin normal) |
   | `Cloth` | abas da frente, das laterais e de trás e a tira pendurada | **Sim** |

2. Plugin **Chaos Cloth** ativo (vem ligado por padrão na 5.6): **Edit → Plugins → "Chaos Cloth"**.

**Assets:**

| Asset | Path | Observação |
|-------|------|------------|
| Saia | `/Game/Characters/Umbra/BarbarianV2/SK_UmbraF_Barbarian_Pants` | reimportar (§1) |
| Material | `/Game/Characters/Umbra/BarbarianV2/Materials/MI_Barb_F_Pants` | nos **dois** slots |
| Colisão (novo) | `/Game/Characters/Umbra/BarbarianV2/PHYS_Barb_F_SkirtCollision` | criado no §2 |
| Tecido (novo) | `CD_Barb_F_Skirt` (fica dentro do SKM da saia) | criado no §3 |

---

## 1) Reimportar a saia

**Já feito (via MCP, 2026-12-18).** Para refazer à mão:

1. Content Browser → `/Game/Characters/Umbra/BarbarianV2/` → botão direito em **SK_UmbraF_Barbarian_Pants** → **Reimport**.
2. Abra o SKM → painel **Asset Details** → **Material Slots**: devem aparecer `Material_0_003` e `Cloth`.
3. Coloque **MI_Barb_F_Pants** nos **dois** slots → **Save**.

## 2) Cápsulas de colisão (Physics Asset)

O tecido só colide com **esferas e cápsulas** do Physics Asset indicado no tecido (caixas e convexos são ignorados).

**Já feito (via MCP, 2026-12-18):** `PHYS_Barb_F_SkirtCollision` foi gerado a partir de **SK_UmbraF_Barbarian_Body** com cápsulas ajustadas à malha (**Min Bone Size** = 15, sem constraints e sem atribuir a nenhum mesh). São 20 cápsulas: `pelvis`, `spine_02..04`, `clavicle_*`, `upperarm_*`, `lowerarm_*`, `hand_*`, `thigh_twist_01/02_*`, `calf_*` e `foot_*`.

- As pernas ficam em `thigh_twist_01/02_*` e `calf_*` porque é nesses ossos que está o peso da malha (o `thigh_*` não tem vértice).
- Mãos e antebraços ficam de propósito: com os braços para baixo eles batem na saia, e a colisão impede a mão de atravessar a aba.
- Tronco e pés estão fora do alcance do tecido e não interferem.
- A folga vem do **Collision Thickness** (§3.3), então não engorde as cápsulas.

Só ajuste se, no teste, a saia ficar estufada parada: abra o asset e reduza um pouco o raio da cápsula do `pelvis`.

Para refazer à mão: botão direito em **SK_UmbraF_Barbarian_Body** → **Create → Physics Asset → Create** (**Primitive Type** = **Capsule**, **Min Bone Size** = `15`, sem constraints) → renomear para **PHYS_Barb_F_SkirtCollision**.

## 3) Criar e pintar o tecido

### 3.1 Criar a partir da seção `Cloth`

O menu não fica na barra de ferramentas: ele aparece **só ao clicar com o botão direito em cima da malha, na viewport**. O editor em português mostra os nomes traduzidos; se algum texto for diferente, procure a opção equivalente no mesmo menu (em inglês: *Create Clothing Data from Section* / *Apply Clothing Data*).

1. Abra **SK_UmbraF_Barbarian_Pants** (duplo clique).
2. (Opcional) Esconda as armas de pré-visualização: **Animação de Prévia** não interfere; as armas vêm dos sockets e podem ficar.
3. Na viewport, clique com o **botão esquerdo** numa **aba** da saia (a parte de pelo e couro que pende, não o cinto). A seção inteira fica com **contorno destacado**. Para conferir que é a seção certa, marque **Realçar** no **Elemento 1** em *Material Slots*: as abas acendem.
4. Com a aba destacada, clique com o **botão direito** em cima dela. O menu de contexto mostra o título da seção (**Seção 1** / *Section 1*) e as opções de tecido.
5. Passe o mouse em **Criar dados de tecido a partir da seção** (*Create Clothing Data from Section*). Abre um painel ao lado:
   - **Asset Name** (Nome) = `CD_Barb_F_Skirt`
   - **Physics Asset** = `PHYS_Barb_F_SkirtCollision`
   - Clique em **Create** (Criar).
6. Botão direito na aba de novo → **Aplicar dados de tecido** (*Apply Clothing Data*) → escolha **CD_Barb_F_Skirt**.
7. Conferência: **Detalhes do ativo** → **LOD 0** → **Seções** → a seção 1 mostra **Clothing** = `CD_Barb_F_Skirt`.

> Se o botão direito não mostrar opções de tecido: o clique caiu no cinto (seção 0). Clique na ponta de uma aba e tente de novo.

### 3.2 Pintar o Max Distance

O **Max Distance** diz quanto cada vértice pode se afastar da posição animada. Com `0` o vértice fica preso ao skin; com valores maiores ele fica livre.

1. Barra de ferramentas → **Ativar pintura de tecido** (*Activate Cloth Paint*). Abre a aba **Pintura de tecido** (*Clothing*) à direita.
2. Nessa aba, em **Clothing Data** (lista de dados de tecido), clique em **CD_Barb_F_Skirt**. Em **Mask** (Máscara) deixe **Max Distance**.
3. **Encher tudo com 15:** **Tool** (Ferramenta) = **Fill** (Preencher) → **Fill Value** = `15` → clique numa aba. Tudo fica colorido (branco/laranja = solto).
4. **Prender a borda de cima:** **Tool** = **Brush** (Pincel) → **Paint Value** = `0` → **Radius** pequeno (~3) → passe o pincel na **borda de cima do tecido, onde encosta no cinto**, em volta toda (frente, lados e trás) e no topo da tira pendurada. Essa faixa fica preta (preso).
5. **Suavizar a transição:** **Tool** = **Smooth** (Suavizar) → passe 2–3 vezes na faixa logo abaixo da borda preta. A cor deve ir de preto (cinto) a claro (barra) num degradê curto.
6. Resultado esperado:

   | Região | Max Distance | Cor |
   |--------|--------------|-----|
   | Borda de cima (encosta no cinto) | **0** | preto |
   | Faixa logo abaixo (2–3 cm) | **0 → 5** | degradê |
   | Meio e barra das abas | **12–15** | claro |

7. Clique em **Ativar pintura de tecido** de novo para sair do modo pintura → **Save** (Salvar).
8. Teste rápido na própria janela: **Animação de Prévia** → escolha uma animação de corrida da Barbarian; a saia deve balançar.

> A borda de cima **tem** que ficar em 0. É ela que costura o tecido ao cinto, que é rígido. Com valor maior, a aba descola do cinto.

### 3.3 Configuração (painel Clothing → Config do `CD_Barb_F_Skirt`)

| Campo | Valor | Por quê |
|-------|-------|---------|
| **Mass Mode** | Density | modo recomendado pela engine |
| **Density** | `0.6` | couro pesado |
| **Edge Stiffness** / **Bending Stiffness** | `1.0` / `0.4` | não estica, dobra um pouco |
| **Damping** | `0.05` | para de balançar rápido |
| **Collision Thickness** | `1.0` | distância mínima da cápsula |
| **Use Self Collisions** | desligado | custo alto e desnecessário |
| **Gravity Scale** | `1.0` | — |

**Save**.

---

## 4) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| `ApplyLeaderPoseSkeletalPart` | `Source/UmbraEternumUE/Components/UmbraPlayerAppearanceComponent.cpp` | Cria a peça como `USkeletalMeshComponent` seguidora (`SetLeaderPoseComponent`). A seguidora toca a pose do líder e **simula o próprio tecido**; nada desliga a simulação. |
| `ApplyEquipmentVisualOverrides` | `Source/UmbraEternumUE/Core/UmbraGameInstanceEquipmentVisual.cpp` | Equipa/desequipa a calça pelo opcode **117**, igual às outras peças. |

> **Não** adicione AnimBP nem lógica no Event Graph para a saia.

## 5) QA (PIE)

PIE com **Number of Players ≥ 2**, a Barbarian com a calça equipada.

| Cenário | Esperado |
|---------|----------|
| Parada (idle) | A saia assenta em 1–2 s e fica parada, sem tremer |
| Andar e correr | A coxa empurra a aba da frente; a perna não atravessa; a aba volta ao centro |
| Dash / pulo | A aba balança e assenta, sem "explodir" |
| Visto pelo outro client | Mesmo comportamento (o tecido é local, cada client simula o seu) |
| Teleporte (correção da zone, troca de mapa) | A saia não estica até o ponto antigo |

## 6) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| A aba não se mexe | Clothing Data não aplicado na seção, ou Max Distance todo em 0 | §3.1 passo 2 e conferir a pintura (§3.2) |
| A perna ainda atravessa | Cápsula fina ou ausente | §2: conferir `thigh_twist_*`/`calf_*` e subir o **Collision Thickness** para `1.5`–`2` |
| A saia descola do cinto | Borda de cima com Max Distance > 0 | Pintar a borda em 0 |
| A saia fica estufada parada | Cápsula do `pelvis` saindo do quadril | Reduzir o raio ou recuar a cápsula do `pelvis` |
| A saia "explode" no teleporte | Salto grande de posição | Config → **Teleport Distance Threshold** = `300` e **Teleport Rotation Threshold** = `60` |
| A aba treme parada | Cápsula encostada no tecido | Conferir **Mass Mode** = **Density** e subir **Collision Thickness** para `1.5` |
| Queda de FPS com muitos players | Muitas saias simulando | Config → reduzir **Iteration Count**; LOD 1 sem tecido |

## 7) Referência

- Malha e pesos: `D:/UmbraArt/characters/barbarian_f/` (`.blend` em `Downloads/Equipamentos_base/Barbarian/Untitled.blend`).
- Pipeline: `docs_main/GUIA_PIPELINE_PERSONAGENS_UE561.md`.
- Cliente: `UmbraEternumUE/Source/UmbraEternumUE/Components/UmbraPlayerAppearanceComponent.cpp`.

**Fim do guia.**
