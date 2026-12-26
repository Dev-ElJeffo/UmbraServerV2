# GUIA — Céu por instância, mapas da arena e correções pré-teste (UE 5.6.1)

## Objetivo

- **Céu por instância.** Cada molde de instância (arena ou dungeon) escolhe no Manager a esfera do céu: mesh, material, escala e altura.
  - Antes, o `Lvl_Arena_Hub` não tinha esfera de céu. As cópias das arenas nasciam a ~10 km da origem, com fundo preto, e a SkyLight capturava o vazio. Por isso as faces na sombra ficavam 100% pretas.
- **Mapas da arena:**
  - Coliseu sem as fendas pretas na base do muro;
  - nova **Grande Arena** (`Lvl_Arena_Grand01`, ~110 m, para 3x3 e 5x5);
  - cada mapa de arena com a sua faixa de origem.
- **Câmera:** não atravessa mais as paredes.
- **Correções pré-teste:**
  - morto caindo;
  - "Silenciado ×N";
  - tela de carregamento escondida cedo;
  - "Item #N" no loot do companheiro.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `instance_templates.sky_mesh_path` | Manager → **Instâncias** → "Esfera do céu" | Vazio = o céu do mundo (atores com a tag `UmbraSky`) acompanha a cópia; `none` = sem esfera; `/Game/...Mesh.Mesh` = esfera própria |
| `instance_templates.sky_material_path` | "Material do céu" | Vazio = o material da mesh; `/Game/...Material.Material` troca todos os slots |
| `instance_templates.sky_scale` | "Escala da esfera" | Escala uniforme (0 = 100). O `SM_SkyDome` tem raio de ~4150 uu: 100 ≈ 415 km |
| `instance_templates.sky_offset_z` | "Altura do centro (uu)" | Centro da esfera acima da origem da cópia (negativo baixa o horizonte) |

Padrão das arenas (o SQL já preencheu): `/Game/Necropolis/Placeables/Scenery/SM_SkyDome.SM_SkyDome` + `/Game/Necropolis/Materials/MasterMaterials/M_Sky.M_Sky`, escala 100, altura 0. É o mesmo domo do `Lvl_Tutorial_`.

## 0) Pré-requisitos

**Já feito pelo Claude (2026-12-25):**
- `add_instance_templates_sky.sql` e `add_arena_grand01.sql` rodados no banco;
- PHP sincronizado com o WAMP;
- `zone_server` recompilado (31/31 testes passando);
- Coliseu corrigido e Grande Arena criada no editor, com `.navgeo` exportado.

**Falta você:**
1. **Fechar o editor e compilar o UE.** Só C++, sem módulo novo; Live Coding não pega membro novo no `.h`.
2. **Reiniciar as zones**, inclusive a de arena (servidor 3, `Lvl_Arena_Hub`). Isso carrega o 135 novo, os moldes e as navmesh. Na zone já de pé, `reload_instances` + `reload_navmesh` também servem.
3. **Abrir o Manager novo** (`dotnet build` já passou).

| Asset | Path | Observação |
|-------|------|------------|
| Coliseu (corrigido) | `/Game/Maps/Arena/Lvl_Arena_Coliseum01` | Piso `Col_Piso` agora Ø 8800 (até debaixo da arquibancada) |
| Grande Arena (nova) | `/Game/Maps/Arena/Lvl_Arena_Grand01` | Criada por `tools/ue/build_arena_maps.py` |
| Domo do céu | `/Game/Necropolis/Placeables/Scenery/SM_SkyDome` | Usado pelo molde, não precisa ir para o level |

## 1) Editor — mapas

Nada obrigatório: os levels já foram salvos. Para refazer ou ajustar à mão:

```python
exec(open(r"D:/UmbraServerV2/tools/ue/build_arena_maps.py", encoding="utf-8").read())
fix_coliseum()   # piso do Coliseu
build_grand()    # recria a Grande Arena do zero (apaga as peças e o volume de navmesh dela)
nav_export()     # recalcula a navmesh do level aberto e grava data/navmesh/<Level>.navgeo
```

Rode esses comandos no **Output Log → Python**, sem PIE. Depois do `nav_export()`, espere alguns segundos e rode `Umbra.Nav.Export` de novo: o recálculo é assíncrono.

### 1.1 Grande Arena — `Lvl_Arena_Grand01`

| Grupo (Outliner) | Atores | Medidas |
|------------------|--------|---------|
| `Arena` | `Grd_Piso` | Cilindro Ø 14200, topo z 0 (vai até debaixo da arquibancada) |
| `Arena` | `Grd_Tablado` | Tablado central Ø 1600, 30 uu de altura (sobe andando) |
| `Arena/Muro` | `Grd_Muro01..46` | Anel com face interna em r 5500, 3,5 m de altura, 48 segmentos de 7,5° sem os de 0° e 180° (entradas) |
| `Arena/Arquibancada` (tag `arena_stands`) | `Arq_Plat*`, `Arq_Mureta*`, `Arq_Degrau1_*`, `Arq_Degrau2_*`, `Arq_Fundo*` | Plataforma r 5560–6800 com topo em z 600; mureta em r 5600; degraus em r ≥ 6350 (z 700) e r ≥ 6600 (z 800); fundo até z 1300 |
| `Arena/Entradas` | `EntL_*` (+X) e `EntO_*` (−X) | Corredor com vão de ~700, arco e portão fechado (decorativo) |
| `Arena/Cobertura` | `Grd_Pilar1..4`, `Grd_Ruina1..6` | Pilares Ø 400 × 500 em (±2200, ±2200); ruínas de 150 uu em r 3900 (45°/135°/225°/315°) e r 2600 (90°/270°) |
| `Arena` | `NavMeshBounds_Grand` | 11200 × 11200 × 800, centro (0, 0, 100). Não chega no topo da arquibancada |

Regras para mexer à mão:
- o topo da arquibancada fica a 600 uu ou mais do piso;
- sem escada entre o piso e a arquibancada;
- as linhas dos spawns (eixo X, ±4300) ficam livres.

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Céu da cópia | `Core/UmbraGameInstanceInstances.cpp` (`ApplyInstanceSky`/`ClearInstanceSky`) | No 135 Entered, ao começar a carregar o level, cria a esfera na origem da cópia: `StaticMeshActor` móvel, sem colisão e sem sombra, com o material e a escala. Esconde o céu do mundo (tag `UmbraSky`) e recaptura a SkyLight. Com a mesh vazia, desloca o céu do mundo junto com a cópia. Na saída (135 Left) desfaz tudo |
| Câmera | `UmbraEternumUECharacter.cpp` (`UpdateStaticCameraCollision`) | A varredura inclui o deslocamento de ombro. Sem o piso de 60 uu, a câmera encosta na parede. O ombro encolhe junto com o braço. Se a origem do braço estiver dentro da parede, varre antes da cápsula. Sonda de 12 |
| Morto caindo | `UmbraEternumUECharacter.cpp` (Tick) | Em `Falling`, zera a velocidade horizontal e a entrada; ao pousar, `DisableMovement` |
| Aviso de CC | `Core/UmbraGameInstance.cpp` (`ShowCastBlockedFeedback`) | O mesmo "Silenciado/Atordoado" sai uma vez a cada 3 s (o evento `OnSkillUseFailed` continua a cada tecla) |
| Tela de carregamento | `Core/UmbraGameInstanceInstances.cpp` (`SetLocalPawnFrozen`) | Com a espera do mundo ativa (login → mundo), quem esconde a tela é o `FinishLoadingTravel` |
| Loot do companheiro | `Core/UmbraGameInstanceCompanions.cpp` | Item sem nome no cache: pede o molde (`get_item_templates.php`) e solta a linha na resposta (ou no `LoadInventory`, ou após 3 s) |

## 4) Protocolo

### Opcode 135 (`InstanceState`) — campos trailing do céu

| Campo | Tipo | Observação |
|-------|------|------------|
| `skyMeshPath` | `u16+utf8` (≤ 255) | **trailing**; frame antigo → vazio (céu do mundo acompanha) |
| `skyMaterialPath` | `u16+utf8` (≤ 255) | **trailing**; vazio = material da mesh |
| `skyScale` | `f32` | **trailing**; 0 = 100 |
| `skyOffsetZ` | `f32` | **trailing**; uu acima da origem |

Vem depois de `reason` e só é preenchido no Entered. O cliente antigo ignora o resto do frame. Teste: `InstanceProtocol.StateSkyIsTrailing`.

## 5) Manager — passo a passo

1. **NPC e mundo → Instâncias**, selecione o molde e clique em **Editar**.
2. Bloco **Céu da instância** (logo abaixo de "Ativa"): **Esfera do céu**, **Material do céu**, **Escala da esfera** e **Altura do centro**.
3. Clique em **Salvar**. O Manager manda `reload_instances`, e a próxima cópia já usa o céu novo.
4. A Grande Arena já está cadastrada (`ARENA_GRAND01`, modos `3,5`, no sorteio da fila). Para 1x1, edite **Modos**.

### Origem das cópias (faixas por mapa)

As vagas são por molde: dois moldes com a mesma origem empilham cópias no mesmo lugar. Use uma faixa de X diferente por molde, dentro de ±1.000.000.

| Molde | Origem X | Origem Y | Observação |
|-------|----------|----------|------------|
| `ARENA_RING01` | 600000 | −900000 | Como estava |
| `ARENA_COLISEUM01` | −600000 | −900000 | Era igual ao Ringue |
| `ARENA_GRAND01` | −300000 | −900000 | Nova |
| `VAEL_THORN` | 900000 | −900000 | Era igual ao Ringue (`fix_instance_template_origins.sql`) |
| `INST_TEST` | −900000 | −900000 | Era igual ao Ringue |

As dungeons ficam nas faixas mais externas (X ±900000), longe do mundo aberto de 8 km. Os NPCs das cópias usam coordenada local + origem, então trocar a origem não mexe neles.

Proteções contra repetição:
- **Manager:** molde novo já nasce numa faixa livre. Ao salvar, avisa se a área das cópias encosta na de outro molde da mesma zone (X a menos de 1 km e faixa de Y que se encosta) e sugere uma faixa livre.
- **Zone:** ao carregar os moldes, loga `WARN [InstanceManager] moldes A e B usam a mesma área de cópias`. Teste: `InstancePure.CopyAreasOverlap`.

## 6) QA (PIE)

| Cenário | Esperado |
|---------|----------|
| Arena 1x1 no Ringue e no Coliseu | Céu com nuvens, sem faces pretas, sem fenda preta na base do muro do Coliseu |
| Treino 3x3 ou 5x5 com **Mapa = Grande Arena** | Carrega a arena grande; bots andam pelo piso e contornam pilares e ruínas |
| Espectador na Grande Arena | Fica na arquibancada (8 pontos em r 6000) |
| Encostar na parede com a câmera de ação (ombro para o lado da parede) | A câmera encosta e não mostra o outro lado |
| Ficar silenciado e apertar várias skills | Um aviso a cada 3 s, sem "×N" |
| Morrer no ar | Cai reto e não anda depois de pousar |
| Pet coleta item novo | Linha com o nome real do item |
| Dungeon (Vael Thorn) | Igual a antes (molde sem céu = céu do mundo) |
| PIE com 2 clients na mesma partida | Os dois veem o céu; ao sair da arena o céu some junto com o level |

## 7) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Céu continua preto na arena | Zone antiga (135 sem o trailing) ou UE sem compilar | Reiniciar a zone de arena e compilar o UE; no Output Log deve sair `InstanceState (135) Entered ... sky=/Game/...` |
| `Céu da instância: mesh não encontrada` | Path errado no Manager | Copiar a referência do asset (**botão direito → Copy Reference**) |
| Céu aparece mas as sombras continuam pretas | A SkyLight do level não é de captura em tempo real | No Hub ela é `Real Time Capture`; em outro level, ligar ou subir a intensidade |
| Bots parados na Grande Arena | `.navgeo` não carregado | `reload_navmesh` na zone; conferir `data/navmesh/Lvl_Arena_Grand01.navgeo` |
| Grande Arena não aparece na lista de mapas | Zone sem `reload_instances` ou modo 1x1 | Reiniciar a zone; o molde aceita só 3x3 e 5x5 |
| Câmera muito colada em corredor estreito | Sonda de 12 encosta cedo | Ajustar `CameraProbeRadius` no BP do personagem (Camera\|Collision) |

## 8) Referência de código

- SQL:
  - `www/umbra_api/scripts/add_instance_templates_sky.sql`
  - `www/umbra_api/scripts/add_arena_grand01.sql`
- Zone:
  - `src/zone/InstanceManager.{hpp,cpp}` (carga + `fillInstanceSky`)
  - `src/zone/MovementProtocol.hpp` (135)
  - `tests/test_instances.cpp`
- PHP: `api/admin/instance_admin_helpers.php`, `create_instance_template.php`, `update_instance_template.php`, `list_instance_templates.php`
- Manager:
  - `Models/InstanceTemplateRow.cs`
  - `ViewModels/MainViewModel.Instances.cs`
  - `Views/InstancesEditorView.xaml`
- UE:
  - `Core/UmbraGameInstance.h`
  - `Core/UmbraGameInstanceInstances.cpp`
  - `Core/UmbraGameInstance.cpp`
  - `Core/UmbraGameInstanceCompanions.cpp`
  - `UmbraEternumUECharacter.{h,cpp}`
- Mapas: `tools/ue/build_arena_maps.py`
