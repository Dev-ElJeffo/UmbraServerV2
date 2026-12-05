# GUIA — Inventário com abas, equipamento no inventário e tela de personagem nova (UE 5.6.1)

O inventário agora tem **4 abas de 25 slots** e um **painel de equipamento** com uma peça por slot. Ele também ganhou **filtro**, **busca**, **organizar no servidor**, **cadeado**, selo **"Novo"**, **comparação no tooltip** e **poder (gear score)**. A tela de personagem ficou só com perfil e atributos, e a inspeção de outro jogador abre numa janela própria. O **C++ já faz tudo**: grade, abas, arrastar/soltar, cliques e visuais. Os WBPs só definem a Parent Class e o layout.

## Objetivo

- **Bolsa:**
  - abas **1–2** (slots 0–49) para todos;
  - abas **3–4** (50–99) bloqueadas até um item futuro liberar. Hoje quem libera é o Manager.
- **Equipamento:** sai da tela de personagem e vai para o inventário.
  - São 14 slots: Cabeça, Peito, Pernas, Pés, Mãos, Arma, Secundária, Anel, Amuleto, Colar, Brinco, Bracelete, **Cinto** (novo) e Montaria.
  - Vazio, o slot mostra o nome da peça.
- **Armazém:** passa de `slot_index` 50–149 para **1000–1099** (migração SQL). A UI do armazém continua usando 0–99.
- **Protocolo WS:** nada muda. O inventário segue por HTTP (VaRest → PHP).

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `players.inventory_extra_tabs` (0–2) | Manager → **Inspetor de jogador** → botão **Abas da bolsa** | Capacidade = 50 + 25 × abas extras |
| `player_inventory.is_locked` | Jogo: **Ctrl + clique direito** no item | Item travado não pode ser vendido, deletado, trocado, enviado, anunciado, listado na loja, guardado pelo "Guardar tudo" nem mexido pelo "Organizar" |
| `item_templates.equipment_slot` = `belt` | Manager → **Itens** → Slot de equipamento → **Cinto** | Peça que vai no slot Cinto |
| `player_inventory.slot_index` | — | 0–99 bolsa · 1000–1099 armazém · negativo = equipado/leilão |

SQL (rodar **nesta ordem**, uma vez; os três são idempotentes):

```bat
set MYSQL=C:\wamp64\bin\mysql\mysql9.1.0\bin\mysql.exe
%MYSQL% -u root -p umbra_eternum < www\umbra_api\scripts\add_storage_slot_range_1000.sql
%MYSQL% -u root -p umbra_eternum < www\umbra_api\scripts\add_inventory_tabs_and_lock.sql
%MYSQL% -u root -p umbra_eternum < www\umbra_api\scripts\add_equipment_slot_belt.sql
```

> `add_storage_slot_range_1000.sql` move o armazém (+950) **uma vez só**, guardado por `schema_version = 'inv_storage_1000'`. Rodar de novo não mexe em nada.
> Rode-o **antes** de liberar abas 3–4 para alguém; senão itens do armazém antigo (50–99) apareceriam na bolsa.

---

## 0) Pré-requisitos

1. **Parar a zone**, depois rodar o SQL acima na ordem.
2. PHP sincronizado com o WAMP: `scripts_main\sync_umbra_api_to_wamp.bat` (ou `/sync-wamp`).
3. `zone_server` recompilado (já compila) e reiniciado. O loot, os consumíveis e as missões agora só olham a bolsa (0–99) e respeitam a capacidade.
4. **Rebuild do editor** (módulo `UmbraEternumUE`): há classes novas, então o Live Coding não basta.
5. **Parar o PIE** antes de editar o Designer.

**Assets:**

| Asset | Path | Parent Class |
|-------|------|--------------|
| WBP_Inventory | `/Game/Widgets/UI/Inventory/WBP_Inventory` | `UmbraInventoryWidget` (já é) |
| WBP_InventorySlot | `/Game/Widgets/UI/Inventory/WBP_InventorySlot` | `UmbraInventorySlotWidget` (já é) |
| WBP_EquipmentSlot | `/Game/Widgets/UI/CharacterInfo/WBP_EquipmentSlot` | **`UmbraEquipmentSlotWidget`** (reparent) |
| **WBP_EquipmentPanel** (novo) | `/Game/Widgets/UI/Inventory/WBP_EquipmentPanel` | `UmbraEquipmentPanelWidget` |
| **WBP_InspectPlayer** (novo) | `/Game/Widgets/UI/CharacterInfo/WBP_InspectPlayer` | `UmbraInspectPlayerWidget` |
| WBP_CharacterInfo1 | `/Game/Widgets/UI/CharacterInfo/WBP_CharacterInfo1` | `UmbraCharacterInfoWidget` (já é) |

---

## 1) WBP_EquipmentSlot — reparent e limpeza

1. Abrir o WBP → **File → Reparent Blueprint** → **UmbraEquipmentSlotWidget**.
2. **My Blueprint:** apagar a variável **EquipmentSlot** do BP. O C++ usa `EquipSlotType`, preenchido pelo painel.
3. **Event Graph:** apagar os nós de **OnDrop**, **OnMouseButtonDoubleClick**, **OnMouseButtonDown** e **OnDragDetected**. O C++ equipa, desequipa e arrasta.
4. **Designer:** manter `Image_ItemIcon` e, se houver, `Text_Quantity`. Acrescentar:

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `Image_ItemIcon` | `Image` | Sim (por nome) | Ícone da peça equipada |
| `Text_SlotLabel` | `TextBlock` | Não | Nome da peça quando vazio ("Cabeça", "Cinto"...) |
| `Image_Placeholder` | `Image` | Não | Silhueta da peça quando vazio (textura em **Placeholder Icon**) |
| `Border_Highlight` | `Border` | Não | Fica verde quando você arrasta um item que vai neste slot |
| `Border_Rarity` | `Border` | Não | Moldura na cor da raridade |

5. Em **Class Defaults**, **Placeholder Icon** é opcional, por instância. Ex.: `/Game/UI/Icons/Equip/T_Equip_Belt.T_Equip_Belt`.
6. **Compile** + **Save**.

## 2) WBP_EquipmentPanel (novo)

1. **Content Browser** → `/Game/Widgets/UI/Inventory/` → **User Interface → Widget Blueprint** → parent **UmbraEquipmentPanelWidget** → nome `WBP_EquipmentPanel`.
2. Montar o "boneco" com 14 instâncias de **WBP_EquipmentSlot**, com estes nomes **exatos**. O tipo vem do nome, então não é preciso preencher nada:

```
[Root — SizeBox ~ 260×360]
  Overlay
    Image (silhueta do personagem, opcional)
    Canvas / Grid com os slots:
      Slot_Head        Slot_Necklace   Slot_Amulet
      Slot_Chest       Slot_Earring    Slot_Ring
      Slot_Hands       Slot_Belt       Slot_Bracelet
      Slot_Legs        Slot_MainHand   Slot_OffHand
      Slot_Feet        Slot_Mount
    Text_GearScore   ← "Poder: 1.234"
```

| Nome do bind | Tipo | Função |
|--------------|------|--------|
| `Slot_Head` … `Slot_Mount` (14) | `WBP_EquipmentSlot` | Slot da peça (nome = tipo) |
| `Text_GearScore` | `TextBlock` | Soma do poder dos itens equipados (montaria não conta) |

3. **Compile** + **Save**.

> **Montado via MCP:** root `Canvas_Equipment` (236×412) com `Border_PanelBg`, slots de 64×64 em grade 3×5 e `Text_GearScore` embaixo. Como o root é Canvas (sem tamanho desejado), o WBP que usa o painel precisa colocá-lo dentro de uma **SizeBox 236×412** (`SizeBox_Equipment` no `WBP_Inventory` e no `WBP_InspectPlayer`).

## 3) WBP_Inventory — grade em C++, abas, filtros e painel

### 3.1 Limpar o Graph

- Apagar a função **CreateInventorySlots** e todos os nós do Event Graph que criam, preenchem ou atualizam slots (loops sobre `CurrentInventory`, `OnInventoryLoaded` → `UpdateSlot...`, `RefreshInventory`).
- Manter só arrastar a janela, fechar e o botão de deletar, se ainda estiverem no BP.
- Apagar o painel antigo onde os 50 slots eram criados.

### 3.2 Hierarquia nova

```
[Border_Window]
  VerticalBox
    Border_TitleBar (Text_WindowTitle, Btn_WindowClose)
    HorizontalBox
      EquipmentPanel            ← WBP_EquipmentPanel (NOVO)
      VerticalBox
        HorizontalBox (abas)
          Btn_Tab1 [Text "1"]
          Btn_Tab2 [Text "2"]
          Btn_Tab3 [Overlay: Text "3" + Image_TabLock3]
          Btn_Tab4 [Overlay: Text "4" + Image_TabLock4]
        HorizontalBox (filtros)
          Btn_Filter_All  Btn_Filter_Equipment  Btn_Filter_Consumable
          Btn_Filter_Material  Btn_Filter_Quest  Btn_Filter_Other
        HorizontalBox
          Input_Search (EditableTextBox, hint "Buscar...")
          Combo_SortMode (ComboBoxString, sem opções — o C++ preenche)
          Btn_Sort [Text "Organizar"]
        Grid_InventorySlots     ← UniformGridPanel (NOVO, vazio)
        HorizontalBox
          Text_ItemCount   Text_Gold_Info   BTN_Delete_Item
        Text_ActionStatus
```

| Nome do bind | Tipo | Função |
|--------------|------|--------|
| `Grid_InventorySlots` | `UniformGridPanel` | O C++ cria 25 `WBP_InventorySlot` (5×5) e troca o conteúdo ao mudar de aba |
| `EquipmentPanel` | `WBP_EquipmentPanel` | Equipamento do personagem (arrastar da bolsa equipa) |
| `Btn_Tab1`…`Btn_Tab4` | `Button` | Abas. A bloqueada fica desabilitada, com a tooltip "Aba bloqueada…" |
| `Image_TabLock3`, `Image_TabLock4` | `Image` | Cadeado; some quando a aba é liberada |
| `Btn_Filter_*` (6) | `Button` | Filtro visual: esmaece o que não bate, sem mover nada |
| `Input_Search` | `EditableTextBox` | Busca por nome; esmaece o resto |
| `Combo_SortMode` | `ComboBoxString` | Tipo / Raridade / Valor / Nível / Nome |
| `Btn_Sort` | `Button` | Organiza no servidor (junta pilhas e reordena a bolsa toda) |
| `Text_ItemCount` | `TextBlock` | "Itens: N/50" (ou /75, /100) |
| `Text_ActionStatus` | `TextBlock` | Erro de cadeado/organizar (vermelho) |

**Class Defaults (opcional):**
- **Inventory Slot Class**: vazio usa `WBP_InventorySlot`;
- **Grid Columns** = 5.

### 3.3 WBP_InventorySlot — binds novos (opcionais)

| Nome do bind | Tipo | Função |
|--------------|------|--------|
| `Border_Rarity` | `Border` | Moldura na cor da raridade |
| `Image_Lock` | `Image` | Cadeado do item travado |
| `Badge_New` | `Image` ou `TextBlock` ("Novo") | Item que chegou nesta sessão; some no hover |

Deixe **Visibility = Collapsed** em `Image_Lock` e `Badge_New`, porque o C++ liga os dois. O Graph do slot pode ficar como está: na grade nova, o slot roda em **modo nativo** e não passa pelo Graph. No armazém, na troca, no loot e no correio o comportamento antigo continua.

## 4) WBP_CharacterInfo1 — layout compacto (fase 9)

O WBP já foi refeito via MCP: a janela passou de **820×960** para **440×640** (ancorada à esquerda, centro vertical, `position` 24,0). Não tem Graph. Os binds são os mesmos de antes, e entrou um novo: `Text_GearScore`.

```
Border_Window (440×640)
  VB_Root
    Border_TitleBar > HB_TitleBar: Text_WindowTitle ("Personagem")  Btn_Close ("✕")
    Border_Header > VB_Header
      HB_NameRow: [VB_NameLevel: Text_Name / Text_Level]  Text_GearScore ("Poder N")
      SizeBox_Exp (altura 6) > ProgressBar_EXP
      HB_ExpRow: Text_EXP  Text_Total_EXP (o C++ esconde)
    VB_BodyWrap > VB_Body
      Text_Section_Profile  "Perfil"
      Border_Section_Profile > HB_Profile: 2 colunas (Classe, Facção, Guilda, Título | PvP, Caos, Honra)
      Text_Section_Attributes  "Atributos"
      Border_Section_Attributes > VB_Attributes:
        Border_Row_Strength > HB_Strength: Text_Strength  Btn_Minus_Strength ("-")  Btn_Plus_Strength ("+")
        … Dexterity, Intelligence, Vitality, Luck; depois Text_Health, Text_Mana
      Text_Section_Combat  "Combate"
      Border_Section_Combat > HB_Combat: VB_Offense (PhysAtk, MagAtk, CritRate, DoubleRate, Accuracy, MoveSpeed)
                                         VB_Defense (PhysDef, MagDef, CritRes, DoubleRes, Dodge)
    Border_Footer > HB_Footer: Text_UnspentPoints  BTN_OpenCc  Btn_Reset  Btn_Apply
```

- **Convenção de nomes do design system:**
  - `Text_Section_*` vira título de seção (dourado, caixa alta);
  - `Border_Section_*` vira cartão (superfície arredondada);
  - `Border_Row_*` é transparente e só serve de âncora da tooltip.
- Cada valor fica em `Border_Row_X` → `HB_X` → `Text_X`. O C++ insere o rótulo ("Força") antes do valor e põe a **tooltip no Border mais próximo**.
- Se o conteúdo não couber (fonte maior, valores enormes), aumente a altura de `Border_Window` em **Slot → Size Y**. Não precisa de ScrollBox.

## 4.1) Armazém (WBP_Storage) — grade nativa em C++

O Graph do `WBP_Storage` foi apagado (77 nós, as funções `OnDrop`/`LoadStorageBlueprint`/`UpdateAllSlotsVisual`/`CreateStorageSlots` e as variáveis antigas). O `OnDrop` do BP engolia os drops; esse era o bug de movimento.

| Bind | Tipo | Papel |
|------|------|-------|
| `Grid_StorageSlots` | `UniformGridPanel` | O C++ cria 100 `WBP_InventorySlot` (10 por linha, `StorageGridColumns`). Fallback pelo nome antigo `UniformGridPanel_Storage` |
| `BTN_Deposit_All_Items` | `Button` | Guardar tudo |
| `BTN_Withdraw_All_Items` | `Button` | Retirar tudo |
| `BTN_Deposit_Gold` / `BTN_Withdraw_Gold` | `Button` | Ouro (como antes) |
| `Text_ActionStatus` | `TextBlock` | Erros de mover/guardar ("Desequipe o item antes de guardar no armazém.") |
| `Text_Slot_Info`, `Text_Gold_Info` | `TextBlock` | Ocupação e ouro |

- **Arrastar:**
  - da bolsa para o armazém, guarda;
  - do armazém para a bolsa, retira;
  - dentro do armazém, move ou troca.
- **Clique direito** num item do armazém o retira para o primeiro slot livre da bolsa.
- `get_storage.php` agora devolve `refinement_level`, `refinement_bonus_stats`, `enchantments`, `is_locked`, `display_name` ("Nome +N"), etc. Os itens refinados mostram o **+N** no armazém, como na bolsa.

> Até você recompilar o C++, o WBP_Storage fica **sem lógica**, porque o BP foi removido e a grade nativa ainda não está no binário.

## 4.2) WBP_DeleteItem — exclusão em lote (até 10)

- **No inventário:** o botão `BTN_Delete_Item` virou a **lixeira** (`Image_TrashIcon`, textura `/Game/Widgets/UI/Inventory/Icons/Icon_Trash`, 18×18) e abre a janela.
- **Ícone:** é um glifo branco simples, gerado por script. Pode trocar a textura à vontade, mantendo o nome do `Image_TrashIcon`.
- **Uso:** arraste itens da bolsa até a janela. Clique num slot cheio para tirá-lo da lista. **Destruir (N)** apaga todos de uma vez.

| Bind | Tipo | Papel |
|------|------|-------|
| `Border_Window`, `Border_TitleBar`, `Text_WindowTitle`, `Btn_WindowClose` | — | Janela padrão (arrastável) |
| `Grid_DeleteSlots` | `UniformGridPanel` | O C++ monta os 10 slots (5 por linha, 52 px) |
| `Text_Item_Name` | `TextBlock` | Resumo ("3 itens selecionados") |
| `Text_Info` | `TextBlock` | Aviso e status |
| `BTN_Delete_Item` | `Button` | "Destruir (N)" (vermelho) |
| `BTN_Clear_Delete` | `Button` | Limpar a lista |
| `BTN_Cancel_Delete` | `Button` | Fechar |

- **Regras de recusa** (no cliente e no servidor):
  - item equipado;
  - item fora da bolsa (armazém, mercado);
  - item travado;
  - item repetido;
  - lista cheia.
- **Confirmação:** item **Raro ou acima**, ou **refinado (+N)**, pede uma confirmação vermelha que cita os nomes (`ConfirmFromRarity` em **Class Defaults**).
- **Protocolo HTTP** `POST /api/inventory/remove_items.php` (novo):
  - entrada `{"inventory_ids":[...]}`, com 1 a 10 ids;
  - é **tudo ou nada**, em transação com `FOR UPDATE`;
  - em caso de erro, devolve `failed_inventory_id`;
  - no sucesso, devolve `{success, message, removed[], removed_count}`;
  - no cliente: `UUmbraGameInstance::RemoveItems`, que dispara `OnItemsRemoved(RemovedCount, Message)` ou `OnItemRemoveFailed`.

## 4.3) Design system "Umbra" (usado por todas as janelas)

- **Opt-in:** o construtor da classe C++ liga `bApplyUmbraChrome = true`. A janela base (`UUmbraWindowWidget`) aplica:
  - moldura em `Border_Window`;
  - barra de título em `Border_TitleBar`;
  - botão fantasma no fechar;
  - papel Title em `Text_WindowTitle`.

  Cada janela estende com `ApplyUmbraChrome()`.
- **Já ligado em:** Inventário (e Armazém), DeleteItem, CharacterInfo e InspectPlayer.
- **Tokens** (`UI/Style/UmbraUIStyle.h`): `WindowBackground`, `WindowOutline`, `TitleBarBackground`, `SurfaceBackground`, `SurfaceOutline`, `InputBackground`, `Accent` (dourado), `Danger`, `CornerRadius` = 6.
- **Botões:** `EUmbraButtonKind` = `Primary`, `Secondary`, `Danger`, `Ghost`, `Tab`, `TabActive`.
- **Helpers** (`UmbraUI::`):
  - `ApplyWindowFrame`, `ApplyTitleBar`, `ApplySurface`;
  - `ApplyButtonStyle`, `ApplyInputStyle`, `ApplyComboStyle`, `ApplyProgressBarStyle`;
  - `ApplySectionTitle`, `MakeSectionTitle`.
- **No WBP:** não pinte cor ou brush à mão nos widgets que o C++ estiliza, porque o C++ sobrescreve no `NativeOnInitialized`. Para uma janela nova seguir o visual, basta:
  1. usar os nomes padrão (`Border_Window`, `Border_TitleBar`, `Text_WindowTitle`, `Btn_WindowClose`/`Btn_Close`, `Text_Section_*`, `Border_Section_*`);
  2. ligar o flag no construtor C++.

### Inventário (ajustes de layout feitos via MCP)

- **Janela:** `Border_Window` passou de 780×660 para **640×540** (ancorado à direita, `position` −24,0).
- **Busca e ordenação:** a linha de busca fica em `SizeBox_SearchRow` (altura 26), e o combo de ordenação ficou menor, em `SizeBox_SortMode` (largura 100).
- **Rodapé:** o ouro (`Text_Gold_Info`) foi para a mesma linha do contador de itens e da lixeira.
- **Fundo da grade:** `Border_GridBg` recebe a superfície.

## 4.4) Fórmula do Poder (gear score)

Código em `Systems/UmbraItemPowerLibrary.cpp`. O poder de **um item** é a soma de:

1. ataques e defesas: `AtqFís + AtqMág + DefFís + DefMág`;
2. atributos: `2 × (For + Des + Int + Vit + Sorte)`;
3. secundários: `Precisão + Esquiva + Crítico + ResCrítico + TaxaDuplo + ResDuplo`;
4. recursos: `(HP + MP) / 10`;
5. movimento: `2 × Movimento`;
6. refino: `5 × Refino`;
7. bônus de raridade (Incomum 5, Raro 12, Épico 25, Lendário 45);
8. a soma dos encantamentos positivos.

O resultado é arredondado e nunca fica abaixo de 0. O **Poder do personagem** (`Text_GearScore`) é a soma dos itens equipados, **sem a montaria**.

## 5) WBP_InspectPlayer (novo)

1. Criar em `/Game/Widgets/UI/CharacterInfo/` com parent **UmbraInspectPlayerWidget**.
2. Montar a janela padrão (`Border_Window`, `Border_TitleBar`, `Btn_WindowClose`). Dentro:
   - **EquipmentPanel** (`WBP_EquipmentPanel`);
   - em **Class Defaults** da instância, marcar **Read Only**. O C++ também força.
3. Textos (todos opcionais):
   - perfil: `Text_Name`, `Text_Level`, `Text_Class`, `Text_Guild`, `Text_Faction`, `Text_Title`, `Text_GearScore`;
   - atributos: `Text_Strength`, `Text_Dexterity`, `Text_Intelligence`, `Text_Vitality`, `Text_Luck`, `Text_Health`, `Text_Mana`, `Text_PhysAtk`, `Text_MagAtk`, `Text_PhysDef`, `Text_MagDef`, `Text_CritRate`, `Text_Accuracy`, `Text_Dodge`.
   - Cada um vai dentro de um `HorizontalBox`; o rótulo é criado em C++.
4. HUD: em **WBP_PlayerHud → Class Defaults → Inspect Widget Class**, escolher **WBP_InspectPlayer**, ou deixar vazio (o C++ procura esse path primeiro).

---

## 6) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Faixas de slot | `Source/UmbraEternumUE/Data/UmbraInventorySlots.h` | 0–99 bolsa (4×25), 1000–1099 armazém, conversões UI↔banco |
| Grade / abas / filtro / busca / organizar | `UI/UmbraInventoryWidget.cpp` | Cria 25 slots, troca de aba, bloqueia abas acima da capacidade, esmaece por filtro/busca, chama `SortInventory` |
| Slot (modo nativo) | `UI/UmbraInventorySlotWidget.cpp` | Arrastar/soltar (mover, trocar, juntar pilha), **clique direito** = usar/equipar, **Ctrl + clique direito** = travar, **duplo clique** = usar/equipar, raridade/cadeado/"Novo" |
| Slot de equipamento | `UI/Inventory/UmbraEquipmentSlotWidget.cpp` | Aceita só a peça certa (e a classe certa), equipa no drop; clique direito/duplo clique/arrastar para a bolsa = desequipa |
| Painel de equipamento | `UI/Inventory/UmbraEquipmentPanelWidget.cpp` | Lê `EquippedItems`, atualiza em `OnCharacterInfoLoaded`, destaca o slot compatível durante o arrasto, gear score |
| Poder / comparação | `Systems/UmbraItemPowerLibrary.cpp`, `UI/UmbraItemTooltipWidget.cpp` | Tooltip de item da bolsa mostra "Comparado a <equipado>", poder do item (±) e as diferenças de atributo |
| Estado no GI | `Core/UmbraGameInstance.cpp` | `InventoryCapacity`, `SetItemLocked`, `SortInventory`, `UnequipItemToSlot`, `IsItemNew`/`MarkItemSeen`, slot `belt` |
| Tela de personagem | `UI/Character/UmbraCharacterInfoWidget.cpp` | Sem equipamento; tooltips presas ao Border acima de cada `Text_*`; `Text_GearScore`; estilo das seções |
| Armazém | `UI/UmbraStorageWidget.cpp`, `UI/UmbraInventorySlotWidget.cpp` (`ConfigureAsStorageGridSlot`) | Grade de 100 slots nativos, guardar/retirar tudo, clique direito retira, status de erro |
| Exclusão em lote | `UI/UmbraDeleteItemWidget.cpp`, `Core/UmbraGameInstance.cpp` (`RemoveItems`) | 10 slots, regras de recusa, confirmação de raro/refinado |
| Design system | `UI/Style/UmbraUIStyle.cpp`, `UI/Window/UmbraWindowWidget.cpp` | Tokens, tipos de botão e `ApplyUmbraChrome()` |
| Inspeção | `UI/Character/UmbraInspectPlayerWidget.cpp`, `UI/UmbraPlayerHudWidget.cpp` | HUD abre `WBP_InspectPlayer` (fallback: `WBP_CharacterInfo1` antigo) |

> **Não** adicione lógica no Event Graph. Se algo parecer exigir nó, avise; o caminho é expor no C++.

## 7) PHP / servidor (referência)

| Endpoint | Mudança |
|----------|---------|
| `api/inventory/get_inventory.php` | Retorna `is_locked`, `inventory_capacity`, `inventory_tab_size`, `inventory_max_tabs`; bolsa = 0–99 |
| `api/inventory/sort_inventory.php` (novo) | `mode` = `type`/`rarity`/`value`/`level`/`name`. Junta pilhas e reordena as abas liberadas. Ficam parados os itens travados, os listados na loja aberta e os que estão numa troca ativa |
| `api/inventory/set_item_lock.php` (novo) | `{inventory_id, locked}` |
| `api/inventory/equip_item.php` | `target_slot_index` opcional ao desequipar; a peça trocada vai para o slot da nova |
| `api/admin/set_player_inventory_tabs.php` (novo) | Manager: `{player_id, inventory_extra_tabs}` |
| Armazém (`api/storage/*`) | Faixa 1000–1099; `get_storage.php` devolve refino, encantamentos, trava e `display_name` |
| `api/inventory/remove_items.php` (novo) | `{inventory_ids:[...]}` (1–10), tudo ou nada (§4.2) |
| Venda, troca, correio, leilão, loja, deletar | Recusam item travado ("Item travado. Destrave no inventário antes.") |
| Zone (`LootService`, `ConsumableService`, `QuestProgressService`) | Só a bolsa (0–99); loot respeita a capacidade |

## 8) Manager — passo a passo

1. **UmbraManager** → **Inspetor de jogador** → informar o Player ID → **Inspecionar**.
2. **Abas da bolsa** → digitar `0`, `1` ou `2` → OK.
3. No jogo, a mudança aparece na próxima carga do inventário (fechar e abrir o inventário já recarrega).
4. Cinto: **Itens** → editar o item → **Slot de equipamento** = **Cinto** → **Salvar**.

---

## 9) QA (PIE)

PIE com **Number of Players ≥ 2**.

| Cenário | Esperado |
|---------|----------|
| Abrir o inventário | Aba 1 ativa, 25 slots; abas 3–4 desabilitadas com cadeado; "Itens: N/50" |
| Manager → Abas da bolsa = 2 → reabrir o inventário | Abas 3 e 4 liberadas; "Itens: N/100" |
| Arrastar item e parar ~0,5 s sobre a aba 2, soltar num slot | A aba troca durante o arrasto; item move (ocupado = troca) |
| Arrastar pilha sobre pilha igual | Junta (stack_item) |
| Shift + arrastar pilha | Abre "Dividir pilha" |
| Arrastar arma para o painel | Slot da arma fica verde durante o arrasto; ao soltar, equipa |
| Soltar peça no slot errado | Não equipa ("Este item não vai em …") |
| Clique direito em equipamento / consumível | Equipa / usa |
| Arrastar do painel para um slot vazio da bolsa | Desequipa naquele slot |
| Ctrl + clique direito | Cadeado aparece; vender/deletar/trocar/correio recusam |
| Organizar (Raridade) | Lendários primeiro; travados não saem do lugar; pilhas juntam |
| Filtro "Consumível" / busca "poção" | O resto fica esmaecido |
| Pegar loot | Selo "Novo" no item; some ao passar o mouse |
| Hover em item da bolsa com peça equipada no mesmo slot | Tooltip mostra "Comparado a …" com ± em verde/vermelho |
| Player 2 inspeciona o player 1 | Abre WBP_InspectPlayer com o equipamento do 1 (somente leitura) e poder |
| Armazém: guardar/retirar | Funciona (banco 1000–1099); a bolsa não mostra itens do armazém |
| Tela de personagem | Janela compacta 440×640; "Poder N" no cabeçalho; +/− e Aplicar funcionam; tooltips dos atributos aparecem |
| Armazém: arrastar item refinado da bolsa | Vai para o armazém mostrando o **+N**; arrastar de volta retira |
| Armazém: clique direito num item | Retira para o primeiro slot livre da bolsa |
| Armazém: arrastar item equipado do painel | Recusa com "Desequipe o item antes de guardar no armazém." em `Text_ActionStatus` |
| Lixeira → arrastar 3 itens comuns → Destruir (3) | Os 3 somem da bolsa; "3 itens destruídos" |
| Lixeira com item Raro ou +N | Pede confirmação vermelha citando o nome |
| Lixeira: arrastar item travado/equipado/do armazém | Recusa com o motivo em `Text_Info` |
| Player 2 abre o próprio armazém | Vê o armazém da própria conta (compartilhado entre personagens da conta, não entre contas) |

Logs esperados:
- `"[UmbraGameInstance] Organizar inventário (mode=rarity)"`
- `"[UmbraGameInstance] Desequipar InvID=… -> slot …"`

## 10) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Grade vazia | `Grid_InventorySlots` com nome errado ou `WBP_InventorySlot` noutro path | Conferir o nome; preencher **Inventory Slot Class** |
| Slots duplicados / ação dupla | Graph antigo do WBP_Inventory ainda cria slots | Apagar CreateInventorySlots e os loops do Graph (§3.1) |
| WBP_EquipmentSlot não compila após o reparent | Variável BP `EquipmentSlot` ou nós antigos | Apagar a variável e os nós (§1) |
| WBP_CharacterInfo1 avisa "Refresh Equipment Slots obsoleto" | Evento antigo no Graph | Apagar o evento (§4) |
| Item do armazém aparece na bolsa | SQL de migração não rodou e há abas 3–4 liberadas | Rodar `add_storage_slot_range_1000.sql` |
| "Trava de item indisponível" | Coluna `is_locked` ausente | Rodar `add_inventory_tabs_and_lock.sql` |
| Cinto não equipa | ENUM sem `belt` ou item sem slot | Rodar `add_equipment_slot_belt.sql`; Manager → Slot = Cinto |
| Abas 3–4 não liberam | Inventário não recarregou | Fechar e abrir o inventário (recarrega do servidor) |
| Itens somem ao reduzir abas no Manager | Ficaram nas abas bloqueadas (não são apagados) | Liberar a aba de novo e retirar |
| Armazém sem slots / não move | C++ ainda não recompilado (o BP foi limpo) | Recompilar o editor; conferir `Grid_StorageSlots` |
| Armazém não mostra +N | `get_storage.php` antigo no WAMP | Sincronizar (`scripts_main/sync_umbra_api_to_wamp.bat`) |
| "Destruir" retorna 404 | `remove_items.php` não está no WAMP | Sincronizar o PHP |
| Janela sem o visual novo | Classe sem `bApplyUmbraChrome` ou nomes fora do padrão | Conferir os nomes de §4.3 |
| Character Info corta valores | Valores longos ("2.000 (12,3%)") | Aumentar `Border_Window` **Size X/Y** |

## 11) Referência de código

- **Servidor:**
  - `src/zone/LootService.{hpp,cpp}` (`inventoryCapacity`, `findFreeInventorySlot`);
  - `src/zone/ConsumableService.cpp`;
  - `src/zone/QuestProgressService.cpp`.
- **Cliente** (`UmbraEternumUE/Source/UmbraEternumUE/`):
  - `Data/UmbraInventorySlots.h`;
  - `Core/UmbraGameInstance.cpp` (`SortInventory`, `SetItemLocked`, `UnequipItemToSlot`, `UpdateNewItemMarkers`);
  - `UI/UmbraInventoryWidget.cpp`, `UI/UmbraInventorySlotWidget.cpp`;
  - `UI/Inventory/UmbraEquipment*Widget.cpp`;
  - `UI/Character/UmbraInspectPlayerWidget.cpp`;
  - `Systems/UmbraItemPowerLibrary.cpp`.
- **PHP/SQL:**
  - `www/umbra_api/helpers/inventory_slots_helper.php`;
  - `www/umbra_api/api/inventory/{sort_inventory,set_item_lock}.php`;
  - `www/umbra_api/scripts/add_storage_slot_range_1000.sql`, `add_inventory_tabs_and_lock.sql`, `add_equipment_slot_belt.sql`.
- **Manager:**
  - `ViewModels/MainViewModel.AdminHub.cs` (`SetInspectedPlayerInventoryTabsAsync`);
  - `Views/PlayerInspectorView.xaml`.

**Fim do guia.**
