# GUIA — Skills no combate action (A9) (UE 5.6.1)

As skills passam a mirar pela cruz. Os golpes de alvo único viram forma (cone, linha, círculo ou projétil) com um **máximo de alvos**. O básico à distância (DarkMage e Alchemist) vira projétil. O teleporte vai para onde a câmera aponta. Skills de aliado vão no aliado da cruz ou em você mesmo. Tudo isso é dado do Manager mais código C++: **não precisa de Blueprint**.

## Objetivo

- **Skill de alvo único em forma.** Ela acerta quem estiver na forma, até **Máx. alvos** (o mais perto da origem primeiro). Com 0, o limite é 10, como antes.
- **Básico à distância como projétil.** Se a skill básica da classe tiver `aim_mode = 6`, o LMB dispara um projétil pelo opcode **148**. O projétil para no primeiro alvo e usa o dano, o crítico e a guarda do básico. O corpo a corpo continua por cápsula.
- **Teleporte (efeito `TELEPORT`) na câmera de ação.** O personagem vai na direção da câmera, não na direção do corpo.
- **Skill de aliado na câmera de ação.** Vai no aliado mais perto da cruz (player não hostil, vivo, com linha de visão e dentro do alcance). Sem ninguém na cruz, vai em você.
- **Opcodes:** nenhum opcode novo.
  - **96** (SkillCast) já tinha o trailing `[aimFlags u8][aimYawDeg f32]`. Agora o cliente também o manda nas skills de teleporte.
  - **148** (projétil) é reaproveitado para o básico.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `skills.max_targets` | Manager → Skills → mira → "Máx. alvos (0 = 10)" | Teto de alvos da forma e do projétil que atravessa (1 = alvo único) |
| `skills.aim_mode` / `shape_*` / `travel_speed` | Manager → Skills → mira | Forma da skill. Na skill **básica** da classe, `aim_mode = 6` liga o básico em projétil |
| `skills.projectile_vfx_path` | Manager → Skills → "VFX do projétil" | Niagara do projétil. **Vazio = usa o `vfx_path` (rastro) da skill**, para o projétil não sair invisível |

SQL (já rodados em 2026-12-24; rodar de novo não muda nada):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_skill_max_targets.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\set_action_a9_skills.sql
```

Tabela aplicada pelo `set_action_a9_skills.sql`:

| Skill | Modo | Forma | Máx. alvos |
|-------|------|-------|------------|
| 93 (básico DarkMage) | projétil | 1100 × 100, 2200 cm/s | — |
| 94 (básico Alchemist) | projétil | 800 × 100, 2000 cm/s | — |
| 1 | cone | 320 cm, 70° | 1 |
| 55 | projétil | 800 × 120, 2200 cm/s | — |
| 17 | projétil | 1500 × 100, 2400 cm/s | — |
| 20 | projétil | 1200 × 100, 2200 cm/s | — |
| 24 | projétil | 1000 × 120, 2000 cm/s | — |
| 26 | círculo no chão | raio 250 | 3 |
| 28 | círculo no chão | raio 250 | 1 |
| 79, 81 | cone | 290 cm, 60° | 1 |
| 86 | cone | 290 cm, 45° | 1 |
| 90 | investida | 600 × 120, 2400 cm/s | 1 |
| 31 | cone | 310 cm, 70° | 1 |
| 42 | linha | 400 × 150 | 1 |

---

## 0) Pré-requisitos

1. Rebuild do módulo `UmbraEternumUE` (Live Coding ou rebuild do editor).
2. SQL acima aplicado (já está).
3. PHP sincronizado com o WAMP (já está: `skill_admin_helpers.php`).
4. `zone_server` recompilado (já está) e **reiniciado**.
5. Manager recompilado (já está; para o `dist/`, rodar `package_umbra_manager.bat`).

Nenhum asset novo.

---

## 1) Editor

Nada a montar. Opcional:

1. **Manager → Skills → Ataque Básico** da DarkMage (93) e da Alchemist (94).
2. Em **"VFX do projétil"**, pôr um Niagara próprio de projétil. Exemplos:
   - DarkMage: `/Game/VFX/DarkMage/NS_DMage_ShadowChain_Proj.NS_DMage_ShadowChain_Proj`;
   - Alchemist: `/Game/VFX/Alchemist/NS_Alch_Acid_Bolt.NS_Alch_Acid_Bolt`.

   Sem isso, o projétil usa o rastro da skill (`NS_DMage_Basic_Trail` / `NS_Alch_Acid_Trail`).
3. O mesmo vale para as skills 17, 20, 24 e 55, que também estão sem `projectile_vfx_path`.

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Teto de alvos | `src/zone/CombatCoreEngine.cpp` (`resolveShapedSkill`, `tickProjectiles`) | `SkillData::effectiveMaxTargets(10)` corta os candidatos já ordenados pela distância |
| Carga | `src/services/SkillService.cpp` (`loadTargetCapColumn`) | `SHOW COLUMNS LIKE 'max_targets'`, com clamp de 0 a 50 |
| Básico projétil | `CombatCoreEngine.cpp` (`spawnBasicProjectile`) | `resolveActionBasicHit` desvia para o 148. O impacto chama `applyBasicHitToTarget` (guarda, crítico, costas) |
| VFX de fallback | `CombatCoreEngine.cpp` (spawn do 148) | Sem `projectile_vfx_path`, manda o `vfx_path` |
| Teleporte mirado | `CombatCoreEngine.cpp` (`CastAimGuard`) | O yaw da mira do 96 vale para o `TELEPORT` |
| Aliado da cruz | `Components/UmbraPlayerSelectionComponent.cpp` (`FindCrosshairAllyPlayerId`) | Escolhe o aliado mais perto da cruz |
| Envio | `Core/UmbraGameInstance.cpp` | Skill ALLY no action vai com `TargetType = 1` (o aliado ou você). Skill com `TELEPORT` manda o yaw da câmera |

## 4) Protocolo

Sem mudança de formato.

| Opcode | O que muda |
|--------|------------|
| **96** | O cliente passa a mandar `[aimFlags=1][aimYawDeg]` também nas skills com `TELEPORT` na câmera de ação. Frame sem trailing = yaw do corpo |
| **148** | O spawn sai também do básico. `vfxPath` vazio no banco = rastro da skill |

## 5) Manager — passo a passo

1. **UmbraManager → Skills**, escolher a skill.
2. No bloco de mira, ajustar **Modo**, **Comprimento**, **Largura**, **Ângulo**, **Velocidade** e **Máx. alvos (0 = 10)**.
3. **Salvar** (o Manager manda o reload das skills para a zone).

---

## 6) QA (PIE)

PIE com **Number of Players ≥ 2** e a câmera de ação ligada (V).

| Cenário | Esperado |
|---------|----------|
| DarkMage LMB na direção de um mob | Projétil sai na direção da cruz, para no primeiro alvo, o número de dano aparece |
| LMB da DarkMage para o céu | Projétil some no alcance, sem dano |
| Skill 1 (cone, 1 alvo) em 3 mobs juntos | Só o mais perto leva dano |
| Skill 26 (círculo, 3 alvos) em 5 mobs | No máximo 3 levam dano |
| Teleporte com a câmera virada de lado | O personagem vai para onde a câmera olha |
| Cura de aliado com o aliado na cruz | O aliado é curado |
| Cura de aliado com ninguém na cruz | Você é curado |
| Player B vê o player A | Projéteis e teleporte iguais nos dois |

Logs esperados:
- na zone: `"básico da classe 3 = projétil (alcance 1100, largura 100, 2200 cm/s)"`;
- no UE: `"[UmbraGameInstance] A9: skill %d de aliado -> ..."`.

## 7) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Projétil do básico invisível | Sem `projectile_vfx_path` e sem `vfx_path` | Preencher "VFX do projétil" no Manager |
| Básico à distância continua instantâneo | Zone antiga ou o básico sem `aim_mode = 6` | Reiniciar a zone e conferir a skill 93/94 |
| Skill de 1 alvo pega vários | `max_targets = 0` | Manager → "Máx. alvos" = 1 |
| Teleporte vai para a frente do corpo | Câmera clássica (sem a cruz) | Comportamento esperado fora do action |

## 8) Referência de código

- Servidor:
  - `src/zone/CombatCoreEngine.cpp`: `spawnBasicProjectile`, `tickProjectiles`, `resolveShapedSkill`, `processSkillCast`;
  - `src/services/SkillTypes.hpp`: `effectiveMaxTargets`.
- Cliente:
  - `Core/UmbraGameInstance.cpp`: resolução do alvo e `SendSkillCastNotifyViaWebSocket`;
  - `Components/UmbraPlayerSelectionComponent.cpp`: `FindCrosshairAllyPlayerId`.
- PHP/SQL:
  - `www/umbra_api/api/admin/skill_admin_helpers.php`;
  - `scripts/add_skill_max_targets.sql`;
  - `scripts/set_action_a9_skills.sql`.
- Manager: `ViewModels/MainViewModel.Skills.cs` e `Views/SkillsEditorView.xaml`.

**Fim do guia.**
