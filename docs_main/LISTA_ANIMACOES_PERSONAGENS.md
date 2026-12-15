# Lista de animações dos personagens (máquina de animação humanoide)

Inventário de **todas** as animações que os personagens jogáveis precisam para cobrir cada estado do `ABP_PlayerHumanoid` ([GUIA_ANIMACAO_LOCOMOCAO_UE561.md](GUIA_ANIMACAO_LOCOMOCAO_UE561.md)), com o que já existe e o que falta.

É a fila de trabalho do Blender, que vem depois desta etapa. A ordem combinada é: animações → basemeshes dos personagens → equipamentos.

Estado em 2026-12-10, levantado do banco dev (`classes.anim_set_json`, `basic_attacks`, `skills`).

**Legenda:**
- ✅ = animação própria do Umbra;
- 🟨 = placeholder emprestado de um pack (WukongManny, MSA, CombatMagicAnims, Manequim UE5). Funciona, mas é para substituir;
- ❌ = falta. Cai no padrão do Manequim ou fica sem animação.

## 1) Regras de produção (Blender → UE)

| Item | Regra |
|------|-------|
| Esqueleto | `SK_Mannequin` (UE5). Base de animação: `SKM_Quinn_Simple` em `Quinn_Base_to_animate.blend` |
| FPS | 30 |
| Root motion | **Não.** Tudo **in-place**: a zone move o personagem e o cliente usa `NoRootMotionExtraction`. Deslocamento de skill (investida) fica no servidor |
| Locomoção | Loop perfeito (frame final = inicial). O passo precisa casar com a velocidade: andar ~150–200 uu/s, correr ~400–500 uu/s (ajustar com a velocidade real do Manager) |
| Direcionais | Fwd/Bwd/Left/Right com o **mesmo número de frames** e a mesma fase de pé (pé esquerdo no chão no frame 0), para o blend entre direções não patinar |
| Ataques e skills | Impacto no frame que bate com o `hit_window_ms`/cast do servidor (ex.: 333 ms = f10). O golpe precisa funcionar **só do `spine_01` para cima**, porque andando as pernas são da locomoção. Pernas do clip só valem com o personagem parado |
| Montage/slot | Sequências de ataque e skill tocam no `DefaultSlot` (o C++ cria a montage dinâmica). Não usar `UpperBody`/`FullBody` |
| Pulo | `jump_start` curto (8–12 f, sem loop) termina no começo da subida. `fall_loop` em loop. `land` com 8–15 f, sem loop |
| Morte | **AnimSequence** (não Montage), sem loop, terminando na pose deitada final: o estado Dead segura o último frame até o respawn |
| Nomes | `A_<Classe>_<F/M>_<Nome>` (ex.: `A_Barb_F_RuinStrike`), em `/Game/Game/Animations/Combat/<Classe>/` |
| QA (já aprovado) | pulso ≤ ~65°, antebraços ≥ 16 cm do eixo do tronco, mãos no cabo, lâmina ≥ ~-2 cm do chão, folga pela malha ≥ ~1,4 cm |
| Export | Bake dos `ik_*`, FBX só da armature, range a partir do f0, round-trip 0 cm (seção "Export → UE" do `ANIMACOES_BARBARIAN_F_PROMPTS.md`) |

## 2) Conjunto por classe (estados da máquina)

Cada classe precisa deste conjunto. As chaves são as do `anim_set_json` (Manager → Classes).

| # | Estado | Chave | Loop | Obs. |
|---|--------|-------|------|------|
| 1 | Idle relaxado | `idle` | sim | arma guardada |
| 2–5 | Andar F/T/E/D | `walk.fwd/bwd/left/right` | sim | |
| 6–9 | Correr F/T/E/D | `run.fwd/bwd/left/right` | sim | |
| 10 | Idle de combate | `combat_idle` | sim | arma em punho |
| 11–14 | Andar em combate F/T/E/D | `combat_walk.*` | sim | |
| 15–18 | Correr em combate F/T/E/D | `combat_run.*` | sim | |
| 19 | Sacar a arma | `draw` + `draw_swap_ms` | não | |
| 20 | Guardar a arma | `sheathe` + `sheathe_swap_ms` | não | |
| 21 | Início do pulo | `jump_start` | não | |
| 22 | Queda | `fall_loop` | sim | |
| 23 | Aterrissagem | `land` | não | |
| 24 | Atordoado | `stun` | sim | |
| 25–26 | Reação a golpe (frente, costas) | `hits` (lista) | não | curta (0,3–0,5 s), tronco |
| 27 | Morte | `death` | não | AnimSequence, termina deitado |
| 28–29 | Ataque básico A/B (combo) | `basic_attacks.cast_anim_path` (lista `;`) | não | |
| — | Buff/cast genérico | `buffs` | não | opcional |

Pulo, stun, morte e reações podem ser **compartilhados** entre classes do mesmo corpo (F ou M). Basta apontar a mesma sequência no Manager. Assim saem 5 animações por corpo, e não por classe.

## 2.1) Estados de CC e status (compartilhados por corpo)

Levantamento dos efeitos que a zone aplica (`EffectType` em `src/services/SkillTypes.hpp`, flags do opcode 118 e resultado de combate). Cada linha diz se o estado pede animação e de onde o cliente fica sabendo.

| Efeito no servidor | Estado de animação | Chave (`anim_set_json`) | Loop | Como o cliente sabe | Situação |
|--------------------|--------------------|-------------------------|------|---------------------|----------|
| `STUN` | Atordoado | `stun` | sim | flag 118 → tag `Combat.Stunned` | ✅ no ABP |
| `ROOT` | Enraizado: pés presos, tronco livre (ataca e conjura) | `rooted` | sim | flag 118 → tag `Combat.Rooted` | 🟨 C++ e Manager prontos; falta o clip (padrão = idle) |
| `KNOCKBACK` (`value_flat` > 0) | Repelido: arremessado para trás e se recompondo | `knockback` | não (0,4–0,7 s) | opcode **147** `ActorDisplaced` (+ 123 para o dono) | 🟨 C++, zone e Manager prontos; falta o clip (padrão = `MM_HitReact_Front_Hvy_01`) |
| `KNOCKBACK` (`value_flat` < 0) | Puxado: arrastado para frente pela corrente | `pulled` | não (0,4–0,7 s) | idem | 🟨 idem (padrão = `MM_HitReact_Back_Med_01`) |
| `SLOW` (velocidade < 100%) | Sem clipe novo: a locomoção toca mais devagar (play rate = velocidade real / velocidade do clipe) | — | — | velocidade do 118 / deslocamento | ❌ ajuste de play rate no C++ |
| `INTERRUPT` | Conjuração interrompida: tranco curto no tronco | `interrupted` | não (0,3–0,5 s) | opcode 122 (motivo ≠ "andou") | 🟨 C++ e Manager prontos; falta o clip (padrão = `MM_HitReact_Front_Lgt_01`) |
| `SILENCE` | Sem clipe (VFX/ícone). Opcional: gesto curto ao receber | `silenced` (opcional) | não | flag 118 | ⏸ opcional |
| `TAUNT` | Sem clipe no alvo (só muda o aggro do NPC). O caster usa a anim da própria skill | — | — | — | — |
| `STEALTH` | Sem clipe hoje (o actor some para os outros). Futuro: locomoção agachada | `stealth_*` (futuro) | sim | flag 118 | ⏸ futuro |
| `INVULNERABLE` | Sem clipe (VFX) | — | — | flag 118 | — |
| `TELEPORT` / blink | Sem clipe no estado: a anim é a da skill | — | — | 123 | — |
| Golpe crítico recebido | Reação forte (recua um passo) | `hit_heavy` | não (0,5–0,8 s) | `bIsCrit` no evento de dano | 🟨 C++ e Manager prontos; sem clip usa o hit normal |
| `DODGE` / `BLOCK` (`CombatResultType`) | Esquiva / defesa | `dodge` / `block` | não | **a zone não envia hoje** (só miss) | ⏸ futuro (depende do servidor) |
| Miss / resist | Sem clipe (texto flutuante) | — | — | evento de dano | — |

Regras extras para esses clipes:
- **`rooted`:** pés e pélvis fixos e o tronco "puxando" para soltar. Ataques e skills tocam por cima (camada do tronco), então o clipe só precisa ter vida da cintura para baixo.
- **`knockback`/`pulled`:** in-place. O cliente desliza o personagem até o destino durante o clipe, então o clipe não pode andar sozinho. O impacto fica no frame 0–2 e a recomposição no fim.
- **`interrupted`/`hit_heavy`:** só tronco, como os hits. A perna do clipe só vale parado.

## 3) Situação atual por classe

| Estado | Barbarian (1) | Templar (2) | DarkMage (3) | Alchemist (4) | Assassin (5) | Martial (6) |
|--------|---------------|-------------|--------------|---------------|--------------|-------------|
| Idle | 🟨 Polyart MF_Idle | 🟨 Polyart MF_Idle | 🟨 MM_Idle | 🟨 MM_Idle | ❌ (padrão) | 🟨 Wukong Idle |
| Andar 4 dir. | 🟨 MF_Unarmed_Walk | 🟨 MF_Unarmed_Walk | 🟨 MF_Unarmed_Walk | 🟨 MF_Unarmed_Walk | ❌ (padrão) | ❌ (padrão) |
| Correr 4 dir. | 🟨 MF_Unarmed_Jog | 🟨 MF_Unarmed_Jog | 🟨 MF_Unarmed_Jog | 🟨 MF_Unarmed_Jog | ❌ (padrão) | ❌ (padrão) |
| Idle de combate | ✅ A_Barb_F_Idle_Combat | ❌ | 🟨 (usa o do Barbarian) | ❌ | ❌ | ❌ |
| Andar/correr combate | ❌ (usa o relaxado) | ❌ | ❌ | ❌ | ❌ | ❌ |
| Sacar / guardar | ✅ / ✅ | ❌ | ❌ | ❌ | ❌ | ❌ |
| Pulo (3) | ❌ (padrão MM_*) | ❌ | ❌ | ❌ | ❌ | ❌ |
| Stun | ❌ | ❌ | ❌ | ❌ | ❌ | ❌ |
| Hits | 🟨 (um é anim de morte) | 🟨 Wukong | ❌ | 🟨 (é recovery de ataque) | ❌ | 🟨 (recovery de ataque) |
| Morte | 🟨 MM_Death_Front_05 | ❌ (padrão) | ❌ (padrão) | 🟨 | ❌ (padrão) | 🟨 Wukong Death |
| Ataque básico | ✅ A/B | 🟨 Melee_Air_Attack | ❌ (path sem asset) | ❌ (path sem asset) | ❌ (path sem asset) | 🟨 Attack_A_Fast |

**Arma de cada classe:** só a do Barbarian está definida (machado de duas mãos). Antes de animar as outras, defina a arma de cada uma: ela muda idle, locomoção de combate, sacar/guardar e todos os golpes.

## 4) Skills (cast) por classe

`skills.cast_anim_path`: 16 por classe. A skill toca no `DefaultSlot`, então andando só o tronco anima.

### Barbarian (machado 2 mãos) — 7 próprias, 9 faltando/emprestadas
| Skill | Atual |
|-------|-------|
| Golpe da Ruína | ✅ A_Barb_F_RuinStrike |
| Pele Endurecida | 🟨 Cast_MSA |
| Investida Selvagem | 🟨 Attack_A_Fast (deslocamento a definir) |
| Sangue Quente | ❌ |
| Rugido de Guerra | ✅ A_Barb_F_WarCry |
| Pisotear | ❌ |
| Corte Dilacerante | ✅ A_Barb_F_RendingCut |
| Arremesso de Corrente | ❌ |
| Recuperação Instintiva | 🟨 Primary_Melee_D_Slow_REcovery_MSA |
| Retaliação Primitiva | ✅ A_Barb_F_PrimalRetaliation |
| Frenesi Carmesim | 🟨 Cast |
| Resistência Brutal | ❌ |
| Impacto Esmagador | 🟨 Primary_Melee_D_Slow (deslocamento a definir) |
| Caçada Implacável | 🟨 Primary_Melee_C_Slow_Recovery_MSA |
| Avatar da Ruína | ❌ |
| Ataque básico A/B | ✅ |

### Templar — 0 próprias (16 emprestadas)
Golpe Consagrado, Escudo de Voto, Desafio, Luz das Cinzas, Aura do Guardião, Passo Guardião, Julgamento, Barreira Rúnica, Oração de Campo, Marca do Juramento, Resistência Devota, Interposição, Chama do Voto, Escudo Inquebrável e Milagre das Cinzas são 🟨 (Wukong/MSA). Ataque básico 🟨.

### DarkMage — 0 próprias
- 🟨 CombatMagicAnims: Rajada de Névoa Carmesim, Marca Dimensional, Correntes Sombrias, Selo de Ruptura, Orbe da Corrupção, Abertura do Portal Menor.
- ❌: Eco Arcano, Mente Profunda, Reflexo do Véu, Dreno Carmesim, Convergência Rubicina, Torção da Realidade, Passo Entre Fendas, Colapso Arcano, Onda do Vazio.
- Ataque básico: ❌ (`AM_DMage_BasicAttack` não existe).

### Alchemist — 0 próprias
❌ todas as 15: Frasco Ácido, Elixir Ofensivo, Tônico de Campo, Elixir Defensivo, Gás Paralisante, Bomba Incendiária, Névoa Restauradora, Revestimento Protetor, Estimulante de Combate, Neutralizador, Ampola de Estabilização, Catalisador de Mana, Bomba Disruptiva, Preparação Antecipada, Protocolo de Sobrevivência. Ataque básico ❌.

### Assassin — 0 próprias
❌ todas as 15: Golpe nas Sombras, Passo Invisível, Lâmina Precisa, Ataque Duplo, Corte de Tendão, Sangramento Profundo, Reflexos Mortais, Caçador Noturno, Recuperação Sombria, Bomba de Fumaça, Execução, Olho do Predador, Passo Entre Golpes, Nervos Frios, Assassinato Perfeito. Ataque básico ❌.

### Martial — 0 próprias
Corte Técnico, Guarda Alta, Sequência Disciplinada, Passo Tático, Postura Precisa, Disciplina de Ferro, Golpe Quebrador, Ripostar, Respiração de Combate, Chute Giratório, Varredura, Execução Marcial, Ritmo de Guerra, Armadura Mental e Forma do Veterano são 🟨 (Wukong/MSA/Emote). Ataque básico 🟨.

> Várias skills de buff/passiva podem dividir 1 a 2 animações de "cast" por classe (ex.: postura, grito, concentração) em vez de 1 animação cada. Isso deve ser decidido classe a classe antes de animar.

## 5) Totais (por corpo F; o corpo M dobra a conta, se houver)

| Grupo | Por classe | 6 classes | Já próprias |
|-------|-----------|-----------|-------------|
| Locomoção relaxada (idle + 8) | 9 | 54 | 0 |
| Locomoção de combate (idle + 8) | 9 | 54 | 1 (Barbarian idle) |
| Sacar / guardar | 2 | 12 | 2 (Barbarian) |
| Ataque básico (A/B) | 2 | 12 | 2 (Barbarian) |
| Skills | 15 | 90 | 5 (Barbarian) |
| **Subtotal por classe** | **37** | **222** | **10** |
| Compartilhado por corpo: pulo (3), stun, hits (2), morte | 7 | 7 | 0 |
| Compartilhado por corpo: CC/status (`rooted`, `knockback`, `pulled`, `interrupted`, `hit_heavy`) | 5 | 5 | 0 |
| Futuro (depende do servidor): `dodge`, `block`, `silenced`, `stealth_*` | 2–11 | — | 0 |

**Ordem sugerida no Blender:**
1. O compartilhado do corpo F (pulo, stun, hits, morte, `rooted`, `knockback`, `pulled`, `interrupted`, `hit_heavy`): destrava a máquina inteira para todas as classes.
2. A locomoção de combate do Barbarian.
3. As skills restantes do Barbarian.
4. As demais classes, uma por vez, depois de definida a arma de cada uma.
