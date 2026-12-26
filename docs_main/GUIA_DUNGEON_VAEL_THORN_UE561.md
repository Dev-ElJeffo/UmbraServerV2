# GUIA — Ossuário de Vael Thorn: level, blocagem, spawns e navmesh (UE 5.6.1)

O Ossuário de Vael Thorn é a dungeon nível 50 que serve de molde para as próximas. A planta fica num JSON só. Dela saem o level de blocagem (por script, dentro do editor) e o SQL dos spawns. O servidor e o cliente **já tratam** a instância (carga do level, cópia, NPCs do molde, chefes com fase, recompensa), então **não há Graph** e nenhum código novo no UE.

## Objetivo

- Instância nova `VAEL_THORN` com o level `/Game/Maps/Instances/Lvl_Dng_VaelThorn`.
- 30 NPCs no molde: 27 trash e elites, 2 chefes (Grimfang e Mordrek) e o chefe final (Vael Thorn).
- Navmesh exportada para a zone (`data/navmesh/Lvl_Dng_VaelThorn.navgeo`).
- Sem opcode novo. Usa os opcodes de instância já existentes (**134–137**, ver `GUIA_INSTANCIAS_UE561.md`).

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `npc_templates` 501–511, `npc_skills` 501+ | Manager → **NPCs e mundo** → Templates | Bestiário (gerado pelo `vael_thorn_roster.py`) |
| `instance_templates` `code = VAEL_THORN` | Manager → **NPCs e mundo** → **Instâncias** | Level, entrada (0, 0, 150, yaw 0), dificuldades e recompensas |
| `npc_instances.instance_template_id` + `dungeon_role` | Manager → **Instâncias no mundo** → "Pertence à instância" | Spawns do molde, em coordenadas **locais** do level |
| `npc_instances.portal_instance_template_id` | idem → "Portal para" | O NPC portal no mundo aberto que abre a sala da dungeon |

SQL (rodar na ordem; os dois são idempotentes):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\seed_dungeon_vael_thorn.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\seed_dungeon_vael_thorn_spawns.sql
```

> O 1º cria e atualiza templates, skills, fases, loot e o molde, **sem** mexer na entrada nem nos spawns. O 2º grava a entrada e recria os 30 spawns a partir da planta. No banco de dev, os dois já foram aplicados.

---

## 0) Pré-requisitos

1. Os dois SQL acima aplicados.
2. `zone_server` **reiniciado**: templates e skills novos só entram na subida. Depois disso, as mudanças de spawn e de molde entram com **Recarregar no Zone** (`reload_instances` / `reload_npc_instances`), e as da navmesh com **Recarregar navmesh**.
3. O arquivo `data/navmesh/Lvl_Dng_VaelThorn.navgeo` presente (já exportado).

**Assets:**

| Asset | Path | Observação |
|-------|------|------------|
| Level da dungeon | `/Game/Maps/Instances/Lvl_Dng_VaelThorn` | Criado pelo script; 108 peças de blocagem, 11 luzes, 31 marcadores, 1 NavMeshBoundsVolume |
| Materiais da blocagem | `/Game/Dungeons/VaelThorn/Blockout/MI_VT_Block_*` | Instâncias do `BasicShapeMaterial` (só cor) |

---

## 1) A planta (`tools/dungeon/vael_thorn_layout.json`)

Cada caractere da `grid` é uma célula de **4 m**. A linha 0 é o **norte** (+X no UE) e as colunas crescem para o **leste** (+Y). A célula `origin_cell` (15, 29) é o (0, 0) local: o centro do patamar de entrada.

| Caractere | Significado | Altura do piso |
|-----------|-------------|----------------|
| `#` | sólido (fora da dungeon) | — |
| `.` | piso | −300 |
| `=` | dais do altar | −150 |
| `e` | patamar de entrada | 0 |
| `/` | escada: degraus automáticos de ≤ 37,5 cm entre o piso ao norte e o ao sul | — |
| `P` | coluna (até o topo da parede) | −300 |
| `T` | sarcófago | −300 |
| `C` | jaula | −300 |
| `A` | altar | −150 |
| `R` | círculo ritual (sem colisão) | −300 |

As paredes (6 m acima do patamar) saem sozinhas em toda borda entre piso e `#`. Os `spawns` usam `cell: [coluna, linha]`, `yaw` (0 = norte, 90 = leste, 180 = sul) e `role` (`trash` é o padrão, `boss` ou `final_boss`).

Para conferir a planta sem abrir o editor:

```bat
python tools\dungeon\dungeon_layout.py tools\dungeon\vael_thorn_layout.json --check
```

---

## 2) Montar ou atualizar o level no editor

O script apaga e recria **só** os atores com a tag `umbra_blockout`. O que você colocar à mão no level (arte, decoração, luzes extras) **fica**.

1. Salve o level aberto (o script se recusa a trocar de level com alteração pendente).
2. **Window → Output Log** → no campo de comando, troque **Cmd** para **Python** e cole:

```python
UMBRA_DUNGEON_ARGS = {'layout': 'D:/UmbraServerV2/tools/dungeon/vael_thorn_layout.json', 'phase': 'all'}
exec(open('D:/UmbraServerV2/tools/ue/build_dungeon_blockout.py', encoding='utf-8').read())
```

3. O level abre (ou é criado), monta as fases e **salva**.

| `phase` | Refaz |
|---------|-------|
| `all` | tudo abaixo |
| `geometry` | piso, escadas, paredes, colunas, sarcófagos, jaulas, altar, círculo (pasta `VaelThorn/Blockout/*`) |
| `lights` | Point Lights (pasta `VaelThorn/Luzes`) |
| `markers` | Target Points `VT_Entrada` e `VT_Spawn_NN_<papel>_<chave>` (pasta `VaelThorn/Marcadores/<grupo>`) |
| `nav` | `VT_NavMeshBounds` + `RebuildNavigation` |
| `art` | arte por cima da blocagem: paredes, piso, teto, escadas, props, tochas, braseiros, névoa e pós-processamento (pasta `VaelThorn/Arte/*`, tag `umbra_art`). **Não** entra no `all`: rode depois de `geometry` (ver §2.1) |
| `clear_art` | remove só a arte e mostra de novo os blocos escondidos |
| `clear` | remove a blocagem (a arte fica; use `clear_art` para ela) |

> Os marcadores são **só referência visual**. Quem decide onde o NPC nasce é o SQL gerado da planta. Para mover um mob, mude a `cell` no JSON, gere o SQL (seção 4) e rode `phase: markers`.

> **Luz:** o level **não** tem Directional Light nem Sky, de propósito: no jogo, ele entra junto com o mundo aberto (ver `GUIA_INSTANCIAS_UE561.md` §2). Com a fase `art`, a dungeon é fechada (teto sólido) e a luz vem só das tochas, braseiros e do lustre, então o editor mostra quase o mesmo que o jogo no modo **Iluminado**. As intensidades estão em **candelas** (`light_units` da planta).

### 2.1) Arte e luz (fase `art`)

A arte é montada **por cima** da blocagem. A jogabilidade não muda:
- nada da arte tem colisão nem afeta a navegação, então o `.navgeo` e os spawns continuam iguais (conferido byte a byte na primeira montagem);
- a única exceção é o **teto sólido** (`VT_Art_Teto_Solido`), que tem colisão para a câmera não sair da sala e fecha a caixa para o Lumen e as sombras;
- os blocos de escada, colunas, sarcófagos, jaulas, altar e círculo (`hide_blockout_kinds`) ficam **invisíveis com a colisão intacta**: o jogador continua batendo neles.

Rodar:

```python
UMBRA_DUNGEON_ARGS = {'layout': 'D:/UmbraServerV2/tools/dungeon/vael_thorn_layout.json', 'phase': 'art'}
exec(open('D:/UmbraServerV2/tools/ue/build_dungeon_blockout.py', encoding='utf-8').read())
```

Leva cerca de 20 s para montar (o `clear_art` de uma montagem anterior leva mais, cerca de 1 min) e cria uns 1 780 atores. Ele salva o level no fim.

| Peça | Pacote / asset | Onde |
|------|----------------|------|
| Paredes | FDP `MOD_Wall_01_O_straight_large` (empilhada de 600 em 600 até o teto) + rodapé `MOD_WallTrim_01_O_straight` | Toda borda piso/rocha, 1,5 cm à frente do bloco |
| Piso / teto | FDP `MOD_Floor_01_O_straight_med` (teto = a mesma peça virada) | Toda célula livre; teto na altura `ceiling_z` (600) |
| Escadas | FDP `MOD_Stairs_01_E_straight_4`, uma por linha da corrida | As duas escadarias |
| Colunas `P` | FDP `MOD_Column_01_large` | Do piso ao teto |
| Sarcófagos `T` | Necropolis `SM_sarcophagus_base` + `SM_sarcophagus_lid_01` | Catacumbas |
| Jaulas `C` | FDP `SM_PROP_cage_dungeon_01` + pilha de ossos | Jaulas |
| Altar `A` | FDP `SM_PROP_altar_dungeon_01` | Dais do Vael Thorn |
| Tochas | Medieval Sewer `SM_Torch_1` + `NS_Flame` + Point Light | A cada `torch.every` (4) bordas de parede |
| Braseiros | FDP `SM_PROP_brazier_dungeon_02` + `PS_FX_fire_dungeon_01_Niagara` | Cantos do Salão do Círculo, altar, Catacumbas e Jaulas |
| Lustre | FDP `SM_PROP_chandelier_dungeon_01` | Sobre o círculo ritual |
| Círculo ritual | Velas FDP `SM_PROP_candle_dungeon_05` + `NS_candle_flame`, anel de `SM_Bones_Skulls_Pile` (Valley_Gul), brilho vermelho | Salão do Círculo |
| Detalhes | Pilhas de ossos, entulho, lápides, velas (FDP e Valley_Gul), teias nos cantos | Sorteio fixo por célula (`decor_chance`) |
| Névoa baixa | FDP `PS_FX_fog_dungeon_02_big_01_Niagara` | Catacumbas, Jaulas e Nave |
| Pós-processamento | `VT_Art_PostProcess`, **limitado à dungeon** (exposição +2,5, vinheta, bloom, saturação 0,9) | O level entra dentro do mundo do hub, então nada aqui é global |

**Ajustar à mão:**
- **Trocar uma peça:** selecione o ator em `VaelThorn/Arte/<tipo>` → **Details → Static Mesh**. Para mudar todas de uma vez, troque o caminho na seção `art` do JSON e rode `art` de novo.
- **Luz:** mude `intensity`/`radius` de `art.torch.light` ou da fixture no JSON e rode `art` de novo; para um teste rápido, edite a Point Light direto (pasta `VaelThorn/Arte/Luzes`).
- **Exposição:** `art.post.exposure_bias`. Para testar sem rodar o script, selecione `VT_Art_PostProcess` → **Details → Exposure → Exposure Compensation**.

> Rodar `art` de novo **apaga e recria** tudo da pasta `Arte`. O que você quiser manter feito à mão, ponha fora dessa pasta e **sem** a tag `umbra_art`.

**Sem céu dentro da dungeon:** a instância usa `sky_mesh_path = 'none'`. O cliente esconde o céu do mundo (atores com a tag `UmbraSky`) enquanto você está na cópia e não cria esfera. Para aplicar, use um dos dois caminhos:
- o SQL:
  ```bat
  mysql -u root -p umbra_eternum < www\umbra_api\scripts\fix_vael_thorn_sky_none.sql
  ```
- ou o Manager: **Instâncias** → `VAEL_THORN` → **Céu da instância** → malha `none` → **Salvar**.

Depois, **Recarregar no Zone**.

---

## 3) Navmesh

1. Com o level aberto, confira a malha: aperte **P** no viewport. Toda a área de piso, as escadas e o dais ficam verdes. As colunas, os sarcófagos, as jaulas e o altar abrem buracos.
2. No **Output Log** (modo **Cmd**): **`Umbra.Nav.Export`** + **Enter**.
3. O log mostra `[UmbraNavExport] Lvl_Dng_VaelThorn exportado: 933 vértices, 646 triângulos ...`.
4. Manager → **NPC e mundo** → **Instâncias** → **Recarregar navmesh**.

Exporte de novo sempre que mudar piso, paredes ou obstáculos (ver `GUIA_NAVMESH_UE561.md` §2.2).

---

## 4) Spawns e entrada (SQL gerado)

Depois de mudar a planta:

```bat
python tools\dungeon\dungeon_layout.py tools\dungeon\vael_thorn_layout.json --sql www\umbra_api\scripts\seed_dungeon_vael_thorn_spawns.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\seed_dungeon_vael_thorn_spawns.sql
```

Depois, Manager → **Instâncias** → **Recarregar no Zone**.

> Não edite os spawns do molde pelo Manager e depois rode o SQL: ele **apaga e recria** todos os NPCs com `instance_template_id` = VAEL_THORN. A planta é a fonte.

| Grupo | Onde | NPCs |
|-------|------|------|
| `nave_sul` | Nave, perto da escada | Sentinela, 2 Arqueiros |
| `nave_norte` | Nave, perto do cruzamento | Sentinela, Acólito, Carniçal |
| `circulo` | Salão do Círculo | Carcaça (no círculo), Cavaleiro, Tecelã, 2 Cães |
| `catacumbas_norte` / `_sul` | Ala oeste | 2 Cães + Carniçal (cada) |
| `grimfang` | Centro das catacumbas | **Grimfang** (boss) |
| `jaulas_norte` / `_sul` | Ala leste | Sentinela, Arqueiro, Acólito (cada) |
| `mordrek` | Centro das jaulas | **Mordrek** (boss) |
| `corredor_altar` / `altar` | Corredor e salão norte | 2 Sentinelas, 2 Acólitos |
| `vael_thorn` | Dais do altar | **Vael Thorn** (final_boss) |

---

## 5) Portal no mundo aberto

1. Manager → **NPCs e mundo** → **Instâncias no mundo** → **Criar instância**: um template de portal (NPC não atacável), na posição do mundo aberto onde fica a entrada da cripta.
2. **"Portal para"** = `VAEL_THORN`.
3. **Salvar** → **Recarregar no Zone**.

O fluxo de sala, Pronto, carga do level e saída é o mesmo de `GUIA_INSTANCIAS_UE561.md` §5.

---

## 6) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Instâncias | `src/zone/InstanceManager.cpp` | Lê o molde `VAEL_THORN` e cria a cópia na origem + slot; põe os 30 NPCs do molde com a origem somada; fecha ao matar o `final_boss` e entrega a recompensa por dificuldade |
| Navmesh | `src/zone/nav/NavMeshService.cpp` | Carrega o `.navgeo` do level e cria uma cópia por instância (offset); chase, leash e deslocamentos de mob respeitam as paredes |
| Chefes | `src/zone/NpcAiSystem.cpp` + `boss_configs` | Fases por % de vida, adds, skills de fase, barra de chefe, reset ao sair do leash |
| Cliente | `UmbraEternumUE/Source/UmbraEternumUE/Core/UmbraGameInstanceInstances.cpp` | Carrega `Lvl_Dng_VaelThorn` como level instance na origem da cópia, trava o pawn até o chão aparecer, HUD da instância |
| Geometria | `tools/dungeon/dungeon_layout.py` | Planta → caixas (piso por retângulos, escadas em degraus, paredes emendadas sem z-fighting, adereços), entrada, spawns, luzes e SQL |
| Editor | `tools/ue/build_dungeon_blockout.py` | Cria/abre o level, materiais, atores com tag/pasta, NavMeshBoundsVolume, salva; fase `art` monta a arte a partir da seção `art` da planta (sem colisão nem navegação, teto sólido, PostProcess limitado) |
| Céu | `Core/UmbraGameInstanceInstances.cpp` (`ApplyInstanceSky`) | `sky_mesh_path = 'none'` esconde o céu do mundo dentro da cópia |

> **Não** adicione lógica no Event Graph do level. Arte e decoração podem ser colocadas à mão por cima da blocagem.

---

## 7) QA (PIE)

PIE com **Number of Players = 2**, os dois no mesmo grupo e nível ≥ 45.

| Cenário | Esperado |
|---------|----------|
| Interagir com o portal → **Pronto** (os dois) | Os dois carregam o Ossuário e aparecem no patamar de entrada, olhando para o norte |
| Descer a escada | Os degraus sobem e descem sem travar; o pawn não fica preso na borda |
| Puxar o pack `nave_sul` | Os 3 vêm juntos; os arqueiros mantêm distância; nenhum atravessa as colunas |
| Knockback num mob contra a parede | Ele para na parede (`clampDisplacementToNav`) |
| Salão do Círculo | As elites são difíceis solo, mas dão para matar; os cães entram junto |
| Grimfang / Mordrek | Barra de chefe; troca de fase por % de vida; reset ao fugir para fora do leash (35 m) |
| Vael Thorn | 3 fases; ao morrer, a instância conclui e a recompensa aparece para os dois |
| Player 2 observando o player 1 | Mesma posição dos mobs e mesmas animações nos dois clientes |
| Modo **Iluminado**, andar pelas 6 salas | Ambiente fechado, sem céu nem sol; sem parede estourada de branco; tochas e braseiros acesos (com fogo) |
| Câmera encostada no teto / parede | A câmera não atravessa o teto nem mostra o lado de fora |
| Andar encostado em sarcófago, jaula, coluna | O pawn bate como antes (a colisão do bloco continua); nenhuma peça de arte segura o pawn |

Logs esperados na zone:
- na subida: `[InstanceManager] N molde(s) de instância, N NPC(s) de molde` e `[NavMesh] Lvl_Dng_VaelThorn: ... polígonos`;
- ao entrar: `[InstanceManager] player N entrou na instância N`;
- ao matar o Vael Thorn: `[InstanceManager] dungeon N concluída na instância N`.

## 8) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Script: "Há level com alteração não salva" | O level aberto tem mudança pendente | **File → Save All** ou descartar, e rodar de novo |
| Pawn cai no vazio ao entrar | Entrada fora do patamar, ou level não salvo | Conferir `entry` no JSON (0, 0, 150) e se o level foi salvo pelo script |
| Mobs andam através das paredes | Zone sem o `.navgeo`, ou malha antiga | Seção 3: exportar e **Recarregar navmesh** |
| Mob nasce dentro de coluna ou jaula | `cell` do spawn numa célula com adereço | Mudar a `cell` no JSON (o `--check` recusa só células sólidas `#`) |
| Pack puxa a sala vizinha junto | Aggro de 13–20 m sem teste de linha de visão | Normal até a E5; afastar os grupos na planta, se incomodar |
| Mob humanoide em T-pose, quadrúpede parado | Malha provisória ou JSON de animação sem o caminho | Conferir `anim_states_json` no Manager (`GUIA_RIG_INIMIGOS_UE561.md` §3) |
| Level muito escuro no PIE | Point Lights fracas, ou a exposição do mundo aberto | Subir `art.post.exposure_bias` ou a `intensity` das tochas no JSON e rodar `phase: art` |
| Paredes brancas estouradas, céu visível | Fase `art` não rodou (blocagem aberta) ou o template sem `sky_mesh_path = 'none'` | Rodar `phase: art`; aplicar `fix_vael_thorn_sky_none.sql` ou ajustar no Manager |
| Fogo das tochas parado no editor | Viewport sem **Realtime** | **Ctrl+R** no viewport; no PIE anima normalmente |
| Peça de arte atravessada pelo jogador | Esperado: arte não tem colisão; quem colide é o bloco escondido | Se o bloco não cobre a peça, ajustar a escala da peça na seção `art.props` |

## 9) Referência de código

- Planta: `tools/dungeon/vael_thorn_layout.json`; geometria e SQL: `tools/dungeon/dungeon_layout.py`.
- Editor: `tools/ue/build_dungeon_blockout.py`.
- Bestiário: `tools/dungeon/vael_thorn_roster.py` → `www/umbra_api/scripts/seed_dungeon_vael_thorn.sql`.
- Spawns: `www/umbra_api/scripts/seed_dungeon_vael_thorn_spawns.sql` (gerado).
- Servidor: `src/zone/InstanceManager.cpp`, `src/zone/nav/NavMeshService.cpp`, `src/zone/NpcAiSystem.cpp`.
- Plano: `docs_main/PLANO_DUNGEON_VAEL_THORN_UE561.md`; fichas: `docs_main/DUNGEON_VAEL_THORN_CRIATURAS.md`; rig: `docs_main/GUIA_RIG_INIMIGOS_UE561.md`.

**Fim do guia.**
