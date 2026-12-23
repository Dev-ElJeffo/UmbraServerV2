# GUIA — Mecânicas de chefe (E6b, UE 5.6.1)

Os chefes soltam **padrões de áreas** sozinhos, fora do sorteio de skills: círculo em cada jogador, anel, cruz girando, cones girando, chuva de círculos e "salão inteiro menos a zona segura". Cada fase do chefe tem a sua lista de mecânicas no Manager. **O C++ já resolve tudo**: o ritmo, as formas, o aviso no chão, o acerto e a trava do chefe. No Editor só falta um material opcional de anel.

## Objetivo

- O jogador vê as áreas no chão (vermelho = perigo, verde = zona segura) se enchendo até o acerto e precisa sair ou entrar a tempo.
- Opcode novo **162 `BossMechanic`** (uma mensagem por onda). O dano e os efeitos seguem pelos opcodes de sempre (86/87/102/103/118); o salto do chefe usa o **147**.
- Nada muda nas skills normais dos chefes, nas fases (140), nos adds e no enrage.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `npc_boss_phase_mechanics.*` | Manager → **NPCs e mundo** → **NPCs** → aba **Chefe** → fase → **Mecânicas da fase** | Uma linha por mecânica da fase |
| `pattern` | “Padrão” | 1 jogadores, 2 anel, 3 cruz, 4 cones, 5 chuva, 6 salão menos zona segura |
| `npc_skill_id` / `skill_rank` | “Skill de NPC (id)” / “Rank” | Dano e efeitos de cada acerto (aba **Mob Skills**). A forma da skill é ignorada |
| `trigger_mode` | “Gatilho” | 0 a cada intervalo, 1 uma vez ao entrar na fase, 2 uma vez com vida ≤ X% |
| `interval_ms` / `first_delay_ms` / `trigger_hp_pct` | “Intervalo ms” / “1ª espera ms” / “Vida ≤ %” | Ritmo |
| `telegraph_ms` | “Aviso ms” | Tempo do aviso no chão até o acerto, em cada onda |
| `waves` / `wave_interval_ms` / `wave_step` | “Ondas” / “Entre ondas ms” / “Passo por onda” | Repetições; o passo gira a cruz e os cones (graus) ou cresce o anel (cm) |
| `count` | “Quantidade” | Jogadores (0 = todos), linhas, cones, círculos da chuva ou zonas seguras |
| `radius` / `inner_radius` | “Raio” / “Raio interno (anel)” | Círculo, anel e zona segura |
| `length` / `width` / `angle_deg` | “Alcance” / “Largura” / “Abertura°” | Linhas e cones |
| `area_radius` | “Sala” | Raio da sala para a chuva e o salão |
| `flags` | “Chefe para durante a mecânica” / “Chefe salta em cada círculo” | 1 = não anda nem ataca; 2 = (padrão 1) uma onda por jogador, o chefe salta no círculo |
| `announce_text` / `hit_vfx_path` | “Fala ao começar” / “VFX do acerto” | Fala no centro da tela (1ª onda) e Niagara no centro de cada área no acerto |

SQL (rodar na ordem):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_npc_boss_mechanics.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\seed_dungeon_vael_thorn.sql
```

O seed (gerado por `tools/dungeon/vael_thorn_roster.py`) cria as skills 526–531 e as 13 mecânicas dos três chefes (§6).

---

## 0) Pré-requisitos

1. Rebuild do módulo `UmbraEternumUE` (handler do 162, anel no indicador).
2. SQL acima aplicado.
3. PHP sincronizado com o WAMP: `scripts_main\sync_umbra_api_to_wamp.bat`.
4. `zone_server` recompilado e reiniciado (ou **Salvar chefe** no Manager, que manda `reload_boss_configs`).

**Assets:**

| Asset | Path | Tipo |
|-------|------|------|
| `M_Umbra_AimRing` (opcional) | `/Game/UI/SkillIndicators/M_Umbra_AimRing` | Material (Deferred Decal) |

Sem o material de anel, o C++ desenha o anel como **círculo vermelho + miolo verde** (funciona, só fica menos bonito).

---

## 1) Editor — material do anel (opcional)

1. Content Browser → `/Game/UI/SkillIndicators/` → botão direito em `M_Umbra_AimCircle` → **Duplicate** → nomear **`M_Umbra_AimRing`**.
2. Abrir → criar **Scalar Parameter** **`InnerRatio`** (default 0.4). Os parâmetros `Color` e `Progress` continuam.
3. Trocar a máscara `Dentro` da receita do círculo (GUIA_SKILL_SHOT_UE561 §1.2) por:

```
C        = TexCoord[0] − (0.5, 0.5)
d        = Length(C) × 2
Dentro   = (1 − Step(1, d)) × Step(InnerRatio, d)          // só entre o raio interno e o externo
BordaExt = SmoothStep(0.90, 1.0, d) × Dentro
BordaInt = (1 − SmoothStep(InnerRatio, InnerRatio + 0.05, d)) × Dentro
Enche    = (1 − Step(InnerRatio + (1 − InnerRatio) × Progress, d)) × 0.35 × Dentro
Opacity  = Saturate(BordaExt + BordaInt + Enche + 0.10 × Dentro) × Color.A
Emissive = Color.RGB × 2
```

4. **Apply** + **Save**. O C++ já aponta para esse path (`RingMaterial` do **SkillTargetingComponent**, no PlayerController → **Umbra|SkillShot**).
5. Cor da zona segura: mesmo componente → **Umbra|SkillShot|Telegraph** → **`TelegraphSafeColor`** (verde por padrão). O perigo usa **`TelegraphDangerColor`**.

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Regras puras | `src/zone/BossMechanicRules.hpp` | Formas de cada onda por padrão, sorteio igual em qualquer plataforma, teste de acerto com zona segura e altura |
| Ritmo | `src/zone/BossController.cpp` (`processMechanics`) | Liga os relógios ao entrar em combate e a cada troca de fase; uma mecânica por vez; manda o 162 de cada onda e acerta no fim do aviso; trava o chefe (flag 1); salto antes do acerto (flag 2); para tudo na morte e no reset |
| Tick fino | `CombatCoreEngine::tickPendingSkillHits` → `BossController::tickMechanics` | A cada ~50 ms enfileira o processamento no combat worker (só enquanto há chefe com mecânica) |
| Acerto | `CombatCoreEngine::collectNpcShapeTargets` + `resolveNpcSkillOnPlayer` | Dano e efeitos da skill de NPC; o i-frame do dash (149) desvia |
| Trava do chefe | `NpcRuntimeInstance::bossMechanicUntil` em `canNpcMove`/`canNpcAct` | Chefe parado durante a mecânica com a flag 1 |
| Cliente | `Core/UmbraGameInstanceBoss.cpp` (`HandleBossMechanicMessage`) | Lê o 162, desce cada ponto até o chão, desenha as áreas, mostra a fala e toca o VFX do acerto no fim do aviso |
| Áreas | `Components/UmbraSkillTargetingComponent.cpp` (`SpawnMechanicTelegraph`) + `Actors/UmbraSkillIndicatorActor.cpp` (forma `Ring`) | Círculo, anel, linha e cone com enchimento até o acerto |

> **Não** adicione lógica no Event Graph.

---

## 3) Padrões

| Padrão | Formas | Campos usados |
|--------|--------|---------------|
| 1 · Círculo em cada jogador | Um círculo no pé de cada jogador perto (até 35 m) | Quantidade (0 = todos), Raio. Com “salta”: uma onda por jogador e o chefe salta no círculo |
| 2 · Anel | Anel centrado no chefe (seguro colado nele e longe) | Raio, Raio interno, Passo (cm por onda: ondas que se espalham) |
| 3 · Cruz girando | Linhas saindo do chefe, espaçadas por igual | Quantidade (4 = cruz), Alcance, Largura, Passo (graus por onda) |
| 4 · Cones girando | Cones saindo do chefe | Quantidade, Alcance, Abertura, Passo (graus por onda) |
| 5 · Chuva | Círculos aleatórios na sala (outros lugares a cada onda) | Quantidade, Raio, Sala |
| 6 · Salão menos zona segura | Círculo grande da sala + zona(s) segura(s) verdes que mudam a cada onda | Quantidade (zonas), Raio (da zona), Sala |

Linhas e cones giram a partir do **yaw do chefe no início** da mecânica. A sala é a **posição do chefe no início**.

---

## 4) Protocolo

### Opcode 162 (`BossMechanic`), servidor → camada do chefe

| Campo | Tipo | Observação |
|-------|------|------------|
| `npcId` | `u32` | Chefe |
| `runId` | `u16` | Execução (diagnóstico) |
| `wave` / `waveCount` | `u8` / `u8` | Onda atual (0 = primeira) |
| `telegraphMs` | `u16` | Aviso até o acerto |
| `announce` | `u16 + utf8` (até 200) | Só na 1ª onda |
| `hitVfxPath` | `u16 + utf8` (até 255) | Niagara do acerto (vazio = nenhum) |
| `n` | `u8` (até 32) | Áreas |
| área | `kind u8, safe u8, x f32, y f32, z f32, yaw f32, a f32, b f32` | kind 0 círculo (a = raio), 1 anel (a = externo, b = interno), 2 linha (a = comprimento, b = largura), 3 cone (a = alcance, b = abertura°); safe = zona segura |

Servidor: `src/zone/MovementProtocol.hpp` (`encodeBossMechanic`/`decodeBossMechanic`), `BossController::emitWave`.
Cliente: forward em `Network/NetMovementClient.cpp`, branch em `UmbraGameInstance.cpp`, handler em `UmbraGameInstanceBoss.cpp`.

## 5) Manager — passo a passo

1. **NPCs e mundo** → **NPCs** → aba **Templates** → selecionar o chefe.
2. Aba **Chefe** → selecionar a fase na lista → painel da direita → **Mecânicas da fase** → **+ Mecânica**.
3. Escolher **Padrão** e **Gatilho**, informar a **Skill de NPC (id)** e ajustar os números (as dicas de cada campo mostram a faixa).
4. **Salvar chefe** (o Manager envia `reload_boss_configs`). Vale a partir da próxima entrada em combate ou troca de fase.

Para tirar uma skill do sorteio e deixá-la só como mecânica, cadastre as **Skills da fase** sem ela (vazio = skills do template).

---

## 6) Roteiro dos chefes do Ossuário (seed)

| Chefe | Fase | Mecânica | Padrão | Skill |
|-------|------|----------|--------|-------|
| Mordrek | 1 Carcereiro | Jaula de Ferro (a cada 18 s) | 1, raio 250 | 515 `vt_iron_cage` (atordoa 2 s) |
| Mordrek | 1 | Pancada no Chão (22 s, chefe para) | 2, anel 300–1000 | 516 `vt_ground_pound` |
| Mordrek | 2 Celas abertas | Cruz de Correntes (24 s, 3 ondas girando 30°) | 3, 4 linhas 1400×200 | 526 `vt_chain_cross` |
| Mordrek | 2 | Jaula de Ferro (20 s) | 1 | 515 |
| Grimfang | 1 Caçada | Caçada em Sequência (24 s, salta em 3 jogadores) | 1 + flags 3 | 527 `vt_pounce_chain` |
| Grimfang | 1 | Sopro Giratório (28 s, 5 ondas girando 50°) | 4, cone 60° × 900 | 528 `vt_breath_sweep` |
| Grimfang | 2 Matilha | Uivo em Ondas (30 s, anel que cresce 300 cm por onda) | 2 | 529 `vt_howl_wave` (lentidão) |
| Grimfang | 2 | Caçada em Sequência (22 s) | 1 + flags 3 | 527 |
| Vael Thorn | 1 O Bispo | Anel de Sangue (22 s) | 2, anel 450–1300 | 530 `vt_blood_ring` (sangra) |
| Vael Thorn | 2 Ergam-se | Tempestade de Ossos (20 s, 3 ondas de 8 círculos) | 5 | 522 `vt_bone_storm` |
| Vael Thorn | 2 | Anel de Sangue (26 s) | 2 | 530 |
| Vael Thorn | 3 A Colheita | Colheita das Almas (32 s, 3 ondas, chefe para) | 6, sala 1800, zona 350 | 531 `vt_harvest_room` |
| Vael Thorn | 3 | Tempestade de Ossos (18 s, 2 ondas) | 5 | 522 |

Jaula e Pancada saíram do sorteio de Mordrek (skills da fase), e a Tempestade saiu do sorteio da fase 2 de Vael Thorn. Os ids 501–525 não mudaram.

---

## 7) QA (PIE)

PIE com **Number of Players ≥ 2**, dentro da instância (portal do Ossuário).

| Cenário | Esperado |
|---------|----------|
| Puxar Mordrek e esperar ~8 s | Círculo vermelho no pé de cada jogador enchendo por 1,6 s; quem fica dentro é atordoado |
| Pancada no Chão | Anel vermelho (ou círculo vermelho + miolo verde sem o material); Mordrek para; colado nele ou longe não toma |
| Mordrek ≤ 50% | Cruz de 4 linhas, 3 ondas girando; ficar entre as linhas |
| Grimfang: Caçada em Sequência | 3 círculos, um por vez, em jogadores diferentes; Grimfang salta em cada um junto com o dano |
| Grimfang: Sopro Giratório | Cone que gira 5 vezes em volta dele |
| Vael Thorn ≤ 25% | Sala vermelha + uma zona verde; quem está no verde não toma; a zona muda a cada onda |
| Dash (149) no meio da área no fim do aviso | Não toma (i-frame) |
| Wipe / leash | Mecânicas param, chefe solto; ao puxar de novo recomeça da fase 1 |
| Outro jogador olhando | Vê as mesmas áreas no mesmo lugar (162 vai para a camada) |

Logs esperados:
- zone: `[BossController] N chefe(s) configurado(s), 13 mecânica(s)` e `[BossController] chefe <id> mecânica 'Jaula de Ferro' (padrão 1, 1 onda(s))`;
- UE: `[UmbraGameInstance] BossMechanic (162) npc=<id> onda 1/1 áreas=2 aviso=1600ms` e `[UmbraSkillTargetingComponent] Materiais: ... anel=ok` (ou `anel=círculo`).

## 8) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Log da zone com `0 mecânica(s)` | Tabela ausente ou seed antigo | Rodar `create_npc_boss_mechanics.sql` e o seed; `reload_boss_configs` |
| Mecânica cadastrada não aparece | Skill de NPC desligada ou inexistente | Conferir `npc_skills.is_enabled` da skill da mecânica |
| Nada no chão, mas o dano vem | Cliente sem o forward do 162 (build antigo) | Rebuild do módulo UE |
| Anel aparece como círculo cheio | `M_Umbra_AimRing` não existe | Criar o material (§1) ou aceitar o modo círculo + miolo verde |
| Áreas boiando ou sumindo em rampa | O traço até o chão não achou WorldStatic | Conferir a colisão do piso da sala |
| Chefe ataca durante a Colheita | Flag 1 desligada | Marcar **Chefe para durante a mecânica** |
| Salão acerta quem está fora da sala | “Sala” maior que a sala real | Diminuir **Sala** (raio em volta do chefe no início) |
| Manager: erro “Mecânicas exigem a tabela…” | SQL de criação não rodou | Rodar `create_npc_boss_mechanics.sql` |

## 9) Referência de código

- Servidor: `src/zone/BossMechanicRules.hpp`, `src/zone/BossController.{hpp,cpp}` (`startPhaseMechanics`, `processMechanics`, `emitWave`, `resolveWave`), `src/zone/CombatCoreEngine.{hpp,cpp}` (`listPlayersNearNpc`, `collectNpcShapeTargets`, `leapNpcForMechanic`), `src/zone/MovementProtocol.hpp` (162). Testes: `tests/test_boss_mechanics.cpp`.
- Cliente: `UmbraEternumUE/Source/UmbraEternumUE/Core/UmbraGameInstanceBoss.cpp`, `Components/UmbraSkillTargetingComponent.{h,cpp}`, `Actors/UmbraSkillIndicatorActor.{h,cpp}`, `Network/NetMovementClient.cpp`.
- PHP/SQL: `www/umbra_api/scripts/create_npc_boss_mechanics.sql`, `api/admin/boss_mechanic_admin_helpers.php`, `get_boss_config.php`, `save_boss_config.php`.
- Manager: `Models/BossPhaseMechanicRow.cs`, `ViewModels/MainViewModel.BossPhases.cs`, `Views/Npcs/NpcEditorView.xaml` (aba Chefe).
- Roster: `tools/dungeon/vael_thorn_roster.py` (`mech=[...]` em cada fase).

**Fim do guia.**
