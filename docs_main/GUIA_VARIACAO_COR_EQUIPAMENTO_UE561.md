# GUIA — Variação de cor de equipamento (UE 5.6.1)

A mesma malha vira vários conjuntos, cada um com a sua cor. A cor é um **Material Instance** (MI) e vai no
campo **Material (opcional)** de cada peça do item, no Manager. Não há textura nova nem malha nova.

## Objetivo

- Dois itens com a mesma malha aparecem com cores diferentes, no jogador local, nos outros jogadores e na
  seleção de personagem.
- Opcode envolvido: **117** (campo novo no fim do frame). **Não muda:** itens já cadastrados. Campo vazio = a peça
  usa o material da própria malha.
- **Fora do escopo:** cor de pele. A pele é da classe e não do item.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `visual_meshes_json` → `material` | Manager → **Itens** → peça visual → **Material (opcional, /Game/.../MI_Cor)** | Troca o material da peça inteira |

Não há SQL para rodar: o campo fica dentro do JSON que já existia.

---

## 0) Pré-requisitos

1. Fechar as 3 janelas do `zone_server` e recompilar:
   `cd D:\UmbraServerV2\build; cmake --build . --config Release --target zone_server`. Depois, abrir as zones de novo.
2. Com o **Unreal Editor fechado**, compilar o `UmbraEternumUE` (houve mudança em `.h`; Live Coding não serve).
3. Usar o Manager recompilado. Se você abre o da pasta `dist/`, gere-o de novo com `scripts\package_umbra_manager.bat`.
4. O PHP (`helpers/item_visual_helper.php`) já foi copiado para o WAMP.

**Assets prontos: 4 cores para cada conjunto (92 materiais e 92 ícones).**

| Cor | Final do nome | Aparência |
|-----|---------------|-----------|
| Azul | `_Blue` | Azul com metal prata |
| Verde | `_Green` | Verde com metal bronze |
| Roxo | `_Purple` | Roxo com metal ouro |
| Preto | `_Black` | Preto e cinza com metal vermelho |

A lista completa, pronta para copiar, está no **Anexo** no fim do guia. A malha de cada item é a mesma do original.

---

## 1) Criar uma cor nova no editor

Exemplo: peitoral do Martial em verde.

1. No **Content Browser**, abra a pasta `Characters/Umbra/MartialV2/Materials/Variants`.
2. Clique com o botão direito em `MI_Mart_M_Chest_Blue` → **Duplicate**. Dê o nome `MI_Mart_M_Chest_Green`.
3. Dê dois cliques no arquivo novo. À direita, no painel **Details**, abra o grupo **Cor do conjunto**.
4. Marque a caixinha à esquerda do parâmetro e mude o valor. A prévia atualiza na hora.
5. Clique em **Save**.

Para uma peça que ainda não tem variante, clique com o botão direito no MI **original** dela (ex.: `MI_Alch_M_Coat`)
→ **Create Material Instance**. O MI novo herda as texturas do original, e você só mexe nas cores.

| Parâmetro | Original | O que faz |
|-----------|----------|-----------|
| **HueShift** | 0 | Gira todas as cores. 0.33, 0.62 e 0.85 são bons pontos de partida. Cinza e preto quase não mudam |
| **Saturation** | 1 | 0 = preto e branco; acima de 1 = cores mais fortes |
| **Brightness** | 1 | Escurece ou clareia. Peça quase preta precisa de 2 a 4 para a cor aparecer |
| **ClothTint** | 0 | Força da cor do tecido e do couro. 1 = tudo em uma cor só |
| **ClothColor** | cinza | Cor usada pelo **ClothTint** |
| **MetalTint** | 0 | Força da cor do metal. Com 1, o metal não é afetado pelo **HueShift** |
| **MetalColor** | prata | Cor usada pelo **MetalTint** |

Receitas:

- **Trocar só a cor das faixas e manter os tons da peça:** **HueShift** + **MetalTint** = 1 com a cor do metal.
- **Peça de uma cor só:** **ClothTint** entre 0.7 e 1 + **ClothColor**.
- **Ouro:** **MetalColor** R 1.0, G 0.7, B 0.25. **Prata:** 0.85, 0.88, 0.95. **Bronze:** 0.8, 0.45, 0.2.

> O jogo separa metal de tecido pelo canal azul da textura **ORM**. Se a textura não marcar o metal, só
> **ClothTint** terá efeito.

**Não** edite os MIs originais nem o `M_Umbra_PBR_Master` para fazer uma cor: isso muda todos os itens que os usam.

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Aplicação do material | `Components/UmbraPlayerAppearanceComponent.cpp` | Troca todos os materiais da peça (incluindo o tecido Chaos). Vale para armadura, peças extras, elmo e armas. Refaz ao remontar o personagem |
| Leitura do JSON e agregação | `Core/UmbraGameInstanceEquipmentVisual.cpp` | Leva o material junto com a peça vencedora do slot |
| Seleção de personagem | `Core/UmbraGameInstance.cpp` | Lê `material` em `equipped_visual` |
| Rede | `Network/WSBinaryBPFL.cpp` | Envia e lê o campo novo do 117 |
| Ícone do item | `Core/UmbraGameInstance.cpp` (`GetItemIconByID`) | Usa a linha `Item_<id>` do `DT_ItemIcons`; se não houver, usa o **Icon path** do item |
| Bots | `src/zone/BotRules.hpp` | Bots com o item aparecem com a cor dele |

Não adicione lógica no Event Graph.

---

## 3) Manager — passo a passo

1. Abra o **UmbraManager** → **Itens** → **Novo item**.
2. Preencha nome, tipo e slot como no item original do set.
3. Em **Icon path**, cole o ícone do **Anexo**.
4. Em **Peças visuais (padrão)**, clique em **+ Adicionar peça padrão**:
   - **Slot**: o mesmo do item original;
   - **Path SKM/SM**: a malha original;
   - **Material (opcional)**: o MI da cor;
   - as mesmas caixas de **Esconder no corpo** do item original.
5. Se o item original usa **Override por classe**, preencha o campo na peça da classe. Nesse caso, a classe usa só
   as peças dela.
6. Clique em **Criar item**.

O campo aceita `/Game/.../MI_Nome` e também o texto de **Copy Reference** do editor. O Manager recusa path fora de
`/Game/`, com espaço ou acento, ou acima de 256 caracteres.

---

## 3.1) Conjuntos nível 50 (script pronto)

`www/umbra_api/scripts/update_level50_sets_visual_v2.sql` preenche malha, cor e `icon_path` dos 104 itens de armadura de
Barbarian, Templar, Alchemist, Martial, DarkMage e Assassin. No PowerShell:

```powershell
cmd /c "C:\wamp64\bin\mysql\mysql9.1.0\bin\mysql.exe -u root -p umbra_eternum < D:\UmbraServerV2\www\umbra_api\scripts\update_level50_sets_visual_v2.sql"
```

| Conjunto | Cor em todas as classes |
|----------|-------------------------|
| da Fúria (Ofensivo) | Preto com metal vermelho |
| do Bastião (Defensivo) | Azul com prata |
| do Gladiador (PvP) | Roxo com ouro |
| do Caçador (PvE) | Verde com bronze |

O cinto do Alchemist e a saia do Martial e do Assassin são complementos do **Peitoral** (slot `chest`). O item **Cinto** é acessório
e não tem malha. O capuz do Assassin é o item **Elmo**. No fim, o script mostra `itens_com_cor = 104`. A saia da DarkMage e a da Templar são o item
**Calça** (slot `legs`), porque ela não tem calça.

---

## 4) Protocolo

### Opcode 117 (`PlayerEquipmentVisualUpdate`) — trailing4

Depois do trailing3 (`hide_body_slots`), repetido para cada entrada:

| Campo | Tipo | Observação |
|-------|------|------------|
| `material_path` | `u16` + utf8 (até 256 bytes) | **trailing**; frame antigo → vazio. Acima do limite vai vazio, nunca cortado |

A zone só repassa materiais que estão nos itens equipados do jogador. Material não reconhecido é apagado do frame, e
a peça continua com o material da malha.

---

## 5) QA (PIE)

PIE com **Number of Players ≥ 2**.

| Cenário | Esperado |
|---------|----------|
| Player 1 equipa o peitoral azul | Player 1 e Player 2 veem azul com prata |
| Player 1 troca pelo peitoral original | Os dois voltam a ver vermelho com dourado |
| Player 1 usa original e Player 2 usa azul, juntos | Cada um com a sua cor |
| Equipar a saia azul e correr | Parte fixa e tecido na mesma cor; o tecido segue balançando |
| Player 2 entra depois, com o Player 1 já equipado | Vê o Player 1 azul |
| Voltar para a seleção de personagem | O personagem aparece com a cor do item |
| Alchemist e Barbarian sem itens novos | Iguais a antes |

## 6) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Peça com a cor original para você | Cliente não recompilado ou path errado | Procurar no Output Log `[Appearance] Falha ao carregar material` e conferir o path |
| Você vê a cor, o outro jogador não | Zone antiga rodando | Recompilar e reiniciar as zones (seção 0) |
| O campo some depois de salvar o item | `item_visual_helper.php` antigo no WAMP, ou path inválido | `scripts_main\sync_umbra_api_to_wamp.bat` |
| O campo não aparece no Manager | Manager antigo | Gerar de novo (seção 0, item 3) |
| Item sem ícone no inventário | **Icon path** vazio ou errado | Procurar `Ícone do item <id> não carregou` no Output Log e corrigir no Manager |
| Aparece um ícone antigo | O item tem linha própria no `DT_ItemIcons`, que tem prioridade | Trocar ou apagar a linha `Item_<id>` |
| **HueShift** não muda nada | Peça quase preta ou cinza | Usar **Brightness** + **ClothTint** |
| Metal mudou de cor junto com o tecido | **MetalTint** em 0 | Pôr **MetalTint** em 1 e escolher **MetalColor** |
| Todos os personagens mudaram de cor | Valor alterado no master | Voltar o padrão (coluna **Original**). Cópia do master anterior: `D:\UmbraArt\backup_ue\2026-12-19\` |

## 7) Referência de código

- Servidor: `src/zone/MovementProtocol.hpp`, `MovementServer.hpp`, `MovementSessionAuth.hpp`, `BotRules.hpp`
- Testes: `tests/test_zone.cpp` (`EquipmentVisualProtocolTest`), `tests/test_arena_bots.cpp` (`BotVisual`)
- PHP: `www/umbra_api/helpers/item_visual_helper.php`
- Manager: `Models/ItemVisualMeshRow.cs`, `ViewModels/MainViewModel.ItemVisual.cs`, `Views/ItemsEditorView.xaml`

## Anexo — caminhos para copiar

Mesma ordem em cada bloco: azul, verde, roxo, preto.

### Martial

**Peitoral** — malha `/Game/Characters/Umbra/MartialV2/SK_UmbraM_Martial_Chest`

```
/Game/Characters/Umbra/MartialV2/Materials/Variants/MI_Mart_M_Chest_Blue
/Game/Characters/Umbra/MartialV2/Materials/Variants/MI_Mart_M_Chest_Green
/Game/Characters/Umbra/MartialV2/Materials/Variants/MI_Mart_M_Chest_Purple
/Game/Characters/Umbra/MartialV2/Materials/Variants/MI_Mart_M_Chest_Black
/Game/Characters/Umbra/MartialV2/ICO_Mart_M_Chest_Blue
/Game/Characters/Umbra/MartialV2/ICO_Mart_M_Chest_Green
/Game/Characters/Umbra/MartialV2/ICO_Mart_M_Chest_Purple
/Game/Characters/Umbra/MartialV2/ICO_Mart_M_Chest_Black
```

**Calça** — malha `/Game/Characters/Umbra/MartialV2/SK_UmbraM_Martial_Pants`

```
/Game/Characters/Umbra/MartialV2/Materials/Variants/MI_Mart_M_Pants_Blue
/Game/Characters/Umbra/MartialV2/Materials/Variants/MI_Mart_M_Pants_Green
/Game/Characters/Umbra/MartialV2/Materials/Variants/MI_Mart_M_Pants_Purple
/Game/Characters/Umbra/MartialV2/Materials/Variants/MI_Mart_M_Pants_Black
/Game/Characters/Umbra/MartialV2/ICO_Mart_M_Pants_Blue
/Game/Characters/Umbra/MartialV2/ICO_Mart_M_Pants_Green
/Game/Characters/Umbra/MartialV2/ICO_Mart_M_Pants_Purple
/Game/Characters/Umbra/MartialV2/ICO_Mart_M_Pants_Black
```

**Saia** — malha `/Game/Characters/Umbra/MartialV2/SK_UmbraM_Martial_Skirt`

```
/Game/Characters/Umbra/MartialV2/Materials/Variants/MI_Mart_M_Skirt_Blue
/Game/Characters/Umbra/MartialV2/Materials/Variants/MI_Mart_M_Skirt_Green
/Game/Characters/Umbra/MartialV2/Materials/Variants/MI_Mart_M_Skirt_Purple
/Game/Characters/Umbra/MartialV2/Materials/Variants/MI_Mart_M_Skirt_Black
/Game/Characters/Umbra/MartialV2/ICO_Mart_M_Skirt_Blue
/Game/Characters/Umbra/MartialV2/ICO_Mart_M_Skirt_Green
/Game/Characters/Umbra/MartialV2/ICO_Mart_M_Skirt_Purple
/Game/Characters/Umbra/MartialV2/ICO_Mart_M_Skirt_Black
```

**Luvas** — malha `/Game/Characters/Umbra/MartialV2/SK_UmbraM_Martial_Gloves`

```
/Game/Characters/Umbra/MartialV2/Materials/Variants/MI_Mart_M_Gloves_Blue
/Game/Characters/Umbra/MartialV2/Materials/Variants/MI_Mart_M_Gloves_Green
/Game/Characters/Umbra/MartialV2/Materials/Variants/MI_Mart_M_Gloves_Purple
/Game/Characters/Umbra/MartialV2/Materials/Variants/MI_Mart_M_Gloves_Black
/Game/Characters/Umbra/MartialV2/ICO_Mart_M_Gloves_Blue
/Game/Characters/Umbra/MartialV2/ICO_Mart_M_Gloves_Green
/Game/Characters/Umbra/MartialV2/ICO_Mart_M_Gloves_Purple
/Game/Characters/Umbra/MartialV2/ICO_Mart_M_Gloves_Black
```

**Botas** — malha `/Game/Characters/Umbra/MartialV2/SK_UmbraM_Martial_Boots`

```
/Game/Characters/Umbra/MartialV2/Materials/Variants/MI_Mart_M_Boots_Blue
/Game/Characters/Umbra/MartialV2/Materials/Variants/MI_Mart_M_Boots_Green
/Game/Characters/Umbra/MartialV2/Materials/Variants/MI_Mart_M_Boots_Purple
/Game/Characters/Umbra/MartialV2/Materials/Variants/MI_Mart_M_Boots_Black
/Game/Characters/Umbra/MartialV2/ICO_Mart_M_Boots_Blue
/Game/Characters/Umbra/MartialV2/ICO_Mart_M_Boots_Green
/Game/Characters/Umbra/MartialV2/ICO_Mart_M_Boots_Purple
/Game/Characters/Umbra/MartialV2/ICO_Mart_M_Boots_Black
```

### Alchemist

**Casaco** — malha `/Game/Characters/Umbra/AlchemistV2/SK_UmbraM_Alchemist_Coat`

```
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Coat_Blue
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Coat_Green
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Coat_Purple
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Coat_Black
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Coat_Blue
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Coat_Green
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Coat_Purple
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Coat_Black
```

**Calça** — malha `/Game/Characters/Umbra/AlchemistV2/SK_UmbraM_Alchemist_Pants`

```
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Pants_Blue
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Pants_Green
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Pants_Purple
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Pants_Black
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Pants_Blue
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Pants_Green
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Pants_Purple
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Pants_Black
```

**Luvas** — malha `/Game/Characters/Umbra/AlchemistV2/SK_UmbraM_Alchemist_Gloves`

```
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Gloves_Blue
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Gloves_Green
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Gloves_Purple
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Gloves_Black
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Gloves_Blue
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Gloves_Green
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Gloves_Purple
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Gloves_Black
```

**Botas** — malha `/Game/Characters/Umbra/AlchemistV2/SK_UmbraM_Alchemist_Boots`

```
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Boots_Blue
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Boots_Green
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Boots_Purple
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Boots_Black
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Boots_Blue
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Boots_Green
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Boots_Purple
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Boots_Black
```

**Cinto** — malha `/Game/Characters/Umbra/AlchemistV2/SK_UmbraM_Alchemist_Belt`

```
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Belt_Blue
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Belt_Green
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Belt_Purple
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Belt_Black
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Belt_Blue
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Belt_Green
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Belt_Purple
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Belt_Black
```

**Óculos** — malha `/Game/Characters/Umbra/AlchemistV2/SK_UmbraM_Alchemist_Goggles`

```
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Goggles_Blue
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Goggles_Green
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Goggles_Purple
/Game/Characters/Umbra/AlchemistV2/Materials/Variants/MI_Alch_M_Goggles_Black
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Goggles_Blue
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Goggles_Green
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Goggles_Purple
/Game/Characters/Umbra/AlchemistV2/ICO_Alch_M_Goggles_Black
```

### Barbarian

**Peitoral** — malha `/Game/Characters/Umbra/BarbarianV2/SK_UmbraF_Barbarian_Chest`

```
/Game/Characters/Umbra/BarbarianV2/Materials/Variants/MI_Barb_F_Chest_Blue
/Game/Characters/Umbra/BarbarianV2/Materials/Variants/MI_Barb_F_Chest_Green
/Game/Characters/Umbra/BarbarianV2/Materials/Variants/MI_Barb_F_Chest_Purple
/Game/Characters/Umbra/BarbarianV2/Materials/Variants/MI_Barb_F_Chest_Black
/Game/Characters/Umbra/BarbarianV2/ICO_Barb_F_Chest_Blue
/Game/Characters/Umbra/BarbarianV2/ICO_Barb_F_Chest_Green
/Game/Characters/Umbra/BarbarianV2/ICO_Barb_F_Chest_Purple
/Game/Characters/Umbra/BarbarianV2/ICO_Barb_F_Chest_Black
```

**Calça** — malha `/Game/Characters/Umbra/BarbarianV2/SK_UmbraF_Barbarian_Pants`

```
/Game/Characters/Umbra/BarbarianV2/Materials/Variants/MI_Barb_F_Pants_Blue
/Game/Characters/Umbra/BarbarianV2/Materials/Variants/MI_Barb_F_Pants_Green
/Game/Characters/Umbra/BarbarianV2/Materials/Variants/MI_Barb_F_Pants_Purple
/Game/Characters/Umbra/BarbarianV2/Materials/Variants/MI_Barb_F_Pants_Black
/Game/Characters/Umbra/BarbarianV2/ICO_Barb_F_Pants_Blue
/Game/Characters/Umbra/BarbarianV2/ICO_Barb_F_Pants_Green
/Game/Characters/Umbra/BarbarianV2/ICO_Barb_F_Pants_Purple
/Game/Characters/Umbra/BarbarianV2/ICO_Barb_F_Pants_Black
```

**Luvas** — malha `/Game/Characters/Umbra/BarbarianV2/SK_UmbraF_Barbarian_Gloves`

```
/Game/Characters/Umbra/BarbarianV2/Materials/Variants/MI_Barb_F_Gloves_Blue
/Game/Characters/Umbra/BarbarianV2/Materials/Variants/MI_Barb_F_Gloves_Green
/Game/Characters/Umbra/BarbarianV2/Materials/Variants/MI_Barb_F_Gloves_Purple
/Game/Characters/Umbra/BarbarianV2/Materials/Variants/MI_Barb_F_Gloves_Black
/Game/Characters/Umbra/BarbarianV2/ICO_Barb_F_Gloves_Blue
/Game/Characters/Umbra/BarbarianV2/ICO_Barb_F_Gloves_Green
/Game/Characters/Umbra/BarbarianV2/ICO_Barb_F_Gloves_Purple
/Game/Characters/Umbra/BarbarianV2/ICO_Barb_F_Gloves_Black
```

**Botas** — malha `/Game/Characters/Umbra/BarbarianV2/SK_UmbraF_Barbarian_Boots`

```
/Game/Characters/Umbra/BarbarianV2/Materials/Variants/MI_Barb_F_Boots_Blue
/Game/Characters/Umbra/BarbarianV2/Materials/Variants/MI_Barb_F_Boots_Green
/Game/Characters/Umbra/BarbarianV2/Materials/Variants/MI_Barb_F_Boots_Purple
/Game/Characters/Umbra/BarbarianV2/Materials/Variants/MI_Barb_F_Boots_Black
/Game/Characters/Umbra/BarbarianV2/ICO_Barb_F_Boots_Blue
/Game/Characters/Umbra/BarbarianV2/ICO_Barb_F_Boots_Green
/Game/Characters/Umbra/BarbarianV2/ICO_Barb_F_Boots_Purple
/Game/Characters/Umbra/BarbarianV2/ICO_Barb_F_Boots_Black
```

### DarkMage

**Peitoral** — malha `/Game/Characters/Umbra/DarkMageV2/SK_UmbraF_DarkMage_Chest`

```
/Game/Characters/Umbra/DarkMageV2/Materials/Variants/MI_Dark_F_Chest_Blue
/Game/Characters/Umbra/DarkMageV2/Materials/Variants/MI_Dark_F_Chest_Green
/Game/Characters/Umbra/DarkMageV2/Materials/Variants/MI_Dark_F_Chest_Purple
/Game/Characters/Umbra/DarkMageV2/Materials/Variants/MI_Dark_F_Chest_Black
/Game/Characters/Umbra/DarkMageV2/ICO_Dark_F_Chest_Blue
/Game/Characters/Umbra/DarkMageV2/ICO_Dark_F_Chest_Green
/Game/Characters/Umbra/DarkMageV2/ICO_Dark_F_Chest_Purple
/Game/Characters/Umbra/DarkMageV2/ICO_Dark_F_Chest_Black
```

**Saia (item Calça)** — malha `/Game/Characters/Umbra/DarkMageV2/SK_UmbraF_DarkMage_Skirt`

```
/Game/Characters/Umbra/DarkMageV2/Materials/Variants/MI_Dark_F_Skirt_Blue
/Game/Characters/Umbra/DarkMageV2/Materials/Variants/MI_Dark_F_Skirt_Green
/Game/Characters/Umbra/DarkMageV2/Materials/Variants/MI_Dark_F_Skirt_Purple
/Game/Characters/Umbra/DarkMageV2/Materials/Variants/MI_Dark_F_Skirt_Black
/Game/Characters/Umbra/DarkMageV2/ICO_Dark_F_Skirt_Blue
/Game/Characters/Umbra/DarkMageV2/ICO_Dark_F_Skirt_Green
/Game/Characters/Umbra/DarkMageV2/ICO_Dark_F_Skirt_Purple
/Game/Characters/Umbra/DarkMageV2/ICO_Dark_F_Skirt_Black
```

**Luvas** — malha `/Game/Characters/Umbra/DarkMageV2/SK_UmbraF_DarkMage_Gloves`

```
/Game/Characters/Umbra/DarkMageV2/Materials/Variants/MI_Dark_F_Gloves_Blue
/Game/Characters/Umbra/DarkMageV2/Materials/Variants/MI_Dark_F_Gloves_Green
/Game/Characters/Umbra/DarkMageV2/Materials/Variants/MI_Dark_F_Gloves_Purple
/Game/Characters/Umbra/DarkMageV2/Materials/Variants/MI_Dark_F_Gloves_Black
/Game/Characters/Umbra/DarkMageV2/ICO_Dark_F_Gloves_Blue
/Game/Characters/Umbra/DarkMageV2/ICO_Dark_F_Gloves_Green
/Game/Characters/Umbra/DarkMageV2/ICO_Dark_F_Gloves_Purple
/Game/Characters/Umbra/DarkMageV2/ICO_Dark_F_Gloves_Black
```

**Botas** — malha `/Game/Characters/Umbra/DarkMageV2/SK_UmbraF_DarkMage_Boots`

```
/Game/Characters/Umbra/DarkMageV2/Materials/Variants/MI_Dark_F_Boots_Blue
/Game/Characters/Umbra/DarkMageV2/Materials/Variants/MI_Dark_F_Boots_Green
/Game/Characters/Umbra/DarkMageV2/Materials/Variants/MI_Dark_F_Boots_Purple
/Game/Characters/Umbra/DarkMageV2/Materials/Variants/MI_Dark_F_Boots_Black
/Game/Characters/Umbra/DarkMageV2/ICO_Dark_F_Boots_Blue
/Game/Characters/Umbra/DarkMageV2/ICO_Dark_F_Boots_Green
/Game/Characters/Umbra/DarkMageV2/ICO_Dark_F_Boots_Purple
/Game/Characters/Umbra/DarkMageV2/ICO_Dark_F_Boots_Black
```

### Templar

**Peitoral (com a capa)** — malha `/Game/Characters/Umbra/TemplarV2/SK_UmbraF_Templar_Chest`

```
/Game/Characters/Umbra/TemplarV2/Materials/Variants/MI_Temp_F_Chest_Blue
/Game/Characters/Umbra/TemplarV2/Materials/Variants/MI_Temp_F_Chest_Green
/Game/Characters/Umbra/TemplarV2/Materials/Variants/MI_Temp_F_Chest_Purple
/Game/Characters/Umbra/TemplarV2/Materials/Variants/MI_Temp_F_Chest_Black
/Game/Characters/Umbra/TemplarV2/ICO_Temp_F_Chest_Blue
/Game/Characters/Umbra/TemplarV2/ICO_Temp_F_Chest_Green
/Game/Characters/Umbra/TemplarV2/ICO_Temp_F_Chest_Purple
/Game/Characters/Umbra/TemplarV2/ICO_Temp_F_Chest_Black
```

**Saia de placas (item Calça)** — malha `/Game/Characters/Umbra/TemplarV2/SK_UmbraF_Templar_Skirt`

```
/Game/Characters/Umbra/TemplarV2/Materials/Variants/MI_Temp_F_Skirt_Blue
/Game/Characters/Umbra/TemplarV2/Materials/Variants/MI_Temp_F_Skirt_Green
/Game/Characters/Umbra/TemplarV2/Materials/Variants/MI_Temp_F_Skirt_Purple
/Game/Characters/Umbra/TemplarV2/Materials/Variants/MI_Temp_F_Skirt_Black
/Game/Characters/Umbra/TemplarV2/ICO_Temp_F_Skirt_Blue
/Game/Characters/Umbra/TemplarV2/ICO_Temp_F_Skirt_Green
/Game/Characters/Umbra/TemplarV2/ICO_Temp_F_Skirt_Purple
/Game/Characters/Umbra/TemplarV2/ICO_Temp_F_Skirt_Black
```

**Luvas** — malha `/Game/Characters/Umbra/TemplarV2/SK_UmbraF_Templar_Gloves`

```
/Game/Characters/Umbra/TemplarV2/Materials/Variants/MI_Temp_F_Gloves_Blue
/Game/Characters/Umbra/TemplarV2/Materials/Variants/MI_Temp_F_Gloves_Green
/Game/Characters/Umbra/TemplarV2/Materials/Variants/MI_Temp_F_Gloves_Purple
/Game/Characters/Umbra/TemplarV2/Materials/Variants/MI_Temp_F_Gloves_Black
/Game/Characters/Umbra/TemplarV2/ICO_Temp_F_Gloves_Blue
/Game/Characters/Umbra/TemplarV2/ICO_Temp_F_Gloves_Green
/Game/Characters/Umbra/TemplarV2/ICO_Temp_F_Gloves_Purple
/Game/Characters/Umbra/TemplarV2/ICO_Temp_F_Gloves_Black
```

**Botas** — malha `/Game/Characters/Umbra/TemplarV2/SK_UmbraF_Templar_Boots`

```
/Game/Characters/Umbra/TemplarV2/Materials/Variants/MI_Temp_F_Boots_Blue
/Game/Characters/Umbra/TemplarV2/Materials/Variants/MI_Temp_F_Boots_Green
/Game/Characters/Umbra/TemplarV2/Materials/Variants/MI_Temp_F_Boots_Purple
/Game/Characters/Umbra/TemplarV2/Materials/Variants/MI_Temp_F_Boots_Black
/Game/Characters/Umbra/TemplarV2/ICO_Temp_F_Boots_Blue
/Game/Characters/Umbra/TemplarV2/ICO_Temp_F_Boots_Green
/Game/Characters/Umbra/TemplarV2/ICO_Temp_F_Boots_Purple
/Game/Characters/Umbra/TemplarV2/ICO_Temp_F_Boots_Black
```

### Assassin

**Elmo (capuz)** — malha `/Game/Characters/Umbra/AssassinV2/SK_UmbraM_Assassin_Hood`

```
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Hood_Blue
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Hood_Green
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Hood_Purple
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Hood_Black
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Hood_Blue
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Hood_Green
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Hood_Purple
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Hood_Black
```

**Peitoral** — malha `/Game/Characters/Umbra/AssassinV2/SK_UmbraM_Assassin_Chest`

```
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Chest_Blue
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Chest_Green
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Chest_Purple
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Chest_Black
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Chest_Blue
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Chest_Green
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Chest_Purple
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Chest_Black
```

**Saia (vai junto do Peitoral)** — malha `/Game/Characters/Umbra/AssassinV2/SK_UmbraM_Assassin_Skirt`

```
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Skirt_Blue
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Skirt_Green
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Skirt_Purple
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Skirt_Black
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Skirt_Blue
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Skirt_Green
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Skirt_Purple
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Skirt_Black
```

**Luvas (sem dedos)** — malha `/Game/Characters/Umbra/AssassinV2/SK_UmbraM_Assassin_Gloves`

```
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Gloves_Blue
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Gloves_Green
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Gloves_Purple
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Gloves_Black
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Gloves_Blue
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Gloves_Green
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Gloves_Purple
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Gloves_Black
```

**Calça** — malha `/Game/Characters/Umbra/AssassinV2/SK_UmbraM_Assassin_Pants`

```
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Pants_Blue
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Pants_Green
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Pants_Purple
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Pants_Black
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Pants_Blue
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Pants_Green
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Pants_Purple
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Pants_Black
```

**Botas** — malha `/Game/Characters/Umbra/AssassinV2/SK_UmbraM_Assassin_Boots`

```
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Boots_Blue
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Boots_Green
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Boots_Purple
/Game/Characters/Umbra/AssassinV2/Materials/Variants/MI_Assa_M_Boots_Black
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Boots_Blue
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Boots_Green
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Boots_Purple
/Game/Characters/Umbra/AssassinV2/ICO_Assa_M_Boots_Black
```

**Fim do guia.**
