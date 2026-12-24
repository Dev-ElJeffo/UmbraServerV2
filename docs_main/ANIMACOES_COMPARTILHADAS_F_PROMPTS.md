# Animações compartilhadas do corpo F — prompts por estado

Base: `SKM_Quinn_Simple` (esqueleto UE5) em `Quinn_Base_to_animate.blend`, Blender 5.2, 30 fps.
São os clipes da seção 2.1 e do "compartilhado por corpo" da [LISTA_ANIMACOES_PERSONAGENS.md](LISTA_ANIMACOES_PERSONAGENS.md). Eles valem para **todas as classes F**. Cada classe pode trocá-los pelo próprio clipe no Manager (Classes → Pulo / CC e status), mas sem isso estes são o padrão.

## Convenções

| Item | Regra |
|------|-------|
| Mãos | **Livres** (sem arma). A arma está presa no `hand_r`, então ela acompanha a mão. A mão esquerda sai do cabo nos clipes de corpo inteiro, o que é aceitável para reação curta |
| Pose de entrada/saída | **Postura neutra** (pés na largura do quadril, joelhos levemente soltos, braços relaxados ao lado), próxima do `MM_Idle`. Exceção: pulo e queda |
| Root motion | Nenhum. Tudo **in-place**: o `root` fica em (0,0,0) e o deslocamento vem do jogo (a zone move, e o cliente desliza no knockback/puxão) |
| Loop | Os clipes de loop têm o frame final igual ao inicial. Export do f1 ao fim (o f0 = fim do ciclo) |
| Tronco | `interrupted`, `hit_*` e `hit_heavy` tocam no `DefaultSlot`. **Andando, só vale do `spine_01` para cima**, então a reação precisa ler bem só no tronco |
| Nomes | Sequence `A_Shared_F_<Nome>`, em `/Game/Game/Animations/Combat/Shared/` |
| QA | Sem arma: pés sem deslizar (≤ 1,9 cm quando plantados), joelho sem hiperextensão, mão sem atravessar a coxa e o tronco (folga pela malha ≥ ~1,4 cm), cabeça sem atravessar o peito |

Tempos que vêm do jogo:
- Pulo: `JumpZVelocity` = 500 uu/s com gravidade padrão → ápice em ~0,51 s (~15 f). A queda de um pulo parado dura outro ~0,5 s.
- Knockback/puxão: o estado dura o `duration_ms` do efeito (padrão **450 ms**, 150–1500). O clipe tem 15 f (500 ms) para a recuperação terminar perto do fim do estado.
- Land: o estado dura até 0,6 s ou o fim do clipe, e andar corta na hora.

## Prompts

| # | Sequence | Chave | Frames | Loop |
|---|----------|-------|--------|------|
| 1 | `A_Shared_F_JumpStart` | `jump_start` | 10 | não |
| 2 | `A_Shared_F_FallLoop` | `fall_loop` | 24 | sim |
| 3 | `A_Shared_F_Land` | `land` | 14 | não |
| 4 | `A_Shared_F_StunLoop` | `stun` | 60 | sim |
| 5 | `A_Shared_F_HitFront` | `hits` (1º) | 12 | não |
| 6 | `A_Shared_F_HitBack` | `hits` (2º) | 12 | não |
| 7 | `A_Shared_F_Death` | `death` | 50 | não |
| 8 | `A_Shared_F_RootedLoop` | `rooted` | 48 | sim |
| 9 | `A_Shared_F_Knockback` | `knockback` | 15 | não |
| 10 | `A_Shared_F_Pulled` | `pulled` | 15 | não |
| 11 | `A_Shared_F_Interrupted` | `interrupted` | 12 | não |
| 12 | `A_Shared_F_HitHeavy` | `hit_heavy` | 20 | não |

### 1. Início do pulo — `A_Shared_F_JumpStart` (10 f)
- **f0:** impulso: joelhos a ~40°, pélvis −10 cm, tronco inclinado 10° à frente, braços atrás do quadril.
- **f3:** extensão: pernas quase retas, pontas dos pés esticadas, braços sobem à frente na altura do peito.
- **f10:** subindo: joelhos recolhem a ~35° (o esquerdo um pouco mais alto), braços abertos na altura do ombro. É a pose de entrada do FallLoop.

### 2. Queda em loop — `A_Shared_F_FallLoop` (24 f, loop)
- **Pose base:** a do f10 do JumpStart: joelho esquerdo à frente (~45°), perna direita mais estendida para trás (~20°), braços abertos para equilíbrio e tronco reto.
- **Ciclo:** os braços oscilam ±8° (o direito sobe enquanto o esquerdo desce), as pernas trocam levemente de altura (±5°) e a cabeça olha um pouco para baixo, procurando o chão.

### 3. Aterrissagem — `A_Shared_F_Land` (14 f)
- **f0:** contato: pernas quase estendidas para baixo, braços ainda abertos.
- **f3:** absorção máxima: joelhos a ~60°, pélvis −18 cm, tronco inclinado 15° à frente, braços descem à frente do quadril.
- **f8:** sobe passando um pouco da neutra (joelhos ~15°).
- **f14:** postura neutra.

### 4. Atordoado — `A_Shared_F_StunLoop` (60 f, loop)
- **Pose base:** joelhos moles (~18°), ombros caídos, cabeça pendendo 20° à frente, braços soltos ao lado.
- **Ciclo:** a pélvis desenha um círculo de ~4 cm em 60 f, e o tronco e a cabeça seguem atrasados (2–4 f), como tontura. Uma mão sobe meio caminho até a testa no f20–35 e volta.

### 5. Golpe de frente — `A_Shared_F_HitFront` (12 f)
- **f2:** o peito recua 15°, a cabeça vai 10° para trás e os ombros sobem. Os braços se fecham um pouco à frente do tronco.
- **f12:** volta à neutra. Pernas quase paradas (só um leve dobrar de joelho no f2–5), para funcionar andando.

### 6. Golpe pelas costas — `A_Shared_F_HitBack` (12 f)
- **f2:** o tronco é empurrado 12° à frente, a cabeça chicoteia para trás e os ombros recuam.
- **f12:** neutra. Mesma regra de pernas do HitFront.

### 7. Morte — `A_Shared_F_Death` (50 f)
- **f0–6:** golpe: o tronco recua e os joelhos cedem (o direito primeiro).
- **f6–20:** cai de joelhos, gira 20° para a direita e o tronco tomba para trás.
- **f20–32:** costas no chão (pélvis a ~10 cm do chão, que é o Z do root), cabeça vira para o lado.
- **f32–50:** assenta: um leve quique dos braços no f34 e imobilidade a partir do f40. O último frame **é a pose deitada**, porque o estado Dead segura o último frame até o respawn.
- **QA extra:** nenhum osso abaixo do chão (−2 cm de tolerância), sem atravessar a malha no chão.

### 8. Enraizado — `A_Shared_F_RootedLoop` (48 f, loop)
- **Pés e pélvis fixos** (quase: a pélvis tem no máximo ±2 cm de balanço).
- **Ciclo:** puxa uma perna e depois a outra, sem tirar o pé do chão: o calcanhar levanta 3 cm e o joelho dobra ~15° em cada lado, em 24 f. O tronco faz força para frente (8°) a cada puxada, e a cabeça olha para os pés.
- Andando o player não sai do lugar (o root bloqueia), então o clipe toca de corpo inteiro quando parado. Ataques e skills tocam por cima no tronco.

### 9. Repelido — `A_Shared_F_Knockback` (15 f)
- **f0–2:** impacto: o tronco é jogado 25° para trás, os braços vão à frente, a cabeça chicoteia e os joelhos travam.
- **f2–8:** sendo arrastado para trás: o corpo inclina para trás, um pé à frente raspando (sem deslizar o root) e os braços abertos.
- **f8–15:** recupera: dá um passo curto para trás com o pé direito, o tronco volta e termina perto da neutra (o resto o blend de 0,2 s fecha).

### 10. Puxado — `A_Shared_F_Pulled` (15 f)
- **f0–2:** o tronco é puxado 20° para frente pela cintura e pelo peito, os braços vão para trás e a cabeça fica para trás.
- **f2–8:** sendo arrastada: os pés ficam para trás (pontas raspando), o corpo inclinado à frente.
- **f8–15:** freia: o pé esquerdo planta à frente, os joelhos dobram para segurar e termina perto da neutra.

### 11. Cast interrompido — `A_Shared_F_Interrupted` (12 f)
- **f0–3:** tranco: as mãos (que estavam conjurando) se abrem e recuam, a cabeça balança 10° para o lado e os ombros sobem.
- **f3–12:** sacode a cabeça uma vez e volta à neutra. Só o tronco tem movimento relevante (as pernas ficam paradas).

### 12. Golpe crítico recebido — `A_Shared_F_HitHeavy` (20 f)
- **f0–3:** impacto forte: o tronco recua 25°, a cabeça vai para trás, os braços se abrem e a mão esquerda vai ao abdômen.
- **f3–10:** curva sobre o golpe (o tronco vem 15° à frente) e os joelhos dobram ~25°.
- **f10–20:** recompõe até a neutra. Funciona andando porque a leitura forte está no tronco.

## Ordem de produção

1. Land, JumpStart e FallLoop (o pulo é o estado mais visto).
2. HitFront e HitBack (substituem os hits emprestados das classes).
3. Death (substitui o `MM_Death_*` e a morte emprestada).
4. StunLoop e RootedLoop.
5. Knockback e Pulled.
6. Interrupted e HitHeavy.

Depois de cada lote, exportar e cadastrar no Manager (Classes → Pulo / CC e status), na Barbarian primeiro, para validar no PIE.

## Combate action (guarda, parry, equilíbrio) — conjunto geral de teste

Feitas em 2026-12-23 com o motor novo (`tools/blender/umbra_anim_kit.py` + `umbra_anim_solver.py`), no script `tools/blender/umbra_anim_shared.py`. Servem para **todas as classes e para os mobs humanoides** (esqueleto UE5) até cada personagem ganhar o próprio clipe. Mobs quadrúpedes usam outro esqueleto e precisam de clipes próprios.

- **Arquivo:** `D:/UmbraArt/anim/shared_f/shared_f_anim.blend` (cópia do corpo da Barbarian, usado só como corpo F; a arma fica escondida).
- **Gerar de novo:** `bash D:/UmbraArt/anim/run_shared.sh bake+floor+sheet+export [clipes]`. As folhas de contato ficam em `shared_f/qa/` e os FBX em `shared_f/UmbraAnimExport/`.
- **QA:** o do motor (pulso, folga, pés no chão) mais o `floor` (pelve, peito, cabeça e mãos acima do chão na derrubada e no levantar).
- **Mãos livres:** a guarda é de antebraços erguidos. Com arma equipada, a arma acompanha a mão direita.

| Sequence | Chave no `anim_set_json` | Frames | Loop | Entrada → saída | Observação |
|----------|--------------------------|--------|------|-----------------|------------|
| `A_Shared_F_GuardIdle` | `guard_idle` | 60 | sim | guarda | Quica no peso e respira |
| `A_Shared_F_GuardWalk_F/B/L/R` | `guard_walk` (`fwd/bwd/left/right`) | 28 | sim | guarda | Andar com a guarda erguida |
| `A_Shared_F_Sprint_F/B/L/R` | `sprint` (`fwd/bwd/left/right`) | 16 | sim | — | Corrida forte, tronco inclinado, braços bombeando |
| `A_Shared_F_GuardBlock` | `guard_block` | 12 | não | guarda → guarda | Tranco nos antebraços no f2 |
| `A_Shared_F_Parry` | `parry` | 14 | não | guarda → guarda | Antebraço cruza e varre o golpe para fora no f4 |
| `A_Shared_F_GuardBreak` | `guard_break` | 30 | não | guarda → neutra | Braços abrem (f2), recua dois passos e fica curvada |
| `A_Shared_F_Parried` | `parried` | 24 | não | neutra → neutra | Quem teve o golpe aparado: braços para cima, arqueia e recua (f3) |
| `A_Shared_F_Stagger` | `stagger` | 15 | não | neutra → neutra | Equilíbrio quebrado (500 ms = `poise_stagger_ms`) |
| `A_Shared_F_Knockdown` | `knockdown` | 45 | não | neutra → deitada | Cai de costas, chão no f13; o cliente pausa no fim enquanto estiver no chão |
| `A_Shared_F_Getup` | `getup` | 21 | não | deitada → neutra | Senta, puxa os pés e sobe (de pé no f17) |

Ficam para depois: `perfect_dodge` (A8) e a preparação do golpe do mob (`windup`).

**No Editor:** importar os FBX em `/Game/Game/Animations/Combat/Shared/` com o esqueleto `SK_Mannequin`, sem malha, e marcar **Import Animations**. No Manager, preencher as chaves acima no conjunto de animações da classe (ou do NPC humanoide). As direcionais usam objeto, por exemplo `"guard_walk": {"fwd": "...GuardWalk_F", "bwd": "...GuardWalk_B", "left": "...GuardWalk_L", "right": "...GuardWalk_R"}`.

**Cadastro automático:** `www/umbra_api/scripts/set_action_shared_animations.sql` preenche essas chaves em todas as classes e nos mobs humanoides (`ABP_PlayerHumanoid` com `anim_states_json`). Usa `JSON_INSERT`, então nunca sobrescreve um clipe próprio já cadastrado.
