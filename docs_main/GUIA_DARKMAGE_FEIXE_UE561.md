# GUIA — Feixe canalizado do DarkMage (A10, opcode 169, UE 5.6.1)

O **Dreno Carmesim (24)** vira um **feixe canalizado**. Depois do cast, um raio sai do DarkMage na direção da cruz e acerta quem está na linha a cada 250 ms, por 2,5 s. Enquanto canaliza, o DarkMage anda devagar e o feixe **segue a mira**, com giro limitado. O C++ já faz tudo. Só falta o Niagara do feixe (§1).

## Objetivo

- Novo modo de mira **9 = Feixe canalizado (segue a mira)** (Manager → Skills → "Modo de mira").
- Feixe do Dreno Carmesim:
  - linha de 1000 × 100 uu, até 3 alvos;
  - 10 acertos que, somados, dão o poder da skill (120%), com os 40% de roubo de vida em cada acerto.
- **Giro:** até 360°/s. O feixe persegue a cruz e não salta para ela.
- **Movimento:** o DarkMage anda a 40% enquanto canaliza.
- **O feixe é cortado por:**
  - a mesma tecla de novo;
  - outra skill, o básico, o dash ou erguer a guarda;
  - stun, silêncio, derrubada ou interrupção;
  - a morte.

### Protocolo

**169 ChannelBeam** (novo; o 169 estava reservado):

| Direção | kind | Formato |
|---------|------|---------|
| Cliente → zone | 0 Mira | `[169][0][skillId u32][yawDeg f32]` (~10 Hz, só quem canaliza) |
| Cliente → zone | 1 Parar | `[169][1][skillId u32]` |
| Zone → AOI | 2 Início | `[169][2][sourceId u32][skillId u32][yawDeg f32][length u16][width u16][durationMs u32][tickMs u16][movePct u8][vfxPath str][tipVfxPath str]` |
| Zone → AOI | 3 Giro | `[169][3][sourceId u32][yawDeg f32]` |
| Zone → AOI | 4 Fim | `[169][4][sourceId u32][reason u8]`: 0 acabou, 1 parou, 2 interrompido |

- As strings vão como `u16` de tamanho + UTF-8 (até 255).
- `vfxPath` é o feixe (`projectile_vfx_path`) e `tipVfxPath` é o pulso na ponta (`hit_vfx_path`).
- O **97** do cast leva `aimMode = 9`: o telegraph é o retângulo da linha.
- A mira do cliente tem limite de taxa na zone: no máximo uma a cada 40 ms.

### O que o C++ já faz

**Zone:**
- cobra mana e cooldown no cast e liga o feixe no fim do cast;
- acerta a linha a cada tick com o poder dividido entre os acertos;
- gira o feixe até a mira, no máximo `channel_turn_dps`;
- corta o feixe por outra ação, CC ou morte, e avisa a AOI.

**Cliente:**
- `AUmbraBeamActor` segue o personagem, gira suave e para o desenho na primeira parede (só no visual);
- passa `User.BeamStart`, `User.BeamEnd`, `User.BeamWidth` e `User.BeamLength` ao Niagara;
- pulsa o `hit_vfx_path` na ponta a cada tick;
- no player local: manda a mira da cruz a cada 0,1 s, vira o personagem para ela e aplica a velocidade de 40%;
- a mesma tecla desliga o feixe.

## Editor (passo a passo)

### 1) Niagara do feixe: `/Game/VFX/DarkMage/NS_DMage_Drain_Beam`

**Já criado pelo MCP (2026-12-24).** É o emitter `BeamDyn`, cópia do modelo `DynamicBeam` do motor:
- início e fim ligados em `User.BeamStart`/`User.BeamEnd`, com fim absoluto;
- tangentes zeradas (feixe reto);
- largura pela curva do modelo × 35;
- cor carmesim (4, 0.08, 0.12) e material `MI_VFX_Trail_Barb`;
- uma rajada de 60 partículas que vivem 30 s; o C++ desliga o feixe.

O emitter `Beam` (modelo estático) ficou **desligado** no mesmo asset: ele não acompanha pontas que se movem.

Para refazer à mão, siga os passos abaixo.

1. No **Content Browser**, em `/Game/VFX/DarkMage/`: **botão direito → FX → Niagara System → New system from selected emitter(s) → Template: Beam / Dynamic Beam** (ou **Ribbon**).
2. Salve como `NS_DMage_Drain_Beam`.
3. Em **User Parameters**, crie:
   - `BeamStart` (Vector)
   - `BeamEnd` (Vector)
   - `BeamWidth` (Float)
   - `BeamLength` (Float), opcional
4. No emitter, no módulo **Beam Emitter Setup**:
   - **Beam Start** = `User.BeamStart` (**Simulation Position** em **World**);
   - **Beam End** = `User.BeamEnd`;
   - a largura da fita (**Ribbon Width**) liga em `User.BeamWidth` (multiplicador 0,3–0,5 fica bom).
5. Defina o **Loop Behavior** como **Infinite**: quem desliga é o C++.
6. Cor carmesim, como o `NS_DMage_Drain_Trail`. Opcional: um segundo emitter de faíscas no `BeamEnd`.

Outro nome ou path: troque o campo **"VFX do projétil"** (`projectile_vfx_path`) da skill 24 no Manager.

### 2) Compilar o editor (arquivo novo → **rebuild completo**, não Live Coding)

| Arquivo | O que mudou |
|---------|-------------|
| `Actors/UmbraBeamActor.h/.cpp` | **Novo**: visual do feixe |
| `Core/UmbraGameInstance.h/.cpp` | Handler do 169, envio da mira e do parar, estado local, modo 9 |
| `Network/NetMovementClient.cpp` | Encaminha o 169 |
| `Components/UmbraActionVitalsComponent.cpp` | Velocidade andando com o feixe |
| `Components/UmbraSkillTargetingComponent.cpp` | O modo 9 é mirável |
| `Actors/UmbraSkillIndicatorActor.cpp` | O modo 9 desenha o retângulo |

## Dados / Manager

**Manager → Skills**, grupo **"Feixe canalizado (A10, só modo de mira 9)"** (o SQL já preencheu a 24):

| Campo | Label | Dreno Carmesim | Padrão (0) | Faixa |
|-------|-------|----------------|-----------|-------|
| `channel_ms` | "Duração (ms, 0 = 2500)" | 2500 | 2500 | 300–10000 |
| `channel_tick_ms` | "Intervalo dos acertos (ms, 0 = 250)" | 250 | 250 | 100–2000 |
| `channel_turn_dps` | "Giro máximo (°/s, 0 = 360)" | 360 | 360 | 30–1440 |
| `channel_move_pct` | "Andar canalizando (%, 0 = 40)" | 40 | 40 | 5–100 |

Também valem para o feixe:

| Campo | Valor na 24 |
|-------|-------------|
| `aim_mode` | 9 |
| Comprimento (`shape_length`) | 1000 |
| Largura (`shape_width`) | 100 |
| Limite de alvos (`max_targets`) | 3 |
| Poder (`power_coef`) | O total dos acertos somados |
| `projectile_vfx_path` | O feixe |
| `hit_vfx_path` | O pulso na ponta (`NS_DMage_Drain_Hit`) |

### SQL

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_skills_channel_beam.sql
```

O script é idempotente: cria as colunas `channel_*` e converte a 24 só se ela ainda estiver no modo antigo. Já foi rodado no banco de dev.

## QA no PIE (2 players)

1. **Feixe:**
   - DarkMage (A) usa o Dreno Carmesim mirando um mob;
   - depois do cast (0,5 s), o feixe aparece e o mob leva 10 números de dano em 2,5 s;
   - a vida de A sobe (roubo de vida).
2. **Seguir a mira:**
   - com o feixe ligado, arraste a cruz para o lado: o feixe acompanha, com algum atraso;
   - um alvo que corre de lado escapa se o giro não acompanhar.
3. **Vários alvos:** 3 mobs em fila são acertados, e o 4º, não.
4. **Andar:** A anda devagar com o feixe ligado e volta ao normal no fim.
5. **Cortar:** a mesma tecla, a esquiva (dash), o básico, o RMB (guarda) ou outra skill desligam o feixe na hora.
6. **CC:** B atordoa A no meio do feixe, e o feixe cai.
7. **Outro cliente:** B vê o feixe de A girando junto com a mira dele.
8. **Parede:** o feixe desenhado para na parede.

## Solução de problemas

| Sintoma | Causa | Ação |
|---------|-------|------|
| O feixe não aparece, mas o dano sai | Falta `NS_DMage_Drain_Beam`, ou o Niagara não lê os `User.Beam*` | Fazer o §1; conferir os nomes exatos dos parâmetros |
| A skill acerta uma vez só, como antes | Zone antiga ou `aim_mode` diferente de 9 | Reiniciar a zone; conferir o "Modo de mira" |
| O feixe não segue a cruz | Cliente sem compilar (não manda o 169 kind 0) | Rebuild do editor |
| O player fica lento depois do feixe | Fim (169 kind 4) perdido | Já se corrige sozinho quando o visual acaba; se persistir, ver o Output Log (`Feixe (169)`) |
| O dano não bate com o Poder | Os acertos dividem o poder (intervalo/duração) | É esperado; aumentar o Poder ou a duração |

## Limites desta versão

- A zone não para o feixe na parede: o dano atravessa e só o desenho para.
- Os bots da arena que tiverem a skill lançam o feixe na direção inicial, sem perseguir o alvo.
- Não há clipe de canalização: vale o `cast_anim_path` da skill. Um clipe de loop "channel_hold" entra no repasse de animações (plano §4.1).
