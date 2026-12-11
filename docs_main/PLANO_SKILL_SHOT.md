# Plano — Skill shot (mira de habilidades)

> Status: aprovado em 2026-12-10, implementado nas fases 1–3 na branch `feat/anim-state-machine`.
> Guia de uso (Editor, Manager, SQL, QA): `docs_main/GUIA_SKILL_SHOT_UE561.md`.

## 1. Objetivo

Dar às skills um **modo de mira** configurável no Manager:

- indicador no chão que segue o mouse;
- investidas com seta que acertam quem estiver no caminho;
- áreas ao redor do personagem, com ou sem mira;
- linhas, cones, projéteis que podem errar e saltos;
- telegraph (aviso no chão) das skills de NPC com conjuração.

O servidor continua autoritativo. O cliente manda só a **intenção** (ponto e direção). A forma e o tamanho vêm sempre do banco.

## 2. Como era antes

| Peça | Comportamento |
|---|---|
| Opcode 96 (26 B) | `skillId, targetType, targetId, targetX/Y/Z`. O cliente mandava o alvo selecionado ou a posição do pawn |
| `validateSkillRange` | AREA no ponto ou no caster (`range_max = 0`); ENEMY exige `targetId` |
| `collectAreaEnemies` | esfera 3D, até 10 alvos, sem filtro de camada |
| Efeitos | KNOCKBACK/PULL (147 + teleporte com varredura) e TELEPORT (blink no yaw) |
| Cliente | nenhum indicador nem mira |

## 3. Modos de mira (`aim_mode`)

| Valor | Nome | Indicador no cliente | Resolução no servidor |
|---|---|---|---|
| 0 | TARGET | nenhum | caminho clássico (sem mudança) |
| 1 | GROUND_CIRCLE | anel de alcance + círculo no cursor | círculo de `area_radius` no ponto; o ponto é **limitado** a `range_max` (não rejeita) |
| 2 | SELF_CIRCLE | círculo no personagem | círculo de `area_radius` no caster, na hora do hit |
| 3 | LINE | retângulo/seta a partir do personagem | retângulo `shape_length × shape_width` na direção da mira |
| 4 | DASH | seta, com o personagem indo junto | acerta quem está no retângulo do caminho e desliza o caster (147 `Dash` + teleporte com varredura) |
| 5 | CONE | leque | raio `shape_length`, abertura `shape_angle_deg` |
| 6 | PROJECTILE | seta fina | projétil simulado no tick da zone (`travel_speed`). Para no 1º alvo, ou atravessa com `aim_flags` bit0. Opcode 148 |
| 7 | LEAP | anel de alcance + círculo no cursor | salta até o ponto (147 `Leap`) e aplica o círculo de `area_radius` no pouso |

- **"Área ao redor do personagem, mas mirável":** modo 1 com `range_max` pequeno (ex.: 300).
- **Skills de cura e aliadas:** ficam no caminho clássico, sem modo de mira.

### Colunas novas

**Em `skills`:**

| Coluna | Tipo | Default | Uso |
|---|---|---|---|
| `aim_mode` | TINYINT | 0 | tabela acima |
| `shape_length` | SMALLINT, uu | 0 | 0 = `range_max` (mín. 600) |
| `shape_width` | SMALLINT, uu | 0 | 0 = `area_radius × 2` (mín. 150) |
| `shape_angle_deg` | SMALLINT | 0 | 0 = 90° |
| `travel_speed` | SMALLINT, uu/s | 0 | 0 = 1500 (DASH/LEAP) ou 1800 (PROJECTILE) |
| `aim_flags` | TINYINT | 0 | bit0 = projétil atravessa |
| `projectile_vfx_path` | VARCHAR(255) | NULL | Niagara do projétil em voo |

**Em `npc_skills`:** `aim_mode`, `shape_length`, `shape_width` e `shape_angle_deg`. O NPC usa os modos 1, 2, 3 e 5; os outros caem no TARGET.

A migration preenche `aim_mode` a partir do que já existe, então **nada muda de comportamento** ao rodar:
- AREA com `range_max = 0` vira 2;
- AREA com `range_max > 0` vira 1;
- o resto vira 0.

## 4. Protocolo

| Opcode | Mudança | Compatibilidade |
|---|---|---|
| **96** SkillCastNotify | trailing `aimFlags u8` (bit0 = tem yaw) + `aimYawDeg f32` → 31 B | Frame de 26 B continua válido; sem yaw, o servidor usa o yaw do personagem |
| **97** SkillCastBroadcast | trailing `aimMode u8`, `aimX/Y/Z f32`, `aimYawDeg f32`, `shapeLength u16`, `shapeWidth u16`, `shapeAngleDeg u16`, `areaRadius u16` | Frame antigo dá `aimMode = 0`. O cliente desenha o telegraph quando `castTimeMs > 0` e `aimMode > 0` |
| **147** ActorDisplaced | `kind` ganha `2 = Dash` e `3 = Leap` | o cliente antigo trata como knockback |
| **148** ProjectileEvent (novo) | `[148][event:1]`, em que `event` é 0 = spawn ou 1 = fim (formatos abaixo) | opcode novo; o cliente antigo ignora |

Formato do 148:
- **spawn:** `[projId:4][sourceType:1][sourceId:4][skillId:4][origin xyz f32][yawDeg f32][speed f32][maxDist f32][radius f32][vfxPath str]`
- **fim:** `[projId:4][x y z f32][reason:1]`, com `reason` = 0 acertou, 1 alcance, 2 sumiu

## 5. Servidor

| Arquivo | O que muda |
|---|---|
| `src/services/SkillTypes.hpp` | enum `AimMode`, campos em `SkillData`, getters `effective*()` com clamp |
| `src/services/SkillService.cpp` | carga das colunas por **query separada** (sem mexer nos índices posicionais existentes) |
| `src/zone/SkillShape.hpp` (novo) | geometria pura: círculo, retângulo orientado, cone, cápsula (varredura do projétil), clamp de alcance, yaw |
| `tests/test_skill_shape.cpp` (novo) | testes unitários da geometria |
| `src/zone/MovementProtocol.hpp` | campos trailing dos opcodes 96/97, kinds 2/3 do 147 e opcode 148 |
| `src/zone/CombatCoreEngine.{hpp,cpp}` | ver os detalhes abaixo |

Mudanças no `CombatCoreEngine`:
- `normalizeAimPayload`: trava o ponto e o yaw no início do cast, com clamp de alcance;
- `collectShapeEnemies`: mesmos filtros do `collectAreaEnemies`, mais o filtro de camada;
- `resolveShapedSkill`: modos 1 a 7;
- projéteis: `ActiveProjectile` + `tickProjectiles` dentro do `tickPendingSkillHits`;
- telegraph de NPC: `PendingNpcCast` guarda a mira, e o hit resolve todos os players dentro da forma, o que permite **desviar** saindo do aviso.

Regras:
- O hit só vale para alvos dentro de ±400 uu de altura, para não atravessar andares.
- Cada teste de forma soma o raio do alvo (40 uu).
- O DASH aplica os hits no início do deslize, ainda com o caster na origem. Assim o KNOCKBACK empurra os alvos para a frente.
- O LEAP move o caster primeiro e aplica a área no pouso. Assim o KNOCKBACK empurra a partir do ponto de pouso.
- Uma parede no caminho do DASH/LEAP é varrida no cliente (opcode 123 mode 1), como no knockback. A v1 não recorta os hits na parede.
- Limite de alvos: 10, igual às áreas atuais.

## 6. PHP e Manager

| Arquivo | O que muda |
|---|---|
| `www/umbra_api/scripts/add_skills_aim_shape.sql` (novo) | colunas em `skills` e `npc_skills`, idempotente, com o preenchimento do `aim_mode` |
| `api/admin/skill_admin_helpers.php` | schema das 7 colunas (create, update, list) |
| `api/admin/npc_skill_admin_helpers.php` | schema das 4 colunas |
| `api/skills/get_available_skills.php`, `api/skills/get_player_skills.php`, `helpers/skill_rank_helper.php` (`skill_aim_select_columns`/`skill_aim_json`) | objeto `aim` no JSON que o cliente lê |
| `Models/SkillRow.cs`, `ViewModels/MainViewModel.Skills.cs`, `Views/SkillsEditorView.xaml` | combo "Modo de mira" e campos com `HintAssist` |
| Editor de NPC skills do Manager | mesmas 4 colunas |

## 7. Cliente UE

| Arquivo | O que muda |
|---|---|
| `Data/UmbraSkillDataStructures.h` | `AimMode`, `ShapeLength`, `ShapeWidth`, `ShapeAngleDeg`, `TravelSpeed`, `AimFlags`, `ProjectileVfxPath` |
| `Actors/UmbraSkillIndicatorActor.{h,cpp}` (novo) | decals (círculo, retângulo, cone e anel de alcance) com material dinâmico; usado na mira e no telegraph |
| `Actors/UmbraSkillProjectileActor.{h,cpp}` (novo) | visual do projétil (Niagara) que anda em linha reta até o 148 de fim ou o alcance |
| `Components/UmbraSkillTargetingComponent.{h,cpp}` (novo) | ver os detalhes abaixo |
| `Core/UmbraSkillbarInputProcessor.{h,cpp}` | mouse (LMB confirma, RMB cancela), Esc cancela, KeyUp do modo "segurar e soltar" |
| `Core/UmbraGameInstance.{h,cpp}` | ver os detalhes abaixo |
| `Core/UmbraGameInstanceClientSettings.cpp` | o modo de conjuração (`SkillCastMode`) persiste junto das outras configurações |
| `UmbraEternumUEPlayerController.{h,cpp}` | cria o componente de mira em C++ |
| `Network/NetMovementClient.cpp` | forward do opcode 148 |

Componente de mira (`UUmbraSkillTargetingComponent`):
- estado de mira, com raycast do cursor no chão e clamp de alcance;
- modos de conjuração: Normal (clique), Rápido com indicador (segura e solta) e Rápido (lança no cursor);
- telegraphs vindos do 97.

Mudanças no `UmbraGameInstance`:
- parse do objeto `aim`;
- `UseSkillFromSlot` entra em mira;
- `UseSkillAimed` e os campos trailing no 96;
- parse do trailing do 97 → telegraph;
- handler do 148;
- arco do LEAP no deslize local.

Materiais (o usuário cria no Editor, receita no guia):
- `/Game/UI/SkillIndicators/M_Umbra_AimCircle`
- `/Game/UI/SkillIndicators/M_Umbra_AimRect`
- `/Game/UI/SkillIndicators/M_Umbra_AimCone`
- `/Game/UI/SkillIndicators/M_Umbra_AimRange`

## 8. Fases

| Fase | Conteúdo |
|---|---|
| 1 | SQL, carga, geometria e testes, protocolo 96/97/147, modos 1 a 5 no servidor, PHP e Manager |
| 2 | Cliente: dados, indicador, mira, input, modos de conjuração, tooltip, guia |
| 3 | Projétil (modo 6 + opcode 148), salto (modo 7), telegraph de NPC (modos 1/2/3/5 no `npc_skills` + trailing do 97) |

## 9. Fora do escopo (futuro)

- Recortar os hits do DASH na parede (exige colisão no servidor).
- Projétil de NPC.
- Dano progressivo ao longo da investida.
- Indicador de cor por time em PvP de facção.
