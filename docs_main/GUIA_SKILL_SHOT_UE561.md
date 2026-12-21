# GUIA — Skill shot: mira no chão, investida, projétil, salto e telegraph de NPC (UE 5.6.1)

O jogador mira a skill com um indicador no chão (círculo, linha/seta ou cone) e confirma; a zone trava o ponto e a direção, resolve a forma e avisa os outros clients (que veem o telegraph). **Todo o fluxo é C++**: o Editor só cria 4 materiais de decal (e, se quiser, um Niagara de projétil) e o Manager define o modo de cada skill.

Plano técnico completo: `docs_main/PLANO_SKILL_SHOT.md`.

> **Cores e telegraph de suporte:** desde a rodada 1 das bases de combate, a cor da área depende do tipo (ofensiva ou suporte) e da relação com quem lança; buffs em área e skills instantâneas também mostram área. Ver `GUIA_COMBATE_AREAS_UE561.md`.

## Objetivo

- Skills com `aim_mode` ≠ 0 entram em **modo mira** ao apertar a tecla: aparece o indicador, o mouse move o alvo, **LMB** (ou a mesma tecla) confirma, **RMB**/**Esc** cancela.
- A zone acerta **todos os inimigos dentro da forma** (até 10), não só o alvo selecionado.
- Investida (4) e salto (7) movem o caster (opcode **147**, `kind` 2/3); projétil (6) voa pelo mundo (opcode **148**).
- NPCs podem ter **telegraph**: a área aparece em vermelho no chão durante o cast e acerta quem ainda estiver dentro.
- Opcodes: **96** e **97** (campos trailing), **147** (kinds novos), **148** (novo). Skills com `aim_mode = 0`, buffs e curas **não mudam**.

## Dados / Manager

### `skills` (skills de player)

| Campo | Onde | Uso |
|-------|------|-----|
| `skills.aim_mode` | Manager → **Skills** → “Modo de mira” | 0 alvo, 1 círculo no chão, 2 círculo no personagem, 3 linha, 4 investida, 5 cone, 6 projétil, 7 salto |
| `skills.shape_length` | “comprimento (uu)” | Linha/investida/projétil/cone e **distância do salto**. 0 = `max(range_max, 600)` |
| `skills.shape_width` | “largura (uu)” | Largura **total** da linha. 0 = `area_radius × 2` (mín. 150) |
| `skills.shape_angle_deg` | “ângulo do cone (°)” | 0 = 90° |
| `skills.travel_speed` | “velocidade (uu/s)” | Investida/salto 1500, projétil 1800 quando 0 |
| `skills.aim_flags` | “Projétil atravessa” | bit0: o projétil não para no 1º alvo |
| `skills.projectile_vfx_path` | “projectile_vfx_path” | Niagara do projétil (`/Game/...NS_X.NS_X`) |
| `skills.area_radius` | “area_radius” (já existia) | Raio dos círculos (1, 2, 7). 0 = 300 |
| `skills.range_max` | (já existia) | Distância máxima do círculo mirado (modo 1); 0 = comprimento efetivo (mín. 600). **Não** limita o salto |

### `npc_skills` (telegraph de mob)

| Campo | Onde | Uso |
|-------|------|-----|
| `npc_skills.aim_mode` | Manager → **Mob Skills** → “Telegraph (aviso no chão)” | 0 sem aviso, 1 círculo no player, 2 círculo ao redor do NPC, 3 linha, 5 cone |
| `npc_skills.area_radius` | “area_radius” | Raio dos círculos. 0 = 300 |
| `npc_skills.shape_length` / `shape_width` / `shape_angle_deg` | campos do telegraph | Mesmos defaults da tabela acima |

SQL (uma vez; idempotente):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_skills_aim_shape.sql
```

> Ao **criar** a coluna, o script preenche `aim_mode` das skills de alvo AREA que já existiam: `range_max` 0 → **2** (ao redor do caster), senão **1** (círculo mirado). As demais ficam 0. Rodar de novo não mexe em nada.

---

## 0) Pré-requisitos

1. SQL acima aplicado.
2. PHP sincronizado com o WAMP: `scripts_main\sync_umbra_api_to_wamp.bat`.
3. `zone_server` recompilado e **reiniciado**.
4. Rebuild do módulo `UmbraEternumUE` (classes novas: `UmbraSkillTargetingComponent`, `UmbraSkillIndicatorActor`, `UmbraSkillProjectileActor`).
5. **Parar o PIE** antes de criar os materiais.

**Assets:**

| Asset | Path | Tipo |
|-------|------|------|
| `M_Umbra_AimCircle` | `/Game/UI/SkillIndicators/M_Umbra_AimCircle` | Material (Deferred Decal) |
| `M_Umbra_AimRect` | `/Game/UI/SkillIndicators/M_Umbra_AimRect` | Material (Deferred Decal) |
| `M_Umbra_AimCone` | `/Game/UI/SkillIndicators/M_Umbra_AimCone` | Material (Deferred Decal) |
| `M_Umbra_AimRange` | `/Game/UI/SkillIndicators/M_Umbra_AimRange` | Material (Deferred Decal) |
| `NS_<Projétil>` (opcional) | `/Game/VFX/...` | Niagara System |

O componente carrega esses paths por padrão. Se você usar outros nomes/pastas, troque no BP do PlayerController (§1.6).

---

## 1) Editor — materiais do indicador

> **Já criados via MCP (2026-12-10):** os 4 materiais existem em `/Game/UI/SkillIndicators/`, montados só com nós comuns (sem Custom HLSL), compilando sem erro. As receitas abaixo descrevem o grafo, para ajuste à mão. Algumas ligações usam **máscara de canal na entrada** (ex.: `Subtract` (UV centrada) → `Arctangent2.Y` lê só o G); no editor o fio sai do pino principal, mas o canal fica gravado.

**Parâmetros de ajuste (grupo `SkillShot`, mudar no material ou numa Material Instance):**

| Material | Parâmetro | Default | Efeito |
|----------|-----------|---------|--------|
| todos | `Color` | (0.25, 0.65, 1, 0.6) | Sobrescrito pelo C++ em runtime |
| círculo/ret./cone | `Progress` | 1 | Sobrescrito pelo C++ (telegraph) |
| círculo/ret./cone/alcance | `BorderWidth` | 0.08 / 0.10 / 0.06 / 0.03 | Espessura da borda (fração do raio/largura) |
| círculo/ret./cone | `FillOpacity` | 0.35 | Força do enchimento do telegraph |
| círculo/ret./cone | `BaseOpacity` | 0.10 | Véu de fundo da forma |
| retângulo | `ArrowHeadOpacity` | 0.5 | Ponta da seta (0 desliga) |
| alcance | `RingOpacity` | 0.6 | Força do anel de alcance |
| cone | `Angle` | 90 | Sobrescrito pelo C++ |
| ret./cone | `SwapUV` (static switch) | **on** no retângulo, off no cone | Troca U↔V. Conferido em teste no editor: com esses valores a seta e o cone apontam para o yaw da mira |
| retângulo | `FlipLength` (static switch) | off | Inverte o sentido da seta |
| cone | `FlipForward` (static switch) | off | Cone apontando para trás → ligar |

Se no PIE a seta/cone sair errado: abrir o material → selecionar o nó do switch → **Default Value** ligado → **Apply** + **Save**. Nada muda no C++.

### 1.1 Configuração comum (os 4 materiais)

1. Content Browser → pasta `/Game/UI/SkillIndicators/` → botão direito → **Material** → nomear conforme a tabela.
2. Abrir o material → painel **Details** (nó raiz):
   - **Material Domain** = **Deferred Decal**
   - **Blend Mode** = **Translucent**
3. Criar os **parâmetros** (nomes exatos, o C++ procura por eles):

| Parâmetro | Tipo | Default | Quem usa |
|-----------|------|---------|----------|
| `Color` | **Vector Parameter** | (0.25, 0.65, 1, 0.6) | todos (RGB = cor, A = opacidade máxima) |
| `Progress` | **Scalar Parameter** | 1 | círculo, retângulo, cone (enchimento do telegraph 0→1) |
| `Angle` | **Scalar Parameter** | 90 | só o cone (graus) |

4. Ligar **Emissive Color** = `Color.RGB × 2` e **Opacity** = máscara × `Color.A` (receitas abaixo).
5. **Apply** + **Save**.

> O decal é projetado **para baixo** e a UV vai de 0 a 1 no quadrado do decal; o centro é `(0.5, 0.5)`. Nas receitas, `C = TexCoord − 0.5` e `d = length(C) × 2` (0 no centro, 1 na borda).

### 1.2 `M_Umbra_AimCircle` (modos 1, 2, 7 e telegraph de círculo)

```
C        = TexCoord[0] − (0.5, 0.5)
d        = Length(C) × 2
Dentro   = 1 − Step(1, d)                      // corta fora do círculo
Borda    = SmoothStep(0.90, 1.0, d) × Dentro   // anel fino
Enche    = (1 − Step(Progress, d)) × 0.35 × Dentro
Opacity  = Saturate(Borda + Enche + 0.10 × Dentro) × Color.A
Emissive = Color.RGB × 2
```

Na mira (`Progress = 1`) o círculo fica todo preenchido de leve; no telegraph ele enche do centro para a borda até o hit.

### 1.3 `M_Umbra_AimRect` (modos 3, 4, 6 e telegraph de linha)

O decal começa no pé do caster e vai **para frente** `shape_length`; um eixo da UV é a largura e o outro é o comprimento.

```
U = TexCoord.R   (largura)      V = TexCoord.G   (comprimento)
BordaLat = Step(0.92, Abs(U − 0.5) × 2)
Enche    = (1 − Step(Progress, V)) × 0.35
Ponta    = Step(0.85, V) × (1 − Step(1 − V, Abs(U − 0.5) × 0.9))   // triângulo da seta, opcional
Opacity  = Saturate(BordaLat + Enche + Ponta + 0.10) × Color.A
```

> **Orientação:** se a seta aparecer de lado ou invertida no PIE, troque `U`↔`V` (**ComponentMask** R/G + **Append** invertido) ou use `1 − V`. É só no material; o C++ não muda.

### 1.4 `M_Umbra_AimCone` (modo 5 e telegraph de cone)

O decal é um quadrado centrado no caster com raio `shape_length`; o cone aponta para a frente.

```
C     = TexCoord − 0.5
d     = Length(C) × 2
Ang   = Abs(Atan2(C.y, C.x)) em graus        // 0 = frente
Dentro = (1 − Step(1, d)) × (1 − Step(Angle × 0.5, Ang))
Borda  = SmoothStep(0.9, 1.0, d) × Dentro
Enche  = (1 − Step(Progress, d)) × 0.35 × Dentro
Opacity = Saturate(Borda + Enche + 0.1 × Dentro) × Color.A
```

> Se o cone apontar para o lado, gire a UV 90° (**CustomRotator**, Rotation Angle 0.25) ou troque `C.x`↔`C.y` no Atan2.

### 1.5 `M_Umbra_AimRange` (anel de alcance)

Só um anel fino: `Opacity = SmoothStep(0.96, 1.0, d) × (1 − Step(1, d)) × Color.A × 0.6`. Ele aparece em volta do caster nos modos 1 e 7 (mostra até onde o ponto pode ir).

### 1.6 PlayerController (opcional)

O `AUmbraEternumUEPlayerController` já cria o componente **SkillTargetingComponent**. No BP filho do PC → selecionar o componente → Details → **Umbra|SkillShot**:

| Propriedade | Default | Para quê |
|-------------|---------|----------|
| `CircleMaterial` / `RectMaterial` / `ConeMaterial` / `RangeMaterial` | paths da §0 | Trocar os materiais |
| `AimColor` | azul | Mira normal |
| `AimClampedColor` | laranja | Mouse além do alcance (o ponto foi puxado para a borda) |
| `AimFaceTurnRateDeg` | 720 | Velocidade (graus/s) com que o personagem gira para a mira, parado; 0 = instantâneo |
| `TelegraphEnemyColor` | vermelho | Telegraph de NPC |
| `TelegraphAllyColor` | azul claro | Telegraph da sua própria skill |
| `TelegraphOtherColor` | laranja | Skill de outro player neutro (fora de arena, duelo e grupo) |
| `TelegraphFriendlyColor` | verde | Skill de aliado: mesmo time na arena ou membro do grupo |
| `TelegraphHostilePlayerColor` | vermelho | Skill de inimigo: time adversário na arena ou oponente do duelo |
| `IndicatorOpacityScale` | 0.6 | Multiplica a opacidade de **todas** as áreas (mira e telegraph), sem mudar a diferença entre as cores. Com muitas áreas na tela, baixe para limpar o chão; 1 = cores puras |
| `IndicatorStartOffset` | 50 | Linha, investida e projétil começam esta distância (uu) à frente do centro do corpo (no máximo 40% do comprimento). **Só visual**: o acerto no servidor continua saindo do centro; o trecho escondido fica embaixo do personagem. O cone **não** recua: o vértice fica no centro do corpo, como no servidor (recuar estreitaria a área desenhada e o alvo seria atingido fora dela) |

A relação vem de `UUmbraGameInstance::GetPvpRelationTo`. Na arena, vale o time do roster (153). Fora dela, vale o oponente do duelo ou o grupo.

### 1.7 Niagara do projétil (opcional)

Crie um Niagara System com loop (ex.: bola de fogo) e cole o path completo em **projectile_vfx_path** (ex.: `/Game/VFX/Projectiles/NS_Fireball.NS_Fireball`). Sem path o projétil existe no servidor mas não aparece (log `Verbose`).

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| `UUmbraSkillTargetingComponent` | `Components/UmbraSkillTargetingComponent.cpp` | Intercepta a skill com `aim_mode` ≠ 0, faz trace do cursor no chão, limita ao alcance, desenha o indicador e confirma/cancela. Mirando parado, o personagem gira junto com a mira (`AimFaceTurnRateDeg`); andando, vale a direção do movimento. Os outros jogadores veem o giro pelo frame 1 |
| `AUmbraSkillIndicatorActor` | `Actors/UmbraSkillIndicatorActor.cpp` | Decals de forma + alcance; seta `Color` (alpha × `IndicatorOpacityScale`), `Angle`, `Progress`; anima o `Progress` no telegraph; recua o início da linha em `IndicatorStartOffset` (o cone fica no centro) e mantém o fim no alcance real |
| `AUmbraSkillProjectileActor` | `Actors/UmbraSkillProjectileActor.cpp` | Spawna o Niagara, voa na velocidade do servidor e some no fim (148) |
| `UUmbraSkillbarInputProcessor` | `Core/UmbraSkillbarInputProcessor.cpp` | LMB confirma, RMB/Esc cancela, KeyUp solta no modo segurar-soltar |
| `UUmbraGameInstance::UseSkillAimed` | `Core/UmbraGameInstance.cpp` | Vira o personagem para a mira e manda o 96 com `aimYaw` (trailing) e o ponto |
| `ShowSkillCastTelegraph` | `Core/UmbraGameInstance.cpp` | Lê o trailing do 97 e mostra a forma no chão para todos |
| `HandleProjectileEventMessage` | `Core/UmbraGameInstance.cpp` | Spawn/fim do projétil (148) |
| Displacement 147 | `Core/UmbraGameInstance.cpp` | `kind` 2 (investida) sem anim de knockback; `kind` 3 (salto) com arco em Z |
| Tooltip | `DescribeSkillAimShape` | Linha “Mira: …” no tooltip da skill |
| Zone | `src/zone/CombatCoreEngine.cpp` | Trava ponto/yaw, resolve a forma, move o caster, simula o projétil, telegraph de NPC |

> **Não** adicione lógica no Event Graph. Se algo parecer exigir nó, avise; o caminho é expor no C++.

### 2.1 Modos de cast (preferência do jogador)

`ClientSettings.SkillCastMode` (salvo em disco):

| Valor | Nome | Comportamento |
|-------|------|---------------|
| 0 | Normal | Tecla abre a mira; **LMB** ou a mesma tecla confirma |
| 1 | Segurar e soltar | Segura a tecla para mirar, solta para lançar |
| 2 | Rápido | Lança na hora no ponto do cursor (sem indicador) |

Para expor numa tela de opções (opcional): o WBP chama `GetSkillCastMode` / `SetSkillCastModeAndSave(Valor)` do GameInstance (ex.: um ComboBox no `WBP_Options`). Sem UI, o padrão é 0.

---

## 4) Protocolo

### Opcode 96 (`SkillCast`, cliente → zone)

| Campo | Tipo | Observação |
|-------|------|------------|
| `aimFlags` | `u8` | **trailing**; bit0 = `aimYaw` válido |
| `aimYawDeg` | `f32` | **trailing**; frame antigo (26 B) → sem yaw, servidor deriva do ponto |

O ponto mirado continua nos campos de ponto que já existiam. Frame novo = 31 B.

### Opcode 97 (`SkillCastBroadcast`, zone → clients)

Trailing **só quando** `aimMode ≠ 0` (+25 B):

| Campo | Tipo |
|-------|------|
| `aimMode` | `u8` |
| `aimX`, `aimY`, `aimZ` | `f32` (ponto travado) |
| `yawDeg` | `f32` |
| `length`, `width`, `angleDeg`, `radius` | `u16` |

Client antigo ignora os bytes extras; client novo sem trailing → sem telegraph.

### Opcode 147 (`ActorDisplaced`)

`kind` novo: **2 = Dash** (investida, sem anim de knockback) e **3 = Leap** (arco em Z).

### Opcode 148 (`ProjectileEvent`, zone → clients) — **novo**

| Evento | Tamanho mín. | Campos |
|--------|--------------|--------|
| 0 spawn | 45 B | `projectileId u32`, `sourceType u8`, `sourceId u32`, `skillId u32`, origem `f32×3`, `yawDeg f32`, `speed f32`, `maxDist f32`, `radius f32` (meia largura), `vfxPath u16+utf8` |
| 1 fim | 19 B | `projectileId u32`, posição final `f32×3`, `reason u8` (0 Hit, 1 MaxRange, 2 Removed) |

Servidor: `src/zone/MovementProtocol.hpp` (encode/decode), `CombatCoreEngine::spawnProjectile` / `tickProjectiles`.
Cliente: `NetMovementClient.cpp` (forward do 148) → `UUmbraGameInstance::HandleProjectileEventMessage`.

### Regras do servidor (resumo)

- Só skills **hostis** (alvo ENEMY/AREA) usam a forma; cura/buff seguem o caminho clássico.
- Alcance da forma soma o raio do alvo (40 uu) e ignora quem está mais de 400 uu acima/abaixo.
- Máximo de **10 alvos** por cast; só alvos do mesmo layer/instância.
- Modos 1 e 7: o ponto é puxado para dentro do alcance efetivo (modo 1: `range_max`, ou o comprimento se 0; modo 7: o comprimento). Nunca é ilimitado. Os demais nascem no caster.

## 5) Manager — passo a passo

### Skill de player

1. **UmbraManager** → **Skills** → selecionar a skill.
2. Seção **Mira (skill shot)** → **Modo de mira**:
   - *Círculo no chão*: ajustar `area_radius` e `range_max`.
   - *Linha* / *Investida*: `comprimento` e `largura`.
   - *Cone*: `comprimento` (raio) e `ângulo do cone`.
   - *Projétil*: `comprimento` (alcance), `largura` (espessura do acerto), `velocidade`, **Projétil atravessa**, `projectile_vfx_path`.
   - *Salto*: `comprimento` (distância máxima do pouso) e `area_radius` (impacto no pouso).
3. Garantir que a skill tem alvo **ENEMY** ou **AREA** e um efeito de dano.
4. **Salvar** e depois clicar **Recarregar no Zone** (topo da aba Skills) para a zone ler os campos novos.

### Telegraph de mob

1. **Mob Skills** → selecionar a skill do NPC.
2. **Telegraph (aviso no chão)** → escolher a forma; preencher `area_radius` / comprimento / largura / ângulo.
3. Dar um **cast time** > 0 (sem cast time o aviso some no mesmo instante).
4. **Salvar** e clicar **Recarregar no Zone** na aba **Skills** (o `reload_skills` recarrega também as `npc_skills`).

---

## 6) QA (PIE)

PIE com **Number of Players ≥ 2**, dois players perto de 3+ mobs.

| Cenário | Esperado |
|---------|----------|
| P1 aperta skill modo 1 | Círculo azul segue o mouse; anel de alcance em volta; laranja fora do alcance |
| P1 confirma com LMB | Personagem vira para o ponto; todos os mobs dentro do círculo tomam dano |
| P1 aperta RMB/Esc durante a mira | Indicador some, nenhum 96 enviado, sem cooldown |
| P2 olhando P1 | Vê o telegraph laranja da forma durante o cast de P1 |
| P1 e P2 no mesmo grupo (ou time da arena) | P2 vê o telegraph de P1 em verde |
| P1 e P2 em duelo (ou times opostos na arena) | P2 vê o telegraph de P1 em vermelho |
| Investida (4) | P1 corre na direção da seta; mobs no caminho tomam dano; P2 vê o deslocamento |
| Salto (7) | P1 faz arco até o ponto; círculo de impacto no pouso |
| Projétil (6) | Niagara voa; para no 1º mob (ou atravessa com a flag); some no alcance máximo |
| Cone (5) | Só os mobs na frente, dentro do ângulo, tomam dano |
| Mob com telegraph | Área vermelha enche até o hit; sair dela antes = não toma dano |
| Cast mode 1 / 2 | Segurar-soltar e rápido funcionam conforme §2.1 |
| Skill antiga (`aim_mode` 0) | Igual a antes: precisa de alvo selecionado |
| Material ausente | Sem crash; log de aviso do indicador |

Logs esperados:
- `[UmbraSkillTargetingComponent] Materiais: círculo=... retângulo=... cone=... alcance=...`
- `[UmbraSkillTargetingComponent] Mira: skill=<id> modo=<n> ...`

## 7) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Skill não entra em mira | `aim_mode` = 0 no cache do client, ou PHP velho no WAMP | Conferir o Manager, sincronizar WAMP, relogar |
| Mira aparece mas nada no chão | Material ausente ou não é **Deferred Decal** | Log `Material da forma ... ausente`; criar/ajustar §1 |
| Forma invisível em alguns terrenos | Material não recebe decal | No material do chão, **Receives Decals** ligado |
| Seta/cone apontando de lado | Eixo da UV do decal | Trocar U↔V ou girar a UV (§1.3/§1.4) |
| Confirma mas o mob não toma dano | Skill de cura/buff, ou mob fora da altura (±400) / outro layer | Conferir alvo ENEMY/AREA e efeito de dano |
| Ponto “gruda” na borda | Mouse além do alcance (cor laranja) | Comportamento esperado; aumentar `range_max` (círculo) ou `comprimento` (salto) |
| Skill editada no Manager com o jogo aberto lança na hora (sem mira) | O cliente guarda os dados das skills do login | O 1º cast corrige o cache sozinho (log `mira atualizada pela zone`); a partir do 2º a mira abre. Ou relogar |
| Projétil não aparece | `projectile_vfx_path` vazio ou path sem `.NomeDoAsset` | Usar `/Game/.../NS_X.NS_X` |
| Investida atravessa parede | Limite da v1 (o caminho não testa colisão) | Usar comprimento curto em mapas fechados |
| Outros players não veem o arco do salto | Limite da v1 (só o local tem arco) | — |
| Telegraph de mob não aparece | `cast_time` = 0 ou `aim_mode` 4/6/7 (não suportado em NPC) | Dar cast time e usar 1/2/3/5 |
| Mira não confirma com LMB | Clique caiu em widget com foco | Clicar no mundo; ou usar a mesma tecla |
| Áreas fortes demais / chão poluído | `IndicatorOpacityScale` alto | Baixar no componente (§1.6); 0.4–0.6 costuma bastar |
| Linha sai de dentro do personagem | `IndicatorStartOffset` = 0 ou BP antigo sobrescrevendo | Ajustar no componente (§1.6); o acerto não muda |

## 7.1) Configuração aplicada (2026-12-10)

Script: `www/umbra_api/scripts/update_skillshot_balance.sql` (idempotente; pré-requisito `add_skills_aim_shape.sql`).

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\update_skillshot_balance.sql
```

Depois: Manager → **Skills** → **Recarregar no Zone**, recarregar os NPCs e relogar o client.

**Skills de player** (uu; 100 = 1 m):

| Classe | Skill | Modo | Forma / alcance |
|--------|-------|------|-----------------|
| Bárbaro | Golpe da Ruína | Cone | 350 × 100° |
| Bárbaro | Investida Selvagem | Investida | 800 × 150 |
| Bárbaro | Pisotear | Círculo no personagem | raio 350 |
| Bárbaro | Corte Dilacerante | Cone | 350 × 90° |
| Bárbaro | Arremesso de Corrente | Projétil | 900, 2500 uu/s, puxa o 1º atingido |
| Bárbaro | Impacto Esmagador | Salto | 700, impacto raio 300 |
| Templário | Luz das Cinzas | Círculo mirado | alc. 900, raio 350 |
| Templário | Marca do Juramento / Oração / Interposição | Alvo | alc. 600 / 700 / 600 |
| Mago Sombrio | Névoa Carmesim | Projétil | 1200, 1800 uu/s |
| Mago Sombrio | Correntes Sombrias | Projétil | 1100, 2000 uu/s, enraíza o 1º atingido |
| Mago Sombrio | Marca Dimensional / Colapso Arcano | Alvo | alc. 1200 |
| Mago Sombrio | Selo de Ruptura / Dreno / Torção | Alvo | alc. 900 / 800 / 900 |
| Mago Sombrio | Orbe da Corrupção / Portal Menor | Círculo mirado | alc. 1200 / 1500, raio 400 / 600 |
| Alquimista | Frasco Ácido | Projétil | 900, 1600 uu/s |
| Alquimista | Gás / Bomba Incendiária / Bomba Disruptiva | Círculo mirado | alc. 900, raio 400 / 300 / 350 |
| Alquimista | Elixires, revestimento, estimulante, neutralizador, ampola, catalisador | Alvo (aliado) | alc. 700 |
| Monge | Varredura | Cone | 300 × 120° |
| Monge | Chute Giratório | Círculo no personagem | raio 300 |

Já estavam com círculo no personagem e não mudaram: Desafio, Onda do Vazio, Bomba de Fumaça.

**Mobs de teste (telegraph):**

| Mob (template) | Skill (`npc_skills.skill_key`) | Forma | Cast | Efeito |
|----------------|-------------------------------|-------|------|--------|
| Stone Golem (28) | `tg_golem_seismic_slam` | círculo no NPC, raio 400 | 1,5 s | dano + atordoamento 1,5 s |
| Goblin Magician (23) | `tg_goblin_arcane_burst` | círculo no player, raio 300 | 1,8 s | dano mágico + DOT |
| Goblin Hunter (24) | `tg_goblin_piercing_volley` | linha 900 × 200 | 1,2 s | dano + empurrão |
| Dragão (18) | `tg_dragon_flame_breath` | cone 700 × 70° | 1,5 s | dano de fogo + DOT |
| Griffon (17) | `tg_griffon_wing_gust` | cone 500 × 100° | 1,2 s | dano + empurrão |
| Orc Fighter (22) | `tg_orc_whirl_cleave` | cone 300 × 120° | 0,9 s | dano + lentidão |
| Warrior Goblin (11) | `tg_goblin_ground_pound` | círculo no NPC, raio 250 | 1,0 s | dano |

Peso 60 em `npc_template_skills`; as skills antigas desses mobs continuam ligadas.

## 7.2) Revisão de skills (2026-12-10)

Script: `www/umbra_api/scripts/update_skills_review_fixes.sql` (roda **depois** do `update_skillshot_balance.sql`; idempotente). **Os alcances abaixo substituem os da §7.1.**

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\update_skills_review_fixes.sql
```

| Tema | O que mudou |
|------|-------------|
| Custo de mana ignorado | Pisotear, Arremesso de Corrente e Onda do Vazio estavam com `resource_type = NONE` (saíam de graça) → MANA |
| Escala de atributo | Pisotear/Corrente → FOR 40; Correntes Sombrias, Bomba Incendiária, Bomba Disruptiva → INT 50 (Disruptiva vira dano mágico); Golpe nas Sombras e Execução → DES 50; Julgamento → FOR 35 + INT 35 |
| Tooltip × dano | `power_coef` igualado ao % do 1º DAMAGE (Gás 145, Incendiária 125, Disruptiva 175). O dano real sempre usou o % do efeito |
| Melee (~+10%) | Básico e golpes de alvo único iguais ao básico da classe: Bárbaro/Templário 275, Assassino 240, Monge 265. Cones 380 (Bárbaro) e 330 (Varredura); círculos no personagem 380 / 330 / 440 (Desafio) |
| Investida / salto / corrente | Investida 900 a 1800 uu/s; salto 800 a 1500 uu/s; corrente 1000 com puxão de 1000 (o servidor para o alvo a 1,5 m do caster) |
| Ranged (~+25%) | Mago: básico 1100, Névoa 1500, Correntes 1400, Marca/Colapso/Orbe 1500, Selo/Torção 1200, Dreno 1000, Portal 1800, Onda raio 450. Alquimista: básico 700, Frasco 1200, bombas/gás 1100, buffs em aliado 900. Templário: Luz das Cinzas 1100, Marca/Interposição 800, Oração 900 |
| Grupo | Aura do Guardião, Milagre, Protocolo raio 1000; Rugido e Chama do Voto 800; Névoa Restauradora 600; Tônico de Campo ao redor do caster, raio 500; Chama do Voto custa 60 de mana (era 200) |
| `server_tags` | 11 skills com tags trocadas corrigidas (ex.: a Corrente estava como "passiva/defensiva") |
| Mobs antigos | `double_smash` cast 600 ms, `dragon_skill_01` 2000 ms, `mob_stun` 800 ms (estavam em 2–5 ms); `mob_magickatk` DOT 4000 ms (era 4 ms) e recarga 12 s |

Sem mudança: durações, recargas e % de buffs (coerentes entre classes); Passo Entre Fendas (teleporte mirado pede mudança no servidor).

## 7.3) Rotação, cooldowns e skill shots por classe (2026-12-10)

Script: `www/umbra_api/scripts/update_skills_rotation_cooldowns.sql` (roda **depois** da §7.2; idempotente). Substitui a §7.1 no Golpe da Ruína (voltou a alvo único).

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\update_skills_rotation_cooldowns.sql
```

**Skill shots por classe:** Bárbaro 5, Mago Sombrio 5, Templário 4, Alquimista 4, Assassino 4, Monge 4.

| Classe | Skill | Nova forma |
|--------|-------|------------|
| Bárbaro | Golpe da Ruína | alvo único (preenchimento) |
| Templário | Golpe Consagrado | cone 330 × 90° |
| Templário | Julgamento | linha 450 × 150 |
| Assassino | Golpe nas Sombras | investida 600 × 120, 2200 uu/s (crítico saindo da furtividade continua) |
| Assassino | Lâmina Precisa | projétil 900, 2500 uu/s |
| Assassino | Corte de Tendão | linha 400 × 120 |
| Monge | Golpe Quebrador | linha 450 × 150 (atordoa) |
| Monge | Sequência Disciplinada | cone 300 × 80° |

**Faixas de cooldown:**

| Papel | Cooldown |
|-------|----------|
| Preenchimento | 4–5 s |
| Núcleo de dano (DOT ≈ duração) | 8–10 s |
| Controle (stun, root, puxão, empurrão) | 12–16 s |
| Mobilidade | 10–12 s |
| Defesa / cura própria | 30–45 s |
| Buff ofensivo (grupo) | 30 s (90 s) |
| Ultimate (dano puro) | 150 s (120 s) |

Rotação resultante (cooldown em s, ativas sem básico):

| Classe | Ordem |
|--------|-------|
| Bárbaro | Ruína 4 · Corte 8 · Impacto 10 · Investida 10 · Retaliação 10 · Pisotear 14 · Corrente 16 · Frenesi 30 · Recuperação 40 · Rugido 90 · Avatar 150 |
| Templário | Consagrado 5 · Luz 8 · Oração 10 · Julgamento 10 · Marca 12 · Desafio 14 · Passo 18 · Interposição 30 · Escudo/Barreira 45 · Aura 60 · Chama 90 · Milagre 150 |
| Mago Sombrio | Névoa 4 · Orbe 9 · Selo/Marca 10 · Fenda/Dreno 12 · Onda/Correntes 14 · Torção 15 · Colapso 16 · Convergência 75 · Portal 120 |
| Alquimista | Frasco 5 · Tônico 8 · Incendiária 10 · Gás/Neutralizador 12 · Névoa 15 · Disruptiva 16 · Ampola 18 · Elixires/Revestimento 20 · Estimulante 25 · Catalisador 30 · Protocolo 150 |
| Assassino | Duplo 4 · Lâmina 5 · Sombras 8 · Sangramento/Tendão 10 · Execução 14 · Reflexos 15 · Fumaça/Invisível 20 · Passo 25 · Predador 30 · Assassinato 120 |
| Monge | Corte 4 · Sequência 7 · Ripostar 8 · Passo 10 · Chute/Quebrador 12 · Varredura/Execução 14 · Guarda 15 · Ritmo 30 · Respiração 35 · Veterano 150 |

Descrições atualizadas para bater com a forma (Corte Dilacerante, Impacto Esmagador, Varredura e as 7 skills acima).

## 8) Referência de código

- Servidor: `src/zone/CombatCoreEngine.cpp` (`normalizeAimPayload`, `resolveShapedSkill`, `applyShapedHits`, `spawnProjectile`, `tickProjectiles`, `collectShapePlayersForNpc`), `src/zone/SkillShape.hpp`, `src/zone/MovementProtocol.hpp`, `src/services/SkillTypes.hpp`, `src/services/SkillService.cpp`
- Testes: `tests/test_skill_shape.cpp`
- Cliente: `UmbraEternumUE/Source/UmbraEternumUE/Components/UmbraSkillTargetingComponent.*`, `Actors/UmbraSkillIndicatorActor.*`, `Actors/UmbraSkillProjectileActor.*`, `Core/UmbraGameInstance.cpp`, `Core/UmbraSkillbarInputProcessor.cpp`, `Network/NetMovementClient.cpp`
- PHP/SQL: `www/umbra_api/scripts/add_skills_aim_shape.sql`, `api/admin/skill_admin_helpers.php`, `api/admin/npc_skill_admin_helpers.php`, `helpers/skill_rank_helper.php`, `api/skills/get_player_skills.php`, `api/skills/get_available_skills.php`
- Manager: `ViewModels/MainViewModel.Skills.cs`, `ViewModels/MainViewModel.NpcSkills.cs`, `Views/SkillsEditorView.xaml`, `Views/MobSkillsEditorView.xaml`

**Fim do guia.**
