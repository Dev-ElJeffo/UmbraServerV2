# GUIA — Kit de animações dos quadrúpedes (UE 5.6.1)

O Cão de Ossos, a Carcaça Costurada e o Grimfang ganham animação: idle, andar, trote, ataques, skills, golpe sofrido, morte e surgimento. Sem ABP e sem Graph: o **modo de sequências** do `AUmbraNpcCharacter` toca os clipes que o servidor manda, troca idle → andar → trote pela velocidade e ajusta o ritmo da passada para as patas não escorregarem.

## Objetivo

- Os três quadrúpedes param de deslizar na pose de repouso.
- **Um conjunto de clipes por modelo** (`A_<Nome>_<Clipe>`), todos no mesmo `SK_UmbraQuadruped_Skeleton`.
- Trote com **play rate = velocidade ÷ referência do clipe**, de 0,5 a 2,0.
- One-shot de **surgimento** quando o mob reaparece (respawn) ou entra como add de chefe.
- Protocolo: campo **trailing** no `NpcSpawnNotify` (velocidades de referência + clipe de surgimento) e o bit 1 do `npcRoleFlags` (acabou de surgir). Sem opcode novo; o último continua **162**.

### Por que um conjunto por modelo

Os três modelos dividem o esqueleto, mas o rig foi encaixado em cada malha, então os ângulos de repouso das patas mudam de um para o outro. O UE toca a **rotação local absoluta** do clipe. Um clipe feito no cão e tocado no Grimfang afunda as patas dele uns 13 cm no chão, qualquer que seja o modo de translação.

Por isso o motor é procedural (`tools/blender/umbra_anim_quad.py`) e resolve o IK das patas **no rig de cada modelo**. As amplitudes em cm escalam pela altura da perna (k = 1,00 cão; 1,24 carcaça; 1,73 Grimfang). Cada clipe tem como *Retarget Source* o próprio `SK_<Nome>`, então a pelvis em *Animation Scaled* não reescala nada.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `npc_templates.anim_states_json` → `idle`, `walk.fwd`, `run.fwd` | Manager → NPCs → template → **Animações (JSON)** | loops do modo de sequências (`run.fwd` = trote) |
| `anim_states_json` → `attacks[]`, `hits[]`, `death`, `death_ms` | idem | básico em rodízio, golpe sofrido e morte (corpo some depois de `death_ms`) |
| `anim_states_json` → `walk_speed`, `run_speed` (cm/s) | idem | **novo:** velocidade em que o clipe não escorrega; o cliente troca para o trote acima de (walk+run)/2 e ajusta o play rate |
| `anim_states_json` → `spawn` | idem | **novo:** one-shot ao surgir (respawn/add de chefe) |
| `npc_templates.anim_blueprint_path` | Manager → NPCs → template → "Anim Blueprint" | **vazio** nos quadrúpedes (é o que liga o modo de sequências) |
| `npc_skills.cast_anim_path` | Manager → Mob Skills → skill → animação | clipe da skill no modelo do dono (bote, arremetida, pisão, uivo, sopro) |

Valores do roster (saem do `quad_kit.json` de cada modelo):

| Modelo | Template | `walk_speed` | `run_speed` | Ataques | Skills → clipe |
|--------|----------|--------------|-------------|---------|----------------|
| Cão de Ossos | 505 | 140 | 366 | Bite, Claw | Bote → Pounce |
| Carcaça Costurada | 508 | 169 | 446 | Bite, Maul | Arremetida → Ram; Pisotear → Stomp |
| Grimfang | 510 | 232 | 591 | Bite, Claw, Maul | Bote Selvagem/Caçada em Sequência → Pounce; Uivo do Ossuário/Uivo em Ondas → Howl; Sopro de Ossada/Sopro Giratório → Breath |

SQL (já aplicado no banco de dev):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\seed_dungeon_vael_thorn.sql
```

> O seed só grava `cast_anim_path` quando o roster define um clipe (`IF(VALUES(...) <> '', ...)`), então não apaga animação de skill que você pôs pelo Manager.

---

## 0) Pré-requisitos

1. Rebuild do módulo `UmbraEternumUE` (C++ do `AUmbraNpcCharacter` e do `UmbraGameInstance`).
2. `zone_server` recompilado e **reiniciado** (campo trailing novo no spawn).
3. Seed acima aplicado (ou **Salvar** os templates no Manager → `reload_npcs`).
4. Clipes importados (já feitos; para refazer, ver §4).

**Assets** (42 clipes, 14 por modelo, 30 fps, sem root motion):

| Asset | Path | Observação |
|-------|------|------------|
| Clipes do cão | `/Game/Enemies/BoneHound/Anims/A_BoneHound_<Clipe>` | Retarget Source = `SK_BoneHound` |
| Clipes da carcaça | `/Game/Enemies/StitchedCarcass/Anims/A_StitchedCarcass_<Clipe>` | Retarget Source = `SK_StitchedCarcass` |
| Clipes do Grimfang | `/Game/Enemies/Grimfang/Anims/A_Grimfang_<Clipe>` | Retarget Source = `SK_Grimfang` |
| Esqueleto | `/Game/Enemies/_Shared/SK_UmbraQuadruped_Skeleton` | pelvis *Animation Scaled*, resto *Skeleton* (guia de rig §2.2) |

| Clipe | Duração | Loop | Uso |
|-------|---------|------|-----|
| `Idle` | 2,4 s | sim | respiração, cabeça olhando, cauda |
| `Walk` | 0,73 s | sim | andar em 4 tempos |
| `Trot` | 0,47 s | sim | trote em diagonal (`run.fwd`) |
| `Bite` | 0,8 s | não | mordida (impacto no quadro 11) |
| `Claw` | 0,9 s | não | patada da pata direita (quadro 13) |
| `Maul` | 1,2 s | não | mordida + sacudida (quadros 14 e 24) |
| `Pounce` | 1,0 s | não | bote no lugar (o servidor faz o deslocamento e o arco) |
| `Ram` | 1,0 s | não | arremetida de cabeça baixa |
| `Stomp` | 1,0 s | não | empina e bate as patas da frente (quadro 17) |
| `Howl` | 1,5 s | não | uivo de cabeça erguida |
| `Breath` | 1,2 s | não | sopro com a boca aberta |
| `Hit` | 0,4 s | não | recua o tronco |
| `Death` | 1,5 s | não | cede as patas, tomba de lado e fica (`death_ms` = 1500) |
| `Spawn` | 1,5 s | não | sai do chão e sacode a cabeça |

---

## 1) Editor — conferir (nada a montar)

Não há WBP nem BP para criar. Só conferir:

1. Abra `/Game/Enemies/Grimfang/Anims/A_Grimfang_Trot` → **Asset Details**:
   - **Retarget Source Asset** = `SK_Grimfang`;
   - **Loop** ligado;
   - **Enable Root Motion** desligado.
2. Na barra do preview, troque **Preview Mesh** para `SK_Grimfang`: as patas tocam o chão e não atravessam.
3. Repita com um clipe da carcaça no `SK_StitchedCarcass`.

> **Não** toque um clipe de um modelo na malha de outro: as patas não encaixam (ver "Por que um conjunto por modelo").

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Modo de sequências | `UmbraEternumUE/Source/UmbraEternumUE/Actors/UmbraNpcCharacter.cpp` (`UpdateSequenceLocoFallback`) | 3 estados (idle, andar, trote) com histerese; trote acima de (walk+run)/2 ±10%; play rate = velocidade ÷ referência (0,5–2,0); sem referência = 1 e trote a partir de 300 cm/s |
| One-shot | `AUmbraNpcCharacter::PlayNpcAnimFromPath` | toca ataque/skill/golpe/morte com play rate 1 e volta à locomoção no fim |
| Surgimento | `AUmbraNpcCharacter::SetLocomotionTuning` / `PlaySpawnAnimIfAny` | guarda as referências e toca `spawn` só com o bit "acabou de surgir" |
| Leitura do spawn | `UmbraEternumUE/Source/UmbraEternumUE/Core/UmbraGameInstance.cpp` (handler do `NpcSpawnNotify`) | lê o trailing novo; frame antigo = 0/vazio |
| JSON → zone | `src/zone/NpcManager.cpp` (`parseAnimStatesJson`) | `walk_speed`/`run_speed` (0–5000) e `spawn` |
| Quem "surge" | `src/zone/CombatCoreEngine.cpp` (`broadcastNpcSpawnToAll(inst, true)`) | respawn e adds do chefe (`BossController.cpp`); snapshot, troca de camada, reload e hot spawn do Manager **não** tocam `spawn` |
| Skill de NPC | `CombatCoreEngine::resolveNpcSkillCastAnimPath` | usa `npc_skills.cast_anim_path` |

> **Não** adicione lógica no Event Graph. Se algo parecer exigir nó, avise; o caminho é expor no C++.

---

## 3) Protocolo

### `NpcSpawnNotify` (opcode existente) — campos trailing

| Campo | Tipo | Observação |
|-------|------|------------|
| `npcRoleFlags` bit1 (`kNpcRoleFreshSpawn` = 0x02) | `u8` (já existia) | acabou de surgir: o cliente toca `spawn` |
| `walkRefSpeed` | `f32` | **trailing** depois do `npcRoleFlags`; cm/s; frame antigo → 0 |
| `runRefSpeed` | `f32` | **trailing**; cm/s; frame antigo → 0 |
| `spawnAnimPath` | `u16+utf8` (≤255) | **trailing**; frame antigo → vazio |

Servidor: `src/zone/MovementProtocol.hpp` (`NpcSpawnPayload`, `encodeNpcSpawnNotify`, `decodeNpcSpawnNotify`), `NpcManager::toSpawnPayload`.
Cliente: handler do `NpcSpawnNotify` em `UmbraGameInstance.cpp`.
Teste: `tests/test_arena_rules.cpp` (`NpcSpawnProtocol.QuadrupedKitFieldsAreTrailing`).

## 4) Refazer ou criar clipes (Blender → UE)

Os clipes saem de um motor procedural: nada é animado à mão. Para mudar um clipe, edite a função `clip_<nome>` (ou o `gait_cfg` da locomoção) em `tools/blender/umbra_anim_quad.py` e rode, para cada modelo:

```bat
set B="C:\Program Files\Blender Foundation\Blender 5.2\blender.exe"
%B% -b D:\UmbraArt\enemies\bone_hound\bone_hound_rig.blend --python tools\blender\umbra_anim_quad.py -- bake
%B% -b D:\UmbraArt\enemies\_quad_kit\BoneHound\BoneHound_anims.blend --python tools\blender\umbra_anim_quad.py -- qa+sheet+export
```

(troque por `stitched_carcass` / `StitchedCarcass` e `grimfang` / `Grimfang`).

- `bake` grava as actions e o `quad_kit.json`, com as velocidades de referência e o assentamento da morte.
- `qa` checa alcance da perna, patas e malha abaixo do chão e escorregão.
- As folhas de contato ficam em `D:\UmbraArt\enemies\_quad_kit\<Nome>\qa\<Clipe>.png`.

Depois importe no UE:

- com o editor **fechado**: `bash tools/ue/run_ue_headless.sh tools/ue/import_quad_anims.py`;
- ou no **Output Log → Python**: `exec(open('D:/UmbraServerV2/tools/ue/import_quad_anims.py', encoding='utf-8').read())`.

Se a passada mudou, copie as novas `walk_speed`/`run_speed` do `quad_kit.json` para o `QUAD_KIT` do `tools/dungeon/vael_thorn_roster.py`, regere o seed e aplique (ou edite direto no JSON do template no Manager).

Para um **quadrúpede novo**:
1. Rigue-o com o `umbra_enemy_rig.py`.
2. Rode os comandos acima no rig dele (o nome sai do empty `SK_<Nome>`).
3. Importe.
4. Monte o JSON como na tabela de dados.

## 5) Manager — passo a passo

1. Abrir **UmbraManager** → **NPCs** → template **505/508/510**.
2. Em **Animações (JSON)**, conferir `walk_speed`, `run_speed` e `spawn`. Para afinar o ritmo:
   - patas escorregando para trás → aumentar a referência;
   - patas "remando" no lugar → diminuir.
3. **Salvar** (o Manager envia `reload_npcs`).
4. Em **Mob Skills**, a animação das skills 507, 512, 513, 517–519 e 527–529 já aponta para o clipe do modelo.

---

## 6) QA (PIE)

PIE com **Number of Players ≥ 2**, na dungeon do Ossuário.

| Cenário | Esperado |
|---------|----------|
| Cão parado | `Idle` em loop (respira, olha em volta, cauda balança) |
| Cão perseguindo | `Trot`; as patas apoiadas não escorregam (play rate até 2,0) |
| Mob voltando devagar / lento | `Walk`; troca para `Trot` sem piscar |
| Ataque básico | `Bite` / `Claw` / `Maul` em rodízio e volta à locomoção |
| Bote do cão / Bote Selvagem | `Pounce` durante o salto (arco do servidor) |
| Arremetida e Pisotear (carcaça) | `Ram` e `Stomp` |
| Grimfang: uivo, sopro, Caçada em Sequência | `Howl`, `Breath`, `Pounce` |
| Golpe recebido | `Hit` (no máximo 1 a cada 0,4 s) |
| Morte | `Death` tomba de lado sem afundar; corpo some depois de 1,5 s |
| Grimfang fase 2 (adds) | os 3 cães saem do chão com `Spawn` |
| Segundo jogador entra na sala com os cães já vivos | **sem** `Spawn` (snapshot não é "surgimento") |
| Zone antiga (sem o campo novo) | sem crash; ritmo 1 e trote a partir de 300 cm/s |

Logs esperados: nenhum `"[UmbraNpcCharacter] anim nao carregou"` para os caminhos `A_BoneHound_*`, `A_StitchedCarcass_*` ou `A_Grimfang_*`.

## 7) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Quadrúpede desliza parado | `anim_blueprint_path` preenchido, ou seed/`reload_npcs` não aplicado | deixar o "Anim Blueprint" vazio; aplicar o seed e salvar o template |
| `anim nao carregou ... A_Grimfang_Trot` | clipe não importado | rodar `tools/ue/import_quad_anims.py` |
| Patas atravessam o chão em um modelo | clipe de outro modelo no JSON, ou Retarget Source errado | usar `A_<Nome>_*` do próprio modelo; conferir o Retarget Source (§1) |
| Patas escorregam no trote | `run_speed` longe da velocidade real | ajustar `run_speed` no JSON (§5) |
| Nunca troca para o trote | `run.fwd` vazio, ou `run_speed` ≤ `walk_speed` | conferir o JSON |
| `Spawn` toca quando o jogador chega perto | zone antiga sem o bit `kNpcRoleFreshSpawn` | recompilar e reiniciar a `zone_server` |
| Skill sem animação | `npc_skills.cast_anim_path` vazio | Manager → Mob Skills → animação da skill |

## 8) Referência de código

- Blender: `tools/blender/umbra_anim_quad.py` (`QRig.solve`, `_leg_ik`, `gait`, `gait_cfg`, `clip_*`, `stage_*`)
- UE (import): `tools/ue/import_quad_anims.py`
- Servidor: `src/zone/MovementProtocol.hpp` (`NpcSpawnPayload`, `kNpcRoleFreshSpawn`), `src/zone/NpcManager.cpp` (`parseAnimStatesJson`, `toSpawnPayload`), `src/zone/CombatCoreEngine.cpp` (`broadcastNpcSpawnToAll`), `src/zone/BossController.cpp` (adds)
- Cliente: `UmbraEternumUE/Source/UmbraEternumUE/Actors/UmbraNpcCharacter.cpp` (`UpdateSequenceLocoFallback`, `SetLocomotionTuning`, `PlaySpawnAnimIfAny`), `Core/UmbraGameInstance.cpp`
- Dados: `tools/dungeon/vael_thorn_roster.py` (`QUAD_KIT`, `QUAD_SKILL_CLIP`, `quad_anim`), `www/umbra_api/scripts/seed_dungeon_vael_thorn.sql`
- Rig: `docs_main/GUIA_RIG_INIMIGOS_UE561.md`

**Fim do guia.**
