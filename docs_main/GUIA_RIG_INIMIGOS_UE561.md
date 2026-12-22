# GUIA — Rig base de inimigos humanoides e quadrúpedes (UE 5.6.1)

Este guia mostra como transformar o modelo gerado de um inimigo numa malha esquelética pronta para o UE. O script `tools/blender/umbra_enemy_rig.py` faz o trabalho pesado: escala, esqueleto, pesos, poses de QA e FBX. No UE, o C++ já toca as animações que o Manager indica (`anim_states_json`), então **não há Graph**.

## Objetivo

- **Humanoides** usam o esqueleto do **Manequim UE5** (`SK_Mannequin`), então reaproveitam as animações e o retarget que as classes já têm.
- **Quadrúpedes** usam o esqueleto próprio **`SK_UmbraQuadruped`**, um só para todos: o cão, a carcaça e o Grimfang. A hierarquia é fixa e só mudam as proporções, então uma animação feita para um serve aos outros.
- Não muda nada no protocolo nem no servidor.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `npc_templates.skeletal_mesh_path` | Manager → **NPCs e mundo** → template → "Malha" | `/Game/Enemies/<Nome>/SK_<Nome>.SK_<Nome>` |
| `npc_templates.anim_blueprint_path` | idem → "Anim Blueprint" | humanoide: `ABP_PlayerHumanoid`; quadrúpede: **vazio** (seção 3.3) |
| `npc_templates.anim_states_json` | idem → "Animações (JSON)" | `idle`, `walk`, `run`, `attacks`, `hits`, `death`, `death_ms`, `skill`, `cast` |
| `npc_templates.mesh_scale` | idem → "Escala" | Ajuste fino. O rig já sai na altura da ficha, então deixe 1.0 sempre que possível |

---

## 0) Pré-requisitos

1. Blender **5.2** (`C:\Program Files\Blender Foundation\Blender 5.2\blender.exe`).
2. O modelo de origem em `D:\UmbraArt\enemies\<chave>\src\<chave>.blend` (ou `.glb`/`.fbx`), em **A-pose**, de frente para **−Y**, com o corpo numa malha e cada arma como objeto separado (seção 1.2).
3. As chaves, as alturas e as armas ficam em `ENEMIES`, no topo do script. A ficha de cada criatura está em `docs_main/DUNGEON_VAEL_THORN_CRIATURAS.md`.

**Escala:** com `keep_scale: True`, o tamanho do modelo de origem é mantido. Os modelos do Ossuário foram dimensionados na cena do usuário (`dungeon.blend`), ao lado de um personagem de referência de ~1,78 m. A coluna "Altura" é a altura total medida nessa cena. Sem `keep_scale`, o script escala pela altura (humanoide) ou pela cernelha (quadrúpede).

| Chave | Nome | Tipo | Altura (m) | Método | Escala do Manequim | Armas |
|-------|------|------|-----------|--------|--------------------|-------|
| `sentinel` | Sentinel | humanoide | 1.96 | scale | 1.0855 | Weapon (D), Shield (E) |
| `archer` | BoneArcher | humanoide | 1.87 | scale | 1.0357 | Bow (E) |
| `acolyte` | Acolyte | humanoide | 1.83 | fit | 1.0 | Censer (D) |
| `ghoul` | Ghoul | humanoide | 1.67 | scale | 0.9249 | — |
| `bone_hound` | BoneHound | quadrúpede | 1.47 | — | — | — |
| `fallen_knight` | FallenKnight | humanoide | 2.07 | scale | 1.1464 | Greatsword (D) |
| `bone_weaver` | BoneWeaver | humanoide | 1.82 | fit | 1.0 | Staff (D) |
| `stitched_carcass` | StitchedCarcass | quadrúpede | 1.98 | — | — | — |
| `mordrek` | Mordrek | humanoide | 2.33 | scale | 1.2904 | Axe (D) |
| `grimfang` | Grimfang | quadrúpede | 2.44 | — | — | — |
| `vael_thorn` | VaelThorn | humanoide | 2.95 | scale (o `fit` falhou) | 1.6338 | Staff (D) |

Os dois métodos de humanoide:
- **`fit`** encaixa o esqueleto por marcos anatômicos. Serve para corpos de proporção humana.
- **`scale`** escala o Manequim inteiro e transfere os pesos. Serve para esqueletos magros, curvados ou com armadura volumosa. A "Escala do Manequim" sai no relatório do `rig` e entra no ajuste das armas (seção 2.3).

Se o `fit` falhar, o script cai sozinho para o `scale` e avisa no relatório.

---

## 1) Rodar o script

### 1.1 Comandos

Abra um terminal na raiz do repositório:

```bat
set BL="C:\Program Files\Blender Foundation\Blender 5.2\blender.exe"
%BL% -b --python tools\blender\umbra_enemy_rig.py -- sentinel rig
%BL% -b D:\UmbraArt\enemies\sentinel\sentinel_rig.blend --python tools\blender\umbra_enemy_rig.py -- sentinel qa
%BL% -b D:\UmbraArt\enemies\sentinel\sentinel_rig.blend --python tools\blender\umbra_enemy_rig.py -- sentinel export
%BL% -b D:\UmbraArt\enemies\sentinel\sentinel_rig.blend --python tools\blender\umbra_enemy_rig.py -- sentinel textures
```

Sem `--src`, o `rig` usa o primeiro modelo da pasta `src\`.

| Etapa | O que faz | Saída |
|-------|-----------|-------|
| `rig` | Importa e junta o corpo, separa as armas, aplica transformações, escala (ou mantém), põe os pés em Z = 0, monta o esqueleto, calcula os pesos, **preenche vértices sem peso** com os do vizinho e põe as armas no referencial da pegada | `<chave>_rig.blend` |
| `qa` | Poses de teste em PNG (só o corpo, sem o Manequim de referência) e a contagem de vértices sem peso | `qa\*.png` |
| `export` | A esquelética e as armas | `export\SK_<Nome>.fbx`, `export\SM_<Nome>_<Peça>.fbx` |
| `textures` | Do material do corpo (padrão glTF): cor, ORM (R = 1, G = rugosidade, B = metal) e normal (OpenGL) | `export\textures\T_<Nome>_BC/ORM/N.png` |

Para checar a instalação sem modelo, rode `%BL% -b --python tools\blender\umbra_enemy_rig.py -- _test`. Ele monta um cão de teste e um Manequim e roda as etapas.

### 1.2 Armas e escudos

Cada arma é um objeto separado na origem (no Ossuário: `<chave>_weapon` e `<chave>_shield`). Em `props`, diga a peça, a mão e onde fica a pegada:

```python
"sentinel": {..., "props": {
    "sentinel_weapon": {"part": "Weapon", "hand": "R", "grip": 0.75, "head": "down"},
    "sentinel_shield": {"part": "Shield", "hand": "L", "shield": True}}},
```

- `grip`: altura da pegada, de 0 (base) a 1 (topo) da arma em pé na cena.
- `head`: para onde fica a cabeça da arma (`up` ou `down`) em relação à pegada.
- `shield`: escudo; pivô no centro das costas.

A peça sai no **referencial da pegada**, a mesma convenção das armas dos jogadores: pivô na pegada, +X do cabo para a cabeça, fio para +Y. No escudo, o topo fica em +X e a face externa em −Z. Peça que não estiver em `props` é juntada ao corpo.

### 1.3 Conferir o QA

Abra os PNG em `D:\UmbraArt\enemies\<chave>\qa\`:

| Pose | Quadrúpede | Humanoide |
|------|-----------|-----------|
| passo | patas alternadas, joelho e cotovelo dobrando para o lado certo | coxa à frente, joelho dobrando, joelheiras e tiras acompanhando |
| cabeça / braços | pescoço e cabeça viram, mandíbula abre | braços abrem, antebraço dobra |
| cauda / tronco | cauda curva sem rasgar | tronco inclina, cabeça vira |
| bote | coluna arqueia, patas da frente esticam | — |

No log, **`sem_peso: 0`** é o esperado.

---

## 2) Importar no UE

### 2.1 Por script (recomendado)

Com o editor aberto, no **Output Log** em modo **Python**, em lotes de 2–3 chaves (texturas 4K estouram a VRAM):

```python
UMBRA_ENEMY_KEYS = ['bone_hound', 'sentinel']
exec(open('D:/UmbraServerV2/tools/ue/import_enemies.py', encoding='utf-8').read())
```

Ele importa as texturas e cria `MI_<Nome>` (pai `M_Umbra_PBR_Master`). Também importa a esquelética e as armas e aplica a MI em tudo. O resultado vai para `/Game/Enemies/<Nome>/`.
- **Humanoide** usa o `SK_Mannequin`.
- **O primeiro quadrúpede** cria `/Game/Enemies/_Shared/SK_UmbraQuadruped_Skeleton`, e os outros reusam esse esqueleto. Importe o `bone_hound` primeiro.

O aviso *"poses de vinculação inválidas ... revinculado com a pose de tempo zero"* é esperado: o UE usa a pose de repouso, que é a correta.

### 2.2 Retarget do quadrúpede (uma vez)

Abra `SK_UmbraQuadruped_Skeleton` → **Retarget Options**. Deixe **pelvis** em *Animation Scaled* e os outros ossos em *Skeleton*. Assim um clipe feito no cão serve à carcaça e ao Grimfang.

### 2.3 Armas na mão (ajuste já calculado)

O cliente prende as armas de NPC nos sockets genéricos `HandGrip_R`/`HandGrip_L` do esqueleto do Manequim. Eles estão **calibrados para as armas antigas dos guardas**:
- `HandGrip_R` fica a ~1 m da mão, com escala 1,125;
- `HandGrip_L` tem escala 0,25.

Não mexa neles, senão os Guardas Charles e Rick quebram. O `vael_thorn_roster.py` grava em `right/left_hand_rel_*` o ajuste que leva a arma ao referencial dos sockets das classes. Na escala, ele divide pela escala do Manequim da criatura, para a arma manter o tamanho da cena.

| Pegada | Socket de referência | Usada em |
|--------|----------------------|----------|
| `blade` | `HandGrip_R_Templar` | espada, montante, machado, turíbulo |
| `staff` | `HandGrip_R_Templar` + 90° de pitch (em pé) | cajados |
| `shield` | `HandGrip_L_Templar` | escudo |
| `bow` | `HandGrip_L_Assassin` + 90° de pitch (em pé) | arco |

Ajuste fino depois de ver as animações: Manager → template → **Mão direita/esquerda** (posição, rotação, escala). O número da escala deve continuar como **escala base ÷ escala do Manequim** (ex.: Vael Thorn 0,8889 ÷ 1,6338 = 0,5441).

---

## 3) Animações

### 3.1 Humanoides

Usam as animações do Manequim e das classes. As chaves que a zone lê do `anim_states_json` (`NpcManager.cpp`) são estas:

```json
{
  "idle": "/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle",
  "walk": {"fwd": "/Game/.../Walk_Fwd.Walk_Fwd", "bwd": "...", "left": "...", "right": "..."},
  "run": {"fwd": "/Game/.../Run_Fwd.Run_Fwd"},
  "attacks": ["/Game/.../Attack_A.Attack_A", "/Game/.../Attack_B.Attack_B"],
  "hits": ["/Game/.../HitReact.HitReact"],
  "death": "/Game/.../Death.Death",
  "death_ms": 1500,
  "skill": "/Game/.../Skill.Skill",
  "cast": ["/Game/.../Cast_Loop.Cast_Loop"]
}
```

Com o `ABP_PlayerHumanoid`, o `UUmbraNpcAnimInstance` também aceita as chaves extras do humanoide: `combat_idle`, `stun`, `knockback`, `pulled`, `rooted`, `interrupted`, `hit_heavy` e `dodge_*`.

### 3.2 Kit do quadrúpede (feito uma vez, no `SK_UmbraQuadruped_Skeleton`)

Faça as animações no Blender, sobre o `bone_hound_rig.blend`, a 30 fps, e exporte cada ação como `A_Quad_<Nome>`. Por compartilharem o esqueleto, elas servem também à Carcaça e ao Grimfang.

| Clipe | Chave no JSON | Duração | Observação |
|-------|---------------|---------|------------|
| `A_Quad_Idle` | `idle` | 2–3 s, loop | respiração, cauda balançando |
| `A_Quad_Walk` | `walk.fwd` | 1 s, loop | passo cruzado (diagonal) |
| `A_Quad_Trot` | `run.fwd` | 0,6 s, loop | trote; o galope fica para depois |
| `A_Quad_Bite` | `attacks[0]` | 0,8 s | mordida curta |
| `A_Quad_Claw` | `attacks[1]` | 0,9 s | patada com a pata direita |
| `A_Quad_Maul` | `attacks[2]` | 1,2 s | sacudida com a cabeça (golpe pesado) |
| `A_Quad_Pounce` | `skill` (cão: `vt_hound_pounce`) | 1,0 s | bote: agacha e salta para a frente **no lugar** (sem root motion) |
| `A_Quad_Howl` | `cast[0]` (Grimfang) | 1,5 s | cabeça para cima, mandíbula aberta |
| `A_Quad_Hit` | `hits[0]` | 0,4 s | recua o tronco |
| `A_Quad_Death` | `death` | 1,5 s | cai de lado e fica parado; `death_ms` = 1500 |
| `A_Quad_Spawn` | — | 1,5 s | sai do chão; para o surgimento de adds (E6) |

Regras:
- **Sem root motion.** Quem move o bicho é o servidor; a animação só anda no lugar.
- O pé no chão fica em Z = 0; a pelvis não afunda.
- O `jaw` só abre (rotação em X); não escale ossos.

### 3.3 Quadrúpede sem Anim Blueprint

Não crie ABP para o quadrúpede. Deixe **"Anim Blueprint" vazio** no Manager. Sem ABP, o `AUmbraNpcCharacter` entra no modo de sequências:
- alterna `idle` e `walk.fwd`/`run.fwd` pela velocidade (`UpdateSequenceLocoFallback`);
- toca `attacks`, `hits`, `skill`, `cast` e `death` como one-shot e volta ao loop.

Assim, os três quadrúpedes funcionam só com o JSON, sem Graph. Um ABP próprio (com blend e mira da cabeça) fica para a E7, se o modo de sequências não bastar.

---

## 4) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| `UUmbraNpcAnimInstance` | `UmbraEternumUE/Source/UmbraEternumUE/Animation/UmbraNpcAnimInstance.cpp` | Humanoide (com ABP): escolhe idle, andar ou correr pela velocidade; toca ataque, golpe sofrido, morte, stun e knockback como montage no `DefaultSlot` |
| Modo de sequências | `UmbraEternumUE/Source/UmbraEternumUE/Actors/UmbraNpcCharacter.cpp` (`UpdateSequenceLocoFallback`) | Quadrúpede (sem ABP): alterna idle/andar e toca os one-shots direto na malha |
| Leitura do JSON | `src/zone/NpcManager.cpp` | A zone lê o `anim_states_json` do template e manda os caminhos ao cliente no spawn do NPC |
| `AUmbraNpcCharacter` | `UmbraEternumUE/Source/UmbraEternumUE/Actors/UmbraNpcCharacter.cpp` | Carrega a malha, o ABP (se houver) e a escala do template, pelos soft paths do Manager |

> **Não** adicione lógica no Event Graph. Se alguma animação parecer exigir nó, avise; o caminho é expor no C++.

---

## 5) QA

| Cenário | Esperado |
|---------|----------|
| Preview da malha humanoide com `MM_Idle` | Anima sem rasgar os ombros nem os quadris |
| `A_Quad_Walk` na Carcaça e no Grimfang (o clipe foi feito no cão) | Anda sem deformar; as patas tocam o chão (retarget por esqueleto) |
| PIE: mob quadrúpede persegue e ataca | Troca idle → trote → ataque; morte toca e o corpo some depois do `death_ms` |
| PIE com 2 players | Os dois veem a mesma animação e a mesma posição |

## 6) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| `fit falhou, usando scale` no relatório | O corpo não tem proporção humana (curvado, armadura grande) | Normal. Se o resultado ficou ruim, troque `method` para `scale` no `ENEMIES` |
| Joelheira, tira ou adereço parado quando o corpo se move | Vértices sem peso (ilha solta longe dos ossos) | O `rig` já preenche (log `pesos: N vértice(s) herdaram do vizinho`); se ainda acontecer, separe a peça em `props` |
| Arma longe da mão, ou do tamanho errado | Ajuste `*_hand_rel_*` zerado ou escala sem dividir pela escala do Manequim | Rodar o `vael_thorn_roster.py` e aplicar o seed (seção 2.3) |
| Arma cruzando o corpo na pose A | Normal: a pose A não é a de combate | Conferir no PIE com as animações antes de ajustar |
| Manequim liso aparece junto no QA | QA antigo (antes de esconder o `REF_*`) | Rodar `qa` de novo |
| Malha deitada ou de costas no UE | Origem não estava de frente para −Y, ou foi importada sem **Convert Scene** | Gire a origem no Blender e rode `rig` de novo; importe com **Convert Scene** |
| "Skeleton hierarchy mismatch" no 2º quadrúpede | FBX não veio da etapa `export` ou o esqueleto foi editado à mão | Rode `export` de novo; não renomeie ossos |
| Pata "rasga" no QA | A malha de origem tem ilhas soltas nas juntas | Junte (weld) as ilhas no arquivo de origem |
| Mob grande demais ou pequeno demais | Modelo de origem fora de escala (com `keep_scale`), ou `height` errado (sem) | Corrija a escala na cena de origem, ou o `height`, e rode `rig` de novo (não compense com `mesh_scale`) |

## 7) Referência de código

- Blender: `tools/blender/umbra_enemy_rig.py` (`ENEMIES`, `QUAD_BONES`, `stage_rig`, `fill_unweighted`, `orient_prop`, `stage_qa`, `stage_export`, `stage_textures`) e `tools/blender/` (biblioteca de export usada pelas classes).
- UE: `tools/ue/import_enemies.py` (texturas, MI, esquelética, armas).
- Banco: `tools/dungeon/vael_thorn_roster.py` (`MODELS`, `HAND_FRAMES`, `visual`) → `www/umbra_api/scripts/seed_dungeon_vael_thorn.sql`.
- Fichas de aparência: `docs_main/DUNGEON_VAEL_THORN_CRIATURAS.md`.
- Cliente: `UmbraEternumUE/Source/UmbraEternumUE/Animation/UmbraNpcAnimInstance.cpp`.
- Plano da dungeon: `docs_main/PLANO_DUNGEON_VAEL_THORN_UE561.md`.

**Fim do guia.**
