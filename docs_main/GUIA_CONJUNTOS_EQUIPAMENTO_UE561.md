# GUIA — Conjuntos de equipamento e armas nível 50 (UE 5.6.1)

Conjuntos dão bônus por quantidade de peças equipadas e podem ativar um efeito (dano em área, atordoar, escudo...) com visual próprio. Tudo é C++, PHP e Manager: **não há nada para montar em WBP ou BP**.

## Objetivo

- **Armadura:** 5 peças + a arma do mesmo tema = **6 peças**, com bônus em **2, 4 e 6**.
- **Acessórios:** 5 peças, com bônus em **2, 4 e 5**.
- **Arma:** além de contar no conjunto, cada arma tem um efeito próprio ao acertar.
- Temas: **Fúria** (dano), **Bastião** (defesa), **Gladiador** (PvP) e **Caçador** (PvE), para as 6 classes.
- Os itens nível 50 voltaram a mostrar **ataque físico** e **defesa física** (estavam gravados com o nome `physical_*`, que o cliente não lia).
- Opcode novo **161**, da zone para o cliente. Dano, cura, controle e buff dos efeitos seguem pelos opcodes de sempre.
- **Refino alto aumenta HP e MP:** cada item equipado soma uma porcentagem do HP e do MP máximos, conforme o nível dele.

## Regras do efeito

- Um efeito de conjunto **nunca ativa outro**.
- Controle (atordoar, silenciar, enraizar, lentidão) respeita a resistência do alvo, a imunidade de chefe e a redução por repetição.
- A recarga é por jogador e por bônus. Na arena, zera entre as rodadas.
- Peças iguais contam uma vez só.

## Dados / Manager

| Tabela | Conteúdo |
|--------|----------|
| `item_sets` | Nome, classe e tipo do conjunto |
| `item_set_items` | Peças. Um item pode estar em mais de um conjunto |
| `item_set_bonuses` | Um bônus por linha: peças, atributos, gatilho, efeito e visual |
| `refinement_config` | Colunas novas `hp_bonus_pct` e `mp_bonus_pct`: % de HP/MP por item, em cada nível de refino |

SQL, **nesta ordem** (faça um backup antes; todos podem ser repetidos):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_item_sets.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\seed_level50_class_sets.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\seed_level50_class_weapons.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\seed_item_sets_level50.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\fix_item_stat_keys.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_refinement_config_hp_mp.sql
```

Rodar o seed de conjuntos de novo **não apaga** o que você ajustou no Manager: os bônus só são criados quando o conjunto ainda não existe.

### HP e MP pelo refino

Cada item equipado soma a porcentagem do **próprio nível**: o item +9 usa a linha 9. O total incide no HP e no MP máximos do personagem, já com atributos, itens e bônus fixos de conjunto. Depois entra o % de conjunto.

| Refino do item | HP e MP por item | Com os 11 itens |
|----------------|------------------|-----------------|
| até +6 | 0% | 0% |
| +7 | 0,5% | 5,5% |
| +8 | 0,75% | 8,25% |
| +9 | 1% | 11% |
| +10 | 1,25% | 13,75% |
| +11 | 1,75% | 19,25% |
| +12 | 2,5% | 27,5% |

Vale para **qualquer** item equipado, não só os de conjunto. Rodar o SQL de novo não desfaz o que você mudou no Manager.

> O bônus de **atributos** do refino não mudou: o item +N usa o **Bônus %** da linha anterior (N−1), por isso o +1 não aumenta nada.

### Atributos novos nos itens

| Chave | Efeito |
|-------|--------|
| `damage_reduction_percent` | % a menos de dano recebido |
| `pvp_damage` / `pvp_defense` | % de dano causado em jogadores / % a menos de dano recebido de jogadores |
| `pve_damage` | % de dano em monstros |
| `healing_bonus`, `all_resistance` | Já existiam, mas a zone não aplicava quando vinham de item |

---

## 0) Pré-requisitos

1. SQL acima aplicado.
2. PHP no WAMP: `scripts_main\sync_umbra_api_to_wamp.bat`.
3. `zone_server.exe` novo e as zones reiniciadas.
4. **Fechar o editor** e compilar o projeto UE (há campo novo em struct; o Live Coding não basta).
5. Manager reempacotado: `scripts\package_umbra_manager.bat`.

---

## 1) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Tooltip | `UI/UmbraItemTooltipWidget.cpp` | Mostra os atributos novos e a seção **Conjunto ... (3/6)**; bônus ativo em verde, inativo em cinza |
| HP/MP do refino | `UI/UmbraItemTooltipWidget.cpp` | Linhas **HP máximo (refino)** e **MP máximo (refino)** no tooltip do item +7 ou maior |
| Dados do conjunto | `Core/UmbraGameInstance.cpp` (`LoadItemSets`) | Busca `get_item_sets.php` uma vez por login |
| Visual do efeito | `Core/UmbraGameInstance.cpp` (`HandleSetEffectTriggeredMessage`) | Toca o Niagara no dono, no alvo ou no chão e encerra sistemas em loop |
| Aviso ao dono | idem | Mostra **"<conjunto> ativou!"** no aviso de combate |
| Poder do item | `Systems/UmbraItemPowerLibrary.cpp` | Os atributos novos entram no poder e na comparação |

A contagem de peças no tooltip usa sempre o **seu** equipamento, inclusive ao olhar um item de outro jogador.

> **Não** adicione lógica no Event Graph.

### Visual do efeito

- O visual aceita qualquer **Niagara System** do projeto, com o caminho completo: `/Game/Pasta/NS_Nome.NS_Nome`.
- Nome terminado em `_Ground`, ou com `Aura` ou `_Buff_`, nasce **nos pés**. Os demais nascem na altura do corpo.
- Efeito em área nasce no chão. Se o sistema tiver o parâmetro **User.Radius**, ele recebe o raio da área.
- A duração do visual é a do efeito (entre 0,5 e 15 s). Efeito instantâneo usa 2,5 s.

---

## 2) Protocolo

### Opcode 161 (`SetEffectTriggered`, zone → clientes próximos)

| Campo | Tipo | Observação |
|-------|------|------------|
| `ownerId` | `u32` | Jogador dono do efeito |
| `placement` | `u8` | 0 = no dono, 1 = no alvo, 2 = no chão |
| `targetType` / `targetId` | `u8` / `u32` | 1 = jogador, 2 = NPC |
| `x`, `y`, `z` | `f32` × 3 | Centro da área |
| `radius` | `u16` | uu; 0 = sem área |
| `durationMs` | `u16` | 0 = duração padrão do cliente |
| `scalePercent` | `u16` | 100 = tamanho original |
| `bonusId` | `u32` | `item_set_bonuses.bonus_id` |
| `setName` | `u16` + UTF-8 | Até 64 bytes |
| `vfxPath` | `u16` + UTF-8 | Até 255 bytes; vazio = sem visual |

Cliente antigo ignora o opcode.

---

## 3) Manager — passo a passo

1. Abra o **UmbraManager** e, no menu **Conteúdo**, clique em **Conjuntos**.
2. No campo **Filtrar**, digite por exemplo `fúria bárbaro`. Clique no conjunto na lista.
3. À direita, na tabela **Bônus**, clique na linha que quer mudar.
4. Ajuste os campos. Os mais usados:

| Campo | O que faz |
|-------|-----------|
| **Peças equipadas para ativar** | Quantidade de peças |
| **Soma fixa** / **% no valor final** | Atributos permanentes, ex.: `{"critical": 60}` e `{"attack": 6}` |
| **Quando ativa** | Gatilho: ao acertar, ao causar crítico, ao ser atingido, vida baixa ou ao sofrer controle |
| **Chance (%)** e **Recarga (ms)** | Frequência do efeito. 1000 ms = 1 s |
| **Valor (%)** | Dano: % do ataque. Cura e escudo: % da vida máxima |
| **Contra** | Só jogadores, só monstros ou ambos |
| **Niagara** e **Escala do visual (%)** | Visual ao ativar |

5. Atualize o **Texto do tooltip**: ele é livre e não muda sozinho quando você troca os números.
6. Clique em **Salvar bônus**. As zones recarregam e recalculam quem está online. O texto do tooltip atualiza no próximo login do jogador.

### Mudar o HP % e o MP % do refino

1. Abra a tela de **refino** do Manager (tabela com os níveis 0 a 12) e clique em **Atualizar configuração**.
2. Na linha do nível, clique em **Editar**.
3. À direita, mude **HP % por item equipado** e **MP % por item equipado**. O valor é **por item**: 1 com 11 itens dá 11%.
4. Clique em **Salvar**. As zones recalculam na hora quem está online.

### Caminho de um Niagara

Para pegar o caminho de um Niagara: no Content Browser, clique com o **botão direito** no asset → **Copy Reference** e cole só o trecho entre aspas.

---

## 3.1) Ícones das joias e das armas (nível 50)

As joias (anel, colar, brinco, bracelete e cinto) não têm malha: o ícone é modelado por código no Blender. São 20 ícones (5 peças x 4 cores), compartilhados pelas 6 classes. As cores são as mesmas das armas lendárias (`COLOR` do `tools/ue/import_weapons.py`).

```bash
# 1) render 256 px -> D:/UmbraArt/accessories/icons/ICO_Acc_<Peça>_<Cor>.png
"C:/Program Files/Blender Foundation/Blender 5.2/blender.exe" -b --factory-startup --python tools/blender/umbra_accessory_icons.py -- [Peça ...]
# 2) no editor, com o PIE FECHADO (execute_python): tools/ue/import_accessory_icons.py -> /Game/Models/Accessories/Icons/
# 3) banco
mysql -u root -p umbra_eternum < www/umbra_api/scripts/set_level50_accessory_icons.sql
```

| Conjunto | Cor | Exemplo |
|---|---|---|
| Fúria | `Black` | `/Game/Models/Accessories/Icons/ICO_Acc_Ring_Black` |
| Bastião | `Blue` | `ICO_Acc_Necklace_Blue` |
| Gladiador | `Purple` | `ICO_Acc_Earring_Purple` |
| Caçador | `Green` | `ICO_Acc_Belt_Green` |

As armas seguem o mesmo fluxo (`umbra_weapon_icons.py` → `import_weapon_icons.py` → `set_level50_weapon_icons.sql`); ver `GUIA_ARMAS_E_ANIMACOES_UE561.md` §6.1.

| Sintoma | Causa | Ação |
|---|---|---|
| Import diz `salvar ICO_...` | PIE aberto durante o import | Fechar o PIE e rodar o import de novo |
| Item mostra outro ícone | Linha `Item_<id>` no `DT_ItemIcons` vence o `icon_path` | Apagar a linha do DataTable |

## 4) QA (PIE)

PIE com **Number of Players = 2**, perto um do outro.

| Cenário | Esperado |
|---------|----------|
| Passar o mouse em um item nível 50 | Aparecem **Defesa física** e **Ataque físico** e a seção do conjunto |
| Equipar 2 peças do mesmo conjunto | Tooltip **(2/6)**, bônus de 2 peças em verde, atributo sobe na ficha |
| Equipar as 5 peças + a arma do tema | **(6/6)** e o efeito passa a ativar |
| Bater com Fúria completo | De vez em quando, explosão em área, visto **nos dois clientes** |
| Apanhar com Bastião completo | De vez em quando, o atacante fica atordoado |
| Caçador contra jogador | O veneno em área não afeta jogadores |
| Tirar uma peça | O bônus some do tooltip e da ficha |
| Equipar um item +7 ou maior | HP e MP máximos sobem; o tooltip mostra **HP máximo (refino) +0,5%** |
| Mudar o HP % do nível no Manager e salvar | O HP máximo muda sem reiniciar a zone; o tooltip, no próximo login |
| Mudar a chance no Manager e salvar | Vale na hora, sem reiniciar a zone |

Confira também o tamanho e a altura de cada visual. Se ficar grande, pequeno ou fora do lugar, ajuste **Escala do visual** ou troque o Niagara no Manager.

Logs esperados no cliente: `Conjuntos de equipamento carregados: 72`.

## 5) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Tooltip sem a seção do conjunto | `get_item_sets.php` não está no WAMP ou o SQL não rodou | Sincronizar o WAMP, rodar o SQL e entrar de novo |
| Bônus aparece, mas o efeito nunca ativa | Zone antiga ou chance/recarga muito baixas | Reiniciar a zone com o executável novo; conferir o bônus no Manager |
| `SetEffect (161): Niagara não carregou` | Caminho do visual errado | Corrigir no Manager: `/Game/...Asset.Asset` |
| Item nível 50 ainda sem defesa física | Faltou `seed_level50_class_sets.sql` ou `fix_item_stat_keys.sql` | Rodar na ordem acima |
| Manager: "Faltam as tabelas de conjuntos" | `add_item_sets.sql` não rodou | Rodar o SQL |
| Ficha e dano diferentes | PHP do WAMP desatualizado | Sincronizar o WAMP |
| Manager: "HP % e MP % do refino: rode ..." | `add_refinement_config_hp_mp.sql` não rodou | Rodar o SQL e reiniciar as zones |
| HP não muda com item +7 | Zone antiga, ou ligada antes do SQL | Reiniciar a zone com o executável novo |

## 6) Referência de código

- Servidor: `src/zone/ItemSetRules.hpp` (regras), `src/zone/ItemSetService.cpp` (carga e recarga), `src/zone/CombatCoreEngine.cpp` (`fireSetProcs`, `executeSetProc`), `src/zone/CharacterStateLoader.cpp` (atributos).
- PHP: `helpers/character_info_helper.php` (`load_active_item_set_bonuses`, `load_refinement_vital_bonus`), `api/inventory/get_item_sets.php`, `api/admin/list_item_sets.php`, `api/admin/update_item_set_bonus.php`.
- Manager: `ViewModels/MainViewModel.ItemSets.cs`, `Views/ItemSetsEditorView.xaml`, `ViewModels/MainViewModel.Refinement.cs`.
- Bots com os conjuntos: `docs_main/GUIA_ARENA_BOTS_UE561.md` §3.4.
- Geradores: `scripts_main/gen_seed_level50_sets.py`, `gen_seed_level50_weapons.py`, `sim_balance_level50.py` (balanceamento).
- Testes: `tests/test_item_sets.cpp`.

**Fim do guia.**
