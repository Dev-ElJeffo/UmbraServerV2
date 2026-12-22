# GUIA — Navmesh no servidor, etapa N1 (UE 5.6.1)

> Escopo do N1: o servidor passa a **conhecer o chão andável** de cada mapa, igual ao que você vê no editor.
> Ninguém usa isso ainda: os mobs passam a usar no **N2** e os bots da arena na etapa **D**.
> Este guia explica tudo do zero, para quem nunca mexeu com navmesh.

---

## Objetivo

- Montar a navmesh de um level no editor (é o desenho verde do chão por onde dá para andar).
- Exportar essa navmesh para um arquivo que o servidor lê (`data/navmesh/<Level>.navgeo`).
- A zone carrega o arquivo e responde a quatro perguntas sobre o mapa:
  1. **qual o caminho** de A até B sem atravessar parede;
  2. **qual a altura do chão** num ponto X/Y;
  3. **dá para ir em linha reta** de A até B (linha de visão);
  4. **me dá um ponto andável perto daqui** (para o mob passear).
- Mapa sem arquivo continua funcionando como hoje: as perguntas respondem "não sei" e o código que perguntou segue o comportamento antigo.

---

## O que é uma navmesh (explicação curta)

Um personagem controlado pelo jogador anda pelo mapa com colisão: o motor da Unreal impede que ele entre na parede. Um mob ou um bot controlado **pelo servidor** não tem essa colisão, porque o servidor não roda a física do mapa. Até hoje o servidor move o mob em linha reta até o alvo, e é por isso que ele atravessa parede e fica com a altura errada em rampa.

A **navmesh** (malha de navegação) resolve isso. Ela é um conjunto de polígonos deitados sobre o chão que cobre só o espaço andável:

- onde tem parede, pilar, árvore ou caixa, a malha tem um **buraco**;
- a malha já fica **afastada das paredes** pela largura do personagem (o "raio do agente"), então um ponto dentro dela é um lugar onde o personagem cabe;
- degrau alto demais e rampa íngreme demais ficam de fora;
- dois pedaços de malha só se ligam se o personagem consegue passar de um para o outro.

Com a malha, achar um caminho vira um problema de "ligar polígonos vizinhos" (algoritmo A*), que é muito rápido.

A Unreal gera essa malha sozinha com uma biblioteca chamada **Recast** (gera) e **Detour** (consulta). O servidor usa as **mesmas** duas bibliotecas, na versão oficial e aberta (`third_party/recastnavigation`, licença zlib).

### Vocabulário usado neste guia

| Termo | O que é |
|---|---|
| **Agente** | O "tamanho padrão" de quem anda na malha: raio (largura), altura, degrau máximo e inclinação máxima |
| **NavMeshBoundsVolume** | Caixa que você coloca no level dizendo "gere navmesh aqui dentro". Fora dela não há malha |
| **RecastNavMesh-Default** | Ator que a Unreal cria sozinha quando existe um NavMeshBoundsVolume. Guarda a malha gerada e as configurações |
| **Nav Modifier Volume** | Caixa que muda a malha dentro dela. Com a área **NavArea_Null**, apaga a malha ali (área proibida) |
| **Tile** | A malha é dividida em quadrados (tiles) para poder ser montada e consultada por partes |
| **Polígono** | Cada pedaço da malha. Um caminho é uma sequência de polígonos vizinhos |
| **`.navgeo`** | Arquivo que o editor exporta: os triângulos da malha + as medidas do agente. É a fonte, vai para o git |
| **`.navbin`** | Cache que a zone grava depois de montar a malha. Só acelera a próxima subida. Pode apagar |

---

## 0) Pré-requisitos

| Item | Como conferir |
|---|---|
| Biblioteca no repositório | A pasta `third_party/recastnavigation` existe e tem `Recast/` e `Detour/`. Se estiver vazia: `git submodule update --init third_party/recastnavigation` na raiz do repo |
| Servidor compilado | `cd D:\UmbraServerV2\build` → `cmake --build . --config Release --target zone_server` |
| UE compilado | O `UmbraEternumUE.Build.cs` ganhou a dependência `NavigationSystem`: feche o editor e faça **rebuild** (Live Coding não pega mudança de `Build.cs`) |
| Pasta dos arquivos | `D:\UmbraServerV2\data\navmesh\` (já existe, com um `README.md`) |

---

## 1) Montar a navmesh no editor (passo a passo)

Faça isso em cada level que o servidor vai usar. Comece pelo **`Lvl_Arena_Ring01`** (pequeno, bom para aprender), depois o **`Lvl_Tutorial_`**.

### 1.1 Medidas do agente (uma vez por projeto)

As medidas dizem à Unreal o tamanho do personagem. Os nossos personagens têm cápsula de **raio 42** e **meia-altura 96** (altura total 192 cm), tanto o jogador (`UmbraEternumUECharacter.cpp`) quanto os NPCs (`UmbraNpcCharacter.cpp`).

1. Menu **Edit → Project Settings**.
2. Na lista da esquerda, desça até **Engine → Navigation Mesh**.
3. Na seção **Generation**, ajuste:

| Campo | Valor | Por quê |
|---|---|---|
| **Agent Radius** | `42` | Raio da cápsula. A malha fica a 42 cm das paredes: um ponto da malha é um lugar onde o personagem cabe |
| **Agent Height** | `192` | Altura total. Lugar com teto mais baixo que isso fica sem malha |
| **Agent Max Slope** | `44` | Rampa mais íngreme que 44° fica sem malha (o personagem não sobe) |

4. Ainda em **Generation**, abra **Navigation Mesh Resolution Params → Default**:

| Campo | Valor | Por quê |
|---|---|---|
| **Cell Size** | `25` | Tamanho do "pixel" horizontal usado para gerar a malha. Menor = mais preciso e mais pesado. 25 é o padrão do UE 5.6 |
| **Cell Height** | `10` | Mesmo conceito, na vertical |
| **Agent Max Step Height** | `45` | Degrau mais alto que 45 cm separa a malha (o personagem não sobe) |

5. Na seção **Runtime**, deixe **Runtime Generation** em **Static**. O jogo não precisa regenerar a malha durante a partida; o servidor usa a que você exportou.

> Se não achar algum campo no Project Settings, os mesmos campos aparecem no ator **RecastNavMesh-Default** (passo 1.3) no painel **Details**, seção **Generation**. O exportador lê os valores desse ator.

> **Já feito no projeto:** esses valores estão gravados em `UmbraEternumUE/Config/DefaultEngine.ini`, nas seções `[/Script/NavigationSystem.NavigationSystemV1]` (`+SupportedAgents=(Name="Default",…AgentRadius=42,AgentHeight=192,AgentStepHeight=45…)`) e `[/Script/NavigationSystem.RecastNavMesh]` (`AgentMaxSlope=44` e `NavMeshResolutionParams[1]=(CellSize=25,CellHeight=10,AgentMaxStepHeight=45)`). Atenção: mudar só o ator **RecastNavMesh-Default** não basta, porque ao reabrir o level ele volta aos valores do projeto. A linha de log do `Umbra.Nav.Export` mostra os valores usados (`raio=42 altura=192 degrau=45 inclinação=44, célula=25/10`); se aparecer `raio=35 altura=144`, o projeto está com os padrões da engine.

### 1.2 Colocar o NavMeshBoundsVolume

1. Abra o level (ex.: **Content Browser → `/Game/Maps/Arena/Lvl_Arena_Ring01`**, duplo clique).
2. Abra o painel **Place Actors** (menu **Window → Place Actors**, ou o botão **+** com cubo na barra de cima → **Place Actors Panel**).
3. Na busca do painel, digite **NavMeshBoundsVolume**.
4. Arraste o **Nav Mesh Bounds Volume** para o viewport.
5. Com ele selecionado, no painel **Details**, ajuste **Location** e **Scale** (ou as medidas do **Brush Settings**) para a caixa **cobrir todo o chão andável e um pouco acima dele**:
   - **Ring01:** o piso vai de -2000 a 2000 em X e Y e fica em Z = 0. Use **Location (0, 0, 100)** e, em **Brush Settings**, **X = 4200, Y = 4200, Z = 600**.
   - **Tutorial:** cubra a área onde os mobs e os jogadores andam. Pode ser uma caixa grande só; se o mapa for grande, prefira várias caixas menores sobre as áreas usadas (gera mais rápido). O volume atual (`NavMeshBounds_Tutorial`) cobre **o landscape inteiro**: **Location (0, 0, 3000)** e **Scale (4.513, 2.233, 1.833)** sobre a caixa original, o que dá x e y de −75.600 a 75.600 e z de −8.000 a 14.000. Resultado: 381.630 triângulos, `.navgeo` de 10,4 MB; no servidor, 8.867 tiles montados em ~20 s na 1ª subida (em segundo plano) e lidos do cache nas seguintes. Isso também deixa o `.umap` maior (~85 MB), porque o UE grava a malha dentro do level.
6. A caixa só precisa ir um pouco abaixo do chão e até uns 3–4 m acima: altura demais não quebra nada, só deixa a geração mais lenta.

### 1.3 Ver a malha gerada

1. Clique no viewport e aperte **P**. A área andável fica **verde**.
2. A Unreal gera a malha sozinha em segundos (aparece uma barra de progresso no canto inferior direito; espere sumir).
3. No **Outliner** apareceu o ator **RecastNavMesh-Default**: é ele que guarda a malha. Não apague.
4. Confira:
   - os **buracos** em volta dos pilares e encostados nas paredes (é o raio de 42 cm);
   - nada de verde em cima dos pilares, das paredes ou de objetos onde ninguém deve subir;
   - nenhum "furo" no meio do chão onde o personagem deveria andar.
5. Se algo estiver errado, ajuste e espere regenerar. Para forçar: menu **Build → Build Paths**.

### 1.4 Proibir uma área (opcional)

Quando um lugar tem chão mas ninguém deve andar ali (borda de penhasco decorativo, área de cenário):

1. **Place Actors** → busque **Nav Modifier Volume** → arraste para o viewport.
2. Posicione e escale cobrindo a área.
3. No **Details**, em **Default → Area Class**, escolha **NavArea_Null**.
4. O verde some ali. (As outras áreas, como NavArea_Obstacle, entram como chão comum nesta versão.)

### 1.5 Salvar

**File → Save Current Level** (Ctrl+S). O volume e as configurações ficam no level.

---

## 2) Exportar para o servidor

### 2.1 Rodar o comando

1. Com o level aberto e a malha verde pronta (sem barra de progresso), abra o console do editor:
   - aperte a tecla **`** (crase, à esquerda do 1); ou
   - menu **Window → Output Log** e use o campo **Cmd** no rodapé.
2. Digite **`Umbra.Nav.Export`** e aperte **Enter**.
3. No **Output Log** aparece uma linha assim:

```
[UmbraNavExport] Lvl_Arena_Ring01 exportado: 1234 vértices, 1800 triângulos, 43.0 KB -> D:/UmbraServerV2/data/navmesh/Lvl_Arena_Ring01.navgeo (agente raio=42 altura=192 degrau=45 inclinação=44, célula=25/10). Depois: reload_navmesh na zone.
```

4. Confira na pasta `D:\UmbraServerV2\data\navmesh\` que o arquivo **`Lvl_Arena_Ring01.navgeo`** foi criado (ou atualizado).

> Para gravar em outra pasta: `Umbra.Nav.Export D:/outra/pasta`. Sem argumento, ele grava em `<pasta do projeto UE>/../data/navmesh`, que é a raiz do repositório do servidor.

### 2.2 Quando exportar de novo

Sempre que mudar algo que muda o verde:

- mover, criar ou apagar parede, pilar, rampa, piso ou objeto com colisão;
- mudar o NavMeshBoundsVolume ou um Nav Modifier Volume;
- mudar as medidas do agente (1.1).

Depois de exportar, a zone precisa reler: reinicie a zone, ou clique em **Recarregar navmesh** (Manager → **NPC e mundo** → **Instâncias**, ao lado de **Recarregar no Zone**), que manda o `reload_navmesh` (seção 6) a todas as zones.

### 2.3 O que o exportador grava (detalhe técnico)

O comando lê a malha **já gerada** pelo editor (`ARecastNavMesh::GetDebugGeometryForTile`, a mesma usada para desenhar o verde) e grava, em binário little-endian:

| Campo | Conteúdo |
|---|---|
| `magic` | `UNAVGEO1` (identifica o arquivo) |
| `version` | `1` |
| `levelName` | Nome curto do level (`Lvl_Arena_Ring01`). No PIE o prefixo `UEDPIE_0_` é removido |
| agente (6 números) | raio, altura, degrau, inclinação, tamanho de célula e altura de célula |
| vértices | x, y, z de cada ponto, em **cm, coordenadas do mundo** (as mesmas do protocolo) |
| triângulos | 3 índices por triângulo |
| áreas | a área da Unreal de cada triângulo (63 = padrão) |

Por que não copiar a malha da Unreal direto? A Unreal 5 usa uma versão **modificada** da Detour (coordenadas em `double` e estruturas próprias). Os bytes dela não abrem na Detour oficial do servidor. Os triângulos, por outro lado, já são só o chão andável aprovado pela Unreal, então reconstruir a partir deles dá a mesma malha (seção 3).

---

## 3) O que o servidor faz com o arquivo (não precisa de Graph)

Tudo isto é automático. Está aqui para você entender o que acontece e saber ler o log.

### 3.1 Ao subir a zone

1. A zone procura a pasta **`navmesh.dir`** (padrão `data/navmesh`). Como o Manager sobe a zone em `build\bin\Release`, ela procura a pasta ali e **sobe até 4 pastas** até achar `data\navmesh` na raiz do repositório.
2. Um **worker próprio** (thread separada) lê todos os `.navgeo` da pasta. A zone **não espera** isso para aceitar jogadores.
3. Para cada level:
   - calcula um **hash** (impressão digital) do `.navgeo`;
   - se existe um `.navbin` com o **mesmo hash**, carrega o cache (milissegundos);
   - senão, **monta** a malha (3.2) e grava o `.navbin` para a próxima vez.
4. No log da zone aparece, por level:

```
[NavMesh] Lvl_Arena_Ring01: 16 tiles, 210 polígonos (35 ms, montada do .navgeo)
[NavMesh] 1 malha(s) carregada(s) de 'D:\UmbraServerV2\data\navmesh'
```

   Na próxima subida, o mesmo level aparece com `cache .navbin`.

### 3.2 Como a malha é montada (Recast), etapa por etapa

O servidor recebe os triângulos do chão e refaz a malha no formato da Detour oficial. As etapas, na ordem (`NavMeshBuilder.cpp`):

1. **Conversão de eixo.** A Unreal usa Z para cima; a Recast usa Y para cima. Cada ponto (x, y, z) vira (x, z, -y). É uma rotação, não um espelho, então a ordem dos vértices (e a "frente" de cada triângulo) se mantém. Na volta, o servidor faz o inverso: todas as respostas saem em coordenadas da Unreal.
2. **Divisão em tiles.** O mapa é cortado em quadrados de **64 células** (com célula de 25 cm, 16 m de lado). Cada tile é montado separado; isso permite mapas grandes e deixa cada tile pequeno.
3. **Voxelização** (`rcRasterizeTriangles`). Os triângulos do tile viram colunas de "voxels" (cubinhos de 25 x 25 x 10 cm). É como desenhar o chão em pixels 3D.
4. **Campo compacto** (`rcBuildCompactHeightfield`). Junta as colunas vizinhas que se ligam: duas células só se ligam se a diferença de altura for no máximo o **degrau** do agente.
   - O servidor **não** reaplica os filtros de parede e de borda da Recast, nem a **erosão pelo raio**: a malha da Unreal já vem afastada das paredes. Aplicar de novo afinaria a malha duas vezes.
5. **Regiões** (`rcBuildDistanceField` + `rcBuildRegions`). Agrupa as células em áreas contínuas. Ilhas menores que 2 x 2 células são descartadas (sujeira).
6. **Contornos** (`rcBuildContours`). Traça o contorno de cada região e simplifica (erro máximo de 1,3 célula).
7. **Polígonos** (`rcBuildPolyMesh`). Corta cada contorno em polígonos convexos de até 6 lados. Esses são os polígonos do A*.
8. **Detalhe de altura** (`rcBuildPolyMeshDetail`). Guarda a altura real do chão dentro de cada polígono (para rampas e terreno irregular).
9. **Dados do tile** (`dtCreateNavMeshData`) e **encaixe** na malha (`dtNavMesh::addTile`). Os tiles vizinhos se ligam pelas bordas.

Cada polígono recebe a área 0 (chão comum, custo 1) e a marca "andável". As áreas especiais da Unreal (como NavArea_Obstacle) ficam como chão comum nesta versão.

### 3.3 Cópias de instância e partidas de arena

Uma instância (dungeon, ringue da arena) roda como **cópia deslocada** do level: o `Lvl_Arena_Ring01` da partida 7 pode estar na posição (600000, -900000). O servidor usa **a mesma malha do molde** e soma/subtrai a **origem da cópia** (`offset`) em toda consulta. Uma malha serve para todas as cópias.

### 3.4 Segurança das consultas entre threads

A Detour não pode ser usada por duas threads ao mesmo tempo com o mesmo objeto de consulta. Cada thread da zone (combate, IA, admin) ganha o **seu** objeto de consulta por malha, criado na primeira pergunta. Quando uma malha é recarregada, ela ganha um número novo e as threads criam consultas novas; a malha antiga só é liberada quando ninguém mais está usando.

### 3.5 Quando não há malha

- Pasta inexistente: log `[NavMesh] pasta '...' não existe: zone sem navmesh (mobs seguem em linha reta)`.
- Level sem `.navgeo`: as perguntas sobre ele respondem "não sei" (`false`), sem erro.
- `.navgeo` corrompido: log de erro com o motivo e o level fica sem malha. A zone sobe normalmente.

---

## 4) As consultas (para que servem no N2 e na D)

Todas recebem e devolvem **coordenadas do mundo da Unreal** (cm, Z para cima). O `offset` é a origem da cópia (3.3); no mundo aberto é (0, 0, 0).

| Consulta | Pergunta | Resposta | Uso previsto |
|---|---|---|---|
| `findPath(level, de, para)` | Como chego lá sem atravessar nada? | Lista de **cantos** do caminho (do início ao fim). Se o destino não é alcançável (outra ilha), vem um caminho **parcial** até o ponto mais perto | Mob perseguindo o jogador; bot indo até o alvo |
| `groundZ(level, x, y, zDica)` | Qual a altura do chão aqui? | Z do chão. A `zDica` (geralmente o Z atual) escolhe o andar certo quando há chão sobreposto (ponte, 2º piso). Fora da malha: "não sei" | Mob e bot com a altura certa em rampa |
| `hasLineOfSight(level, de, para)` | Dá para ir em linha reta? | Sim/não. Parede, pilar e **buraco no chão** bloqueiam | Mob à distância só ataca com linha livre; bot mira |
| `nearestPoint(level, p)` | Qual o ponto andável mais perto? | Ponto da malha até 3 m de distância (configurável) | Corrigir spawn ou destino fora da malha |
| `randomPointAround(level, centro, raio)` | Me dá um lugar andável por perto | Ponto sorteado **dentro do raio**, alcançável em linha reta a partir do centro | Wander (passeio) do mob |
| `moveAlongSurface(level, de, para)` (N2) | Dou um passo curto até ali: onde termino? | O ponto final do passo **sem sair da malha**: na parede o movimento desliza ao longo dela e para. O z vem do chão | Cada passo do mob; recuo do ranged; empurrão do corpo do jogador |

---

## 5) Configuração (opcional)

Nada precisa ser alterado no `config/server.json`: os padrões funcionam. Se quiser mudar, as chaves são:

| Chave | Padrão | O que faz |
|---|---|---|
| `navmesh.enabled` | `true` | `false` desliga tudo (a zone nem lê a pasta) |
| `navmesh.dir` | `data/navmesh` | Pasta dos arquivos. Caminho relativo é procurado a partir da pasta da zone e até 4 pastas acima. Em produção (Proxmox), use um caminho absoluto |
| `navmesh.write_cache` | `true` | `false` não grava `.navbin` (útil se a pasta for só leitura) |
| `navmesh.npc_enabled` (N2) | `true` | `false` faz os mobs voltarem à linha reta, sem desligar a malha (o `nav_query` continua funcionando). Vale ao reiniciar a zone |
| `navmesh.default_level` (N2) | vazio | Level usado no mundo aberto quando a zone não está registrada em `game_servers` (dev sem canais). Ex.: `/Game/Maps/Lvl_Tutorial_.Lvl_Tutorial_` |

---

## 6) Comandos de admin (canal TCP do Manager)

| Comando | Argumentos | Resposta |
|---|---|---|
| `reload_navmesh` | — | Agenda a releitura da pasta. Em poucos segundos o log mostra as malhas de novo. Malha nova troca a antiga sem parar o jogo |
| `nav_status` | — | Lista das malhas carregadas (tiles, polígonos, tempo, se veio do cache, medidas do agente) e erros de carga |
| `nav_query` | `{"level":"Lvl_Arena_Ring01","from":[-1500,0,100],"to":[1500,0,100]}` (+ `"offset":[x,y,z]` opcional) | Caminho, se é parcial, altura do chão no `from` e linha de visão |

**Atenção ao `offset`:** os pontos `from`/`to` são sempre do **mundo**, já deslocados. Para testar uma cópia com origem (100000, 0, 0), mande `from` = (98500, 0, 0), não (-1500, 0, 0).

O `reload_navmesh` tem botão no Manager: **NPC e mundo** → **Instâncias** → **Recarregar navmesh**. O `nav_status` e o `nav_query` ainda não têm campo no Manager; no QA, o Claude os manda e mostra o resultado.

---

## 7) QA

### 7.1 Testes automáticos (servidor)

Em `D:\UmbraServerV2\build`: `ctest -C Release --output-on-failure`. O `NavMeshTests` (18 testes; os do N2 estão em 7.3 e os de vagas em 11.4; `tests/test_navmesh.cpp`) monta um chão de 20 x 20 m com um "rio" sem chão no meio e confere:

| Teste | Confere |
|---|---|
| Formato | Gravar e ler o `.navgeo` dá o mesmo conteúdo; arquivo com magic errado, índice fora do lugar ou truncado é recusado |
| Caminho | De um lado do rio ao outro, o caminho contorna pela ponta (passa de x = 550) e tem mais de 2 pontos |
| Altura | `groundZ` = 50 ± 12 no chão; "não sei" dentro do rio, fora do mapa e em level sem malha |
| Linha de visão | Bloqueada atravessando o rio; livre pela margem |
| Cópia deslocada | Mesmo caminho e mesma altura com origem (100000, -50000, 300) |
| Ponto aleatório | 20 sorteios, todos dentro do raio de 3 m e sobre o chão |
| Cache | `.navbin` gravado e lido com os mesmos tiles e polígonos; hash diferente = remonta |
| Pasta | A zone acha `data/navmesh` subindo a partir de `build/bin/Release` |

### 7.2 No editor e na zone (Ring01)

| # | Ação | Resultado esperado |
|---|---|---|
| 1 | Colocar o NavMeshBoundsVolume no `Lvl_Arena_Ring01` (1.2) e apertar **P** | Piso verde, com um buraco de ~3,8 m de diâmetro em cada um dos 4 pilares (pilar de 3 m + 42 cm de cada lado) e uma faixa sem verde de 42 cm encostada nas paredes |
| 2 | `Umbra.Nav.Export` | Linha `[UmbraNavExport] Lvl_Arena_Ring01 exportado: ...` e o arquivo em `data\navmesh` |
| 3 | Reiniciar a zone de arena (server 3) | Log `[NavMesh] Lvl_Arena_Ring01: N tiles, M polígonos (... montada do .navgeo)` |
| 4 | Reiniciar de novo | A mesma linha com `cache .navbin` |
| 5 | Claude manda `nav_query` de (-1500, 0, 100) a (1500, 0, 100) | `path_ok = true`, `path_partial = false`, `ground_z_from` = 0 ± 10 |
| 6 | Claude manda `nav_query` de (0, -1500, 100) a (0, 1500, 100) | Caminho com **2 pontos** (linha reta livre entre os pilares) e `line_of_sight = true` |
| 7 | Claude manda `nav_query` de (900, 900, 100) a (1500, 1500, 100) | O pilar NE (1200, 1200; ringue de 80×80 m) está no meio: `line_of_sight = false` e caminho com **mais de 2 pontos** |
| 8 | Repetir o 1–4 no `Lvl_Tutorial_` | Log com a malha do Tutorial; zone sobe normalmente |

### 7.3 Mobs na navmesh (N2), PIE com 2 jogadores

Antes: reiniciar as zones (os 3 servidores) para pegar o `zone_server.exe` novo. No log de cada zone deve aparecer `[NavMesh] mobs usam a navmesh quando o level tem .navgeo`.

| # | Ação | Resultado esperado |
|---|---|---|
| 0 | Primeira subida depois da expansão | Log `[NavMesh] Lvl_Tutorial_: 8867 tiles ... (montada do .navgeo)` uns 20 s depois de a zone subir. Nesse intervalo os mobs andam em linha reta (normal) |
| 1 | Tutorial: puxar um mob da área central (ex.: perto de (-1347, -1310)) e correr para trás de uma pedra/casa | O mob **contorna** o obstáculo em vez de atravessar; o Output Log do PIE não mostra o mob "afundando" ou "voando" |
| 2 | Puxar um mob morro acima (ex.: rota do NPC 1 até a área do NPC 27, em (-4941, -9412)) | O mob sobe e desce acompanhando o chão (no servidor o z vai de cerca de −680 a 675 nesse trajeto) |
| 3 | Fugir até o mob desistir (leash) | Ele volta para o spawn **pelo caminho**, sem cortar pelo morro |
| 4 | Ficar parado perto de um mob passivo com `roam_radius` | Os pontos de passeio ficam sempre em lugar andável (nunca dentro de parede/pedra) |
| 5 | Mob ranged (com `combat_stop_range`) encostado numa parede: chegar perto dele | Ele recua só até a parede e para (não atravessa) |
| 6 | Arena (Ring01): se houver mob de molde na arena, puxá-lo para trás de um pilar | Contorna o pilar (malha deslocada pela origem da cópia) |
| 7 | `navmesh.npc_enabled = false` no `config/server.json` + reiniciar a zone | Mobs voltam à linha reta (comportamento antigo), prova de que o desligamento funciona. Volte para `true` depois |

Teste automático: `NavMeshTests` agora tem **18** testes (os 4 de vagas estão em 11.4); dos anteriores, 14 (4 do N2: o passo para na margem do rio; o navegador contorna o rio sem pisar nele, cada passo ≤ tamanho pedido; recalcula quando o alvo atravessa o rio; sem malha devolve "use o movimento antigo").

---

## 8) Troubleshooting

| Sintoma | Causa | Ação |
|---|---|---|
| `Umbra.Nav.Export` não é reconhecido no console | UE não foi recompilado depois do N1 | Fechar o editor e fazer rebuild (o `Build.cs` mudou) |
| "o level não tem sistema de navegação" ou "nenhum RecastNavMesh no level" | Falta o NavMeshBoundsVolume | Passo 1.2 e esperar o verde aparecer |
| "a navmesh ainda está sendo gerada" | Geração em andamento | Esperar a barra do canto inferior direito sumir e rodar de novo |
| "a navmesh está vazia" | A caixa não cobre o chão, ou o chão não tem colisão | Ajustar a caixa; conferir que o piso tem **Collision Presets** com colisão (BlockAll) |
| Verde em cima de pilar ou parede | Objeto mais largo/baixo que o agente, ou sem colisão de cima | Nav Modifier Volume com **NavArea_Null** em cima (1.4) |
| Furo no meio do chão | Degrau maior que 45 cm ou inclinação maior que 44° entre pedaços do piso | Corrigir a malha do piso ou aumentar **Agent Max Step Height** (1.1) e exportar de novo |
| Log `pasta '...' não existe` | Zone subiu de uma pasta sem `data\navmesh` acima dela | Conferir que existe `D:\UmbraServerV2\data\navmesh`; em produção, `navmesh.dir` absoluto |
| Log `[NavMesh] Lvl_X: não é um .navgeo` / `arquivo truncado` | Arquivo corrompido ou cópia pela metade | Exportar de novo |
| Log `cache não gravado` | Pasta sem permissão de escrita | Dar permissão ou `navmesh.write_cache = false` (a zone monta a cada subida) |
| Exportou, mas a zone continua com a malha antiga | A zone ainda não releu | Reiniciar a zone ou `reload_navmesh` |
| `Lvl_X.navgeo foi exportado do level 'Lvl_Y'` no log | Arquivo renomeado à mão | Exportar com o level certo aberto; o nome do arquivo é o que vale |
| (N2) Mob ainda atravessa parede | O level do canal não tem `.navgeo`, ou o `level_path` do canal está vazio no Manager → **Canais** | Conferir `level_path` do servidor e se existe `data\navmesh\<Level>.navgeo`; reiniciar a zone |
| (N2) Mob para longe do jogador e fica olhando | O jogador está numa área sem ligação com a do mob (planalto, telhado): o caminho é **parcial** | Normal. Se a área devia ser andável, faltou malha ali (degrau/inclinação, 8 acima): corrigir no editor e exportar |
| (N2) Mob "teleporta" para o spawn ao desistir | O spawn está numa ilha sem ligação com onde ele estava (caminho parcial até o fim) | Mover o spawn para dentro da malha (Manager → NPC) ou cobrir a área com o volume e exportar |
| (N2) Aviso `[NpcAi] tick lento` novo | Muitos mobs recalculando caminho ao mesmo tempo | Mandar o log; o recálculo já é limitado a 1 a cada 300 ms por mob |

---

## 9) Referência de código

| Peça | Arquivo |
|---|---|
| Biblioteca | `third_party/recastnavigation` (submódulo, tag v1.6.0); alvo CMake `umbra_recast` no `CMakeLists.txt` da raiz (só Recast + Detour, refs de 64 bits `DT_POLYREF64`) |
| Formato `.navgeo` | `src/zone/nav/NavGeoFormat.hpp` |
| Montagem e cache | `src/zone/nav/NavMeshBuilder.{hpp,cpp}` |
| Carga e consultas | `src/zone/nav/NavMeshService.{hpp,cpp}` |
| Ligação na zone | `src/zone/ZoneServer.{hpp,cpp}` (`navmesh.*`, `getNavMeshService()`) |
| Comandos de admin | `src/admin/ServiceAdminRegister.cpp` (`reload_navmesh`, `nav_status`, `nav_query`) |
| Testes | `tests/test_navmesh.cpp` |
| Exportador (editor) | `UmbraEternumUE/Source/UmbraEternumUE/Systems/UmbraNavExport.{h,cpp}` |
| Vagas em volta do alvo | `src/zone/nav/MobSlots.{hpp,cpp}` (`computeMobSlots`); uso em `NpcAiSystem.cpp` (`slots_`, `slotRingRadius`) |
| Seguidor de caminho (N2) | `src/zone/nav/NpcNavigator.{hpp,cpp}` (`advanceTowards`, `slideTo`) |
| IA dos mobs (N2) | `src/zone/NpcAiSystem.{hpp,cpp}` (`navMoveToward`, `navSlide`, `navPivot`); estado em `NpcRuntimeInstance::nav` (`NpcManager.hpp`) |
| Malha por camada (N2) | `ZoneServer.cpp` (resolver: canal → `game_servers.level_path`; cópia → `InstanceManager::navCopyContexts()`) |
| Dados | `data/navmesh/` (`.navgeo` no git, `.navbin` ignorado) |

**Protocolo:** nenhuma mudança. O cliente não participa: a navmesh é só do servidor.

---

## 10) N2: como os mobs usam a navmesh (detalhe por detalhe)

Nada para fazer no editor nem no Manager: basta o `.navgeo` do level existir (seções 1 e 2) e a zone ser reiniciada.

### 10.1 Qual malha cada mob usa

Todo mob vive numa **camada**: 0 = mundo aberto do canal; outro número = cópia de instância ou partida de arena.

| Camada | Level procurado | Offset |
|---|---|---|
| 0 (mundo aberto) | `level_path` do servidor em **Manager → Canais** (ex.: `/Game/Maps/Lvl_Tutorial_.Lvl_Tutorial_` → `Lvl_Tutorial_`) | (0, 0, 0) |
| Cópia de instância/arena | `map_path` do molde em **Manager → Instâncias** (ex.: `Lvl_Arena_Ring01`) | origem da cópia (a mesma do log `[InstanceManager] criada instância ... origem x,y,z`) |

A lista é refeita a cada 1 s. Se o level não tem `.navgeo` (ex.: o `Lvl_Arena_Hub`), aquele mob anda como antes, em linha reta. Isso vale mob a mob: um mapa com malha e outro sem convivem na mesma zone.

### 10.2 Cada movimento, antes e depois

| Movimento | Antes | Agora (com malha) |
|---|---|---|
| **Perseguição** | Reta até o jogador (atravessava tudo) | Caminho pela malha até o ponto de parada perto do jogador. Se há linha de visão livre, vai reto sem calcular nada. Se não, calcula o caminho (A*) e segue os cantos. Recalcula no máximo a cada **300 ms**, e só se o jogador andou mais de **75 cm** desde o último cálculo |
| **Voltar para casa** | Reta até o spawn | Um caminho até o spawn, calculado uma vez. Se o spawn não for alcançável (outra ilha), ao chegar ao fim do caminho o mob é colocado no spawn |
| **Tomar dano voltando** | Ignorava o dano e seguia voltando | Volta a perseguir quem bateu, **se estiver dentro de 90% do leash** do spawn. Mais longe que isso continua voltando (o mob não se deixa arrastar pelo mapa) |
| **Passeio** | Ponto no círculo, mesmo atrás da parede | Ponto sorteado **dentro do `roam_radius` e alcançável** a partir do spawn; o mob vai pelo caminho |
| **Recuo do ranged** | Empurrão direto para trás | Passo curto pela malha: na parede, desliza ao longo dela e para |
| **Separação do corpo do jogador** | Empurrão direto (podia jogar o mob dentro da parede) | O mesmo passo curto pela malha |
| **Para onde o mob olha** | Para o jogador | Para a direção em que está andando (ao contornar um pilar, ele olha para onde vai). Parado em combate continua virado para o jogador |

### 10.3 A altura (z)

O z que o banco guarda é o do **ator** (centro da cápsula), não o do pé. Exemplo real: o NPC 1 do Tutorial está em z 67, e o chão da malha embaixo dele está em z 4.

1. Na primeira vez que o mob anda pela malha, o servidor mede `pivô = homeZ − chão no spawn` (61 no exemplo; limitado entre 0 e 250).
2. Daí em diante, a cada passo: `z = chão da malha onde ele está + pivô`.
3. Se o spawn está fora da malha, o pivô é 0.

O cliente continua colocando o NPC no chão com o trace dele (`AUmbraNpcCharacter::SetActorLocationOnFloor`); o z do servidor só precisa estar perto do chão certo para o trace escolher o andar certo (ponte, 2º piso). Antes ficava sempre no `homeZ`, então num morro o servidor achava que o mob estava enterrado ou flutuando.

### 10.4 Por que não trava a zone

- Um cálculo de caminho na Detour leva bem menos de 1 ms. No Tutorial, um caminho de 132 m com 8 cantos é calculado uma vez e seguido por 44 s.
- A perseguição recalcula no máximo 3x por segundo por mob, e só se o alvo andou.
- A lista "camada → malha" é lida **antes** de travar os NPCs, e o `InstanceManager` guarda uma cópia das cópias abertas com uma trava própria. Assim a IA nunca espera o combate nem as instâncias (sem risco de deadlock).
- Cada thread tem a sua consulta Detour (3.4).

### 10.5 Desligar

`navmesh.npc_enabled = false` (seção 5) e reiniciar a zone: os mobs voltam ao comportamento antigo; a malha continua carregada para o `nav_query` e para a etapa D (bots).

---

## 11) Vagas: vários mobs em volta do mesmo jogador

Antes, cada mob mirava o ponto de parada **na reta entre ele e o jogador**. Dois mobs vindos do mesmo lado miravam o mesmo ponto e ficavam um dentro do outro (parecia um só). Agora cada mob ganha uma **vaga** própria num anel em volta do jogador. Funciona com ou sem navmesh (sem malha, o mob vai até a vaga em linha reta).

### 11.1 Como as vagas são calculadas (a cada tick, no servidor)

1. **Quem entra:** todo mob em perseguição ou em combate com um alvo. As posições usadas são as do tick anterior (50 ms atrás).
2. **Grupos:** mesma camada + mesmo jogador + mesmo tipo de anel. Corpo a corpo (anel menor que 3 m) e à distância (ranged, anel ≥ 3 m) são grupos separados: o arqueiro não disputa vaga com o guerreiro.
3. **Distância da vaga (anel de ataque):**
   - corpo a corpo: 90% do ponto de parada (`combat_stop_range`, ou o `attack_range`), sem entrar no corpo do jogador. Ex.: parada 150 → vaga a 135 cm;
   - ranged (`combat_stop_range` > 0): 95% do ponto de parada (no limite do alcance);
   - num grupo com alcances diferentes vale o **menor**, para a vaga ficar no alcance de todos.
4. **Quantos cabem:** cada corpo ocupa a sua largura (raio do mob × 2) + 20 cm de folga. Com mob de raio 45 e vaga a 135 cm, cabem **7** no anel de ataque.
5. **Quem fica no anel de ataque:** os mais perto do jogador. Os outros vão para o **anel de espera**, um corpo mais longe (135 + 110 = 245 cm), e há um 3º anel para o que sobrar. Quem espera fica parado na vaga, sem atacar (fora do alcance), e entra quando abre lugar (um mob morre ou desiste).
6. **Ângulo de cada um:** o mob começa no ângulo em que já está em volta do jogador (ninguém atravessa o jogador para trocar de lado). Se dois estão perto demais, os ângulos são afastados meio a meio até caber a largura dos dois.
7. **Mob sozinho:** a vaga é exatamente onde ele já ia (nada muda para ele).

### 11.2 O que o mob faz com a vaga

| Estado | Comportamento |
|---|---|
| Perseguição | Vai até a **vaga** (pela malha), não até o jogador |
| Combate, fora da vaga (mais de 25 cm dela) | Anda até a vaga na velocidade normal, **virado para o jogador**, e continua atacando enquanto está no alcance |
| Combate, na vaga | Parado, atacando (como antes) |
| Ranged recuando (kite) | O recuo tem prioridade; depois ajusta na vaga |

**Rede de segurança:** se mesmo assim dois mobs em perseguição/combate se encostarem (cruzando o caminho um do outro), cada um sai metade da sobreposição, deslizando pela malha.

### 11.3 QA no PIE (2 jogadores)

| # | Ação | Resultado esperado |
|---|---|---|
| 1 | Puxar 2 mobs corpo a corpo que estavam juntos | Os dois param em lados diferentes do jogador (afastados pelo menos a largura de um corpo), nunca um dentro do outro |
| 2 | Puxar 3–4 mobs e ficar parado | Ficam espalhados em volta, como um semicírculo/círculo |
| 3 | Andar devagar em círculo com 3 mobs em combate | Eles acompanham, cada um na sua posição, sem trocar de lugar entre si |
| 4 | Puxar 8 ou mais mobs | Até 7 atacam encostados; os outros esperam um pouco mais longe e entram quando um morre |
| 5 | 1 mob corpo a corpo + 1 ranged no mesmo jogador | O ranged fica no anel dele (longe); o corpo a corpo fica perto, sem disputar vaga |
| 6 | 2 jogadores, 2 mobs cada | As vagas são por jogador: os mobs de um não empurram as vagas do outro (só a rede de segurança, se encostarem) |

### 11.4 Testes automáticos

| Teste | Confere |
|---|---|
| `MobSlots.SingleMobKeepsItsAngle` | Mob sozinho: vaga na mesma direção em que já estava |
| `MobSlots.TwoMobsFromTheSameSideGetSeparated` | 2 mobs vindos do mesmo ponto: vagas a ≥ 90 cm uma da outra |
| `MobSlots.CrowdOverflowsToWaitingRingAndNobodyOverlaps` | 12 mobs: parte no anel de ataque, resto esperando; nenhum par de vagas se sobrepõe; o mais perto fica no anel de ataque |
| `MobSlots.GroupsByLayerTargetAndRangedRing` | Ranged em anel próprio; outra camada ou alvo sumido = sem vaga |

### 11.5 Troubleshooting

| Sintoma | Causa | Ação |
|---|---|---|
| Mobs ainda empilhados | Zone sem o `zone_server.exe` novo | Parar as zones, recompilar (`cmake --build . --config Release --target zone_server`) e subir de novo |
| Mob "dança" em volta do jogador | Jogador girando rápido em cima do anel (as vagas seguem o ângulo de cada mob) | Normal em movimento; parado, eles assentam. Se tremer parado, mandar o log |
| Mob fica longe sem atacar | Está no anel de espera (o de ataque lotou) | Normal: entra quando abrir vaga |

---

## 12) Deslocamento forçado de bots e mobs (knockback, puxão, investida, salto, dash)

Antes, as habilidades que empurram ou deslocam calculavam a chegada **em linha reta**. O jogador de verdade parava na parede porque o **cliente** varre a cápsula (opcode 123 mode 1). O bot da arena (jogador virtual, sem cliente) e o mob ficavam onde o servidor mandou e **atravessavam paredes e pilares**.

### 12.1 O que o C++ já faz (não precisa de Graph nem de Manager)

- `NavMeshService::clampStraightMove`: um raycast na malha da camada que **para na primeira borda** (parede, pilar ou buraco), 10 cm antes dela. Ele não desliza ao longo da parede, igual à varredura do cliente. O `z` segue o chão no ponto final.
- `CombatCoreEngine::clampDisplacementToNav` / `clampPlayerDisplacement`: aplicados antes do 147 e do teleporte, para que o deslize que os outros clientes veem também pare na parede.

| Deslocamento | Quem é corrigido no servidor |
|---|---|
| `KNOCKBACK` (empurrão; `value_flat` negativo = puxão) | Bot e mob |
| `TELEPORT` blink (`value_flat`) | Bot |
| Skill `LEAP` (o círculo de dano sai do ponto de pouso corrigido) | Bot |
| Skill `DASH` (investida) | Bot |
| Dash de esquiva (opcode 149) | Bot |

- **Jogador real:** não muda nada, porque o cliente continua varrendo.
- **Camada sem `.navgeo`, ou ator fora da malha (mais de 60 cm dela):** fica o destino antigo, igual ao §3.5.
- A malha de cada camada vem do mesmo resolver dos mobs (§10.1, cópia de arena incluída), com um cache de 1 s.

### 12.2 O que você precisa fazer

Nada no Editor nem no Manager. Só garantir que o mapa da arena tem o `.navgeo` exportado (§2) e subir a zone com o `zone_server.exe` novo.

### 12.3 QA no PIE (2 jogadores + bots na arena)

| # | Ação | Resultado esperado |
|---|---|---|
| 1 | Empurrar (knockback) um bot encostado num pilar, na direção do pilar | O bot desliza só até o pilar e para; não aparece do outro lado |
| 2 | Puxar (Arremesso de Corrente) um bot com um pilar entre vocês | Ele vem até o pilar e para atrás dele |
| 3 | Deixar o bot usar investida/salto/dash perto da parede da arena | Para na parede; nunca sai do ringue |
| 4 | O jogador 2 empurra o jogador 1 contra a parede | Igual a antes: para na parede (varredura do cliente) |
| 5 | Knockback num mob do mundo, contra uma parede de casa | O mob para na parede |

### 12.4 Testes automáticos

| Teste | Confere |
|---|---|
| `NavMesh.ClampStraightMoveStopsAtRiverBank` | Para na margem sem deslizar; caminho livre chega no destino; partida fora da malha ou level sem malha = false |

### 12.5 Troubleshooting

| Sintoma | Causa | Ação |
|---|---|---|
| Bot ainda atravessa o pilar | Pilar fora da navmesh (não fura a malha) ou arena sem `.navgeo` | Ver a malha no editor (§1.3): o pilar precisa abrir um buraco nela; reexportar (§2) e `reload_navmesh` |
| Bot para antes da parede, longe dela | A malha recua pelo raio do agente (§1.1) | Normal (cerca de 35 cm); se for muito mais, conferir as medidas do agente |
| Só às vezes atravessa | O bot estava a mais de 60 cm da malha (spawn fora dela) e caiu no destino antigo | Conferir no editor se o spawn do bot (Manager) fica dentro da malha verde |
