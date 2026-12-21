# GUIA — VFX das skills: método e convenções (UE 5.6.1)

Como os efeitos Niagara das skills são montados, nomeados e ligados ao banco. Vale para as 6 classes. O C++ já toca os três campos de VFX da skill e decide onde o efeito nasce pelo **sufixo do nome do sistema**. Não há Blueprint nem Graph.

Barbarian: `GUIA_VFX_BARBARIAN_UE561.md`. As outras 5 classes estão na §9 deste guia.

## Objetivo

- Toda skill ativa tem efeito próprio e **contido**: lê bem em combate sem cobrir a tela.
- O impacto aparece no frame do golpe da animação.
- Opcodes: **97** (cast de skill) e **99** (ataque básico). Os dois já levam `vfx_path`/`hit_vfx_path`. O protocolo não muda.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `skills.vfx_path` | Manager → **Skills** → VFX | Nasce no conjurador assim que o cast começa |
| `skills.hit_vfx_path` | Manager → **Skills** → Hit VFX | Nasce no alvo depois de `cast_time_ms` (alvo 0 = no conjurador). No básico, depois de 300 ms |
| `skills.buff_vfx_path` | Manager → **Skills** → Buff VFX | Loop preso a quem tem o buff **ou debuff** (player ou NPC) enquanto durar |
| `skills.projectile_vfx_path` | Manager → **Skills** → mira | Loop que voa com o projétil das skills `aim_mode` 6 (opcode 148). Vazio = projétil invisível |
| `basic_attacks.vfx_path` | (só SQL) | Base do básico; `skills.vfx_path` vazio **não** a sobrescreve |

Formato do valor: soft path completo, `/Game/VFX/<Classe>/NS_X.NS_X`.

SQL por classe (um script por classe, idempotente):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\set_skill_vfx_<classe>.sql
```

Depois: Manager → **reload_skills** (recarrega skills, cache de paths e `basic_attacks` sem reiniciar a zone).

---

## 0) Pré-requisitos

1. Rebuild do módulo `UmbraEternumUE` (mudou `Core/UmbraGameInstance.cpp`: anexo por sufixo).
2. Assets da classe em `/Game/VFX/<Classe>/`.
3. SQL da classe aplicado + `reload_skills`.

---

## 1) Onde o efeito nasce: sufixo do nome

| Sufixo do sistema | Onde nasce | Exemplo |
|---|---|---|
| (nenhum) | Centro do personagem (~90 cm do chão), solto no mundo | `NS_Barb_RuinStrike_Hit` |
| `_Ground` | Nos pés (base da cápsula), solto no mundo | `NS_Barb_Stomp_Ground` |
| `_HandR` | Preso ao socket `HandGrip_R`, segue a mão | `NS_DMage_Orb_HandR` |
| `_HandL` | Preso ao socket `HandGrip_L` | `NS_Alch_Flask_HandL` |
| `_Weapon` | Preso ao socket da arma principal da classe (`anim_set_json.sockets`, guardada ou na mão) | `NS_Tmpl_Blade_Weapon` |

Se o personagem não tiver o socket, o efeito cai no comportamento sem sufixo (log Verbose `Socket ... ausente`).

**Onde nasce o `hit_vfx_path`** (conforme o `aim_mode` da skill):

| aim_mode | Onde o hit nasce |
|---|---|
| 0 alvo | No alvo (alvo 0 = no conjurador) |
| 1 área no chão / 7 salto | No **ponto mirado**, descido até o chão por trace |
| 3 linha / 5 cone, sem alvo | À frente do conjurador, na direção da mira (meio da forma, até 2,5 m) |
| 6 projétil | **Não usar hit**: o alvo pode ser 0 e o efeito sairia no conjurador. Usar `projectile_vfx_path` |
| 2 área em si / 4 investida | No alvo, ou no conjurador (que já está no ponto) |

## 2) Tempo do impacto

| Skill | Como o impacto acerta o frame do golpe |
|---|---|
| Com cast (`cast_time_ms` > 0) | O `cast_time_ms` já é o frame do impacto da animação (30 fps). `hit_vfx_path` nasce nessa hora |
| Instantânea (`cast_time_ms` = 0) | O atraso fica **dentro do Niagara**: `SpawnBurst_Instantaneous` → **Spawn Time** (ex.: 0,3 s) |
| Ataque básico | O hit nasce aos 300 ms (fixo na zone). O sistema do básico usa **Spawn Time = 0** |
| `vfx_path` de skill com cast longo | O sistema atrasa a parte principal com **Spawn Time** (ex.: Rugido de Guerra: anel aos 1,0 s) |

## 3) Como os sistemas são montados

Cada sistema é uma **composição de emissores copiados dos pacotes** do projeto (`/Game/Free_Magic/`, `/Game/Free_Spells/`), com cor, escala e quantidade reduzidas. As curvas e os materiais do pacote vêm junto.

| Peça | Emissor de origem | Uso típico |
|---|---|---|
| Faíscas | `NS_Free_Magic_Hit1` → Sparks1 | Impacto de arma |
| Clarão | `NS_Free_Magic_Hit1` → Flash | Ponto do golpe |
| Poeira | `NS_Free_Spells_Shockwave` → Smoke | Chão, investida |
| Rachadura / onda | `NS_Free_Spells_Shockwave` ou `_Explosion` → Crack / Wave | Golpe no chão |
| Brasas subindo (loop) | `NS_Free_Spells_Aura_Fire` → Sparks1 | Auras de buff |
| Lascas de chama | `NS_Free_Spells_Buff_Fire` → Sparks2 | Cura, explosão de buff |
| Projétil (loop parado + rastro) | `NS_Free_Magic_Projectile1_Base` (sistema inteiro) | `projectile_vfx_path` |

**Classes 2–6:** cada sistema é uma **cópia de um dos 17 do Barbarian** (ou do projétil acima) com outra cor (`User.Color_*`) e, às vezes, outra escala. A §9 diz de qual modelo cada um saiu, para que um ajuste feito num modelo possa ser repetido nas cópias.

## 4) Ajuste à mão (sem script)

Abrir o sistema → painel **User Parameters** (canto esquerdo):

| Parâmetro | Efeito |
|---|---|
| `User.Scale_All` | Tamanho do efeito inteiro |
| `User.Scale_<Emissor>` | Tamanho de uma peça (Sparks, Wave, Smoke...) |
| `User.Color_<Emissor>` | Cor (valores acima de 1 = brilho/HDR) |
| `User.Shape_<Emissor>` | Raio de onde as partículas nascem |
| `User.Velocity_<Emissor>` | Velocidade das partículas |

No stack de cada emissor: **SpawnBurst_Instantaneous → Spawn Count / Spawn Time**, **Spawn Rate** (auras) e **Initialize Particle → Lifetime Min/Max**. **Save** e testar no PIE.

> Auras de brasa: o módulo *Scale Sprite Size By Speed* encolhe partícula lenta. Baixar Velocity **e** Scale juntos deixa o efeito invisível. Manter Velocity ≥ 0,65 e Scale ≥ 0,8.

---

## 5) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| `SpawnSkillNiagaraAtActor` | `Source/UmbraEternumUE/Core/UmbraGameInstance.cpp` | Carrega o soft path; sufixo `_HandR`/`_HandL`/`_Weapon` → `SpawnSystemAttached` no socket do mesh; `_Ground` → pés; senão, no centro do ator |
| `SpawnSkillNiagaraAtPoint` | idem | Hit num ponto do mundo: trace até o chão; sem `_Ground`, sobe 90 cm |
| `PlaySkillCastVfx` | idem | `vfx_path` na hora; `hit_vfx_path` após `cast_time_ms` no alvo ou no ponto (§1). Timer por conjurador, cancelado pelo opcode 122 |
| Opcode 97 (handler) | idem | Lê o trailing de mira: `aim_mode` 1/7 → ponto mirado; 3/5 sem alvo → ponto à frente |
| `AUmbraSkillProjectileActor` | `Actors/UmbraSkillProjectileActor.cpp` | Toca o `projectile_vfx_path` em loop e voa até o fim do 148 |
| `UUmbraPersistentVfxComponent` | `Components/UmbraPersistentVfxComponent.cpp` | `buff_vfx_path` preso ao corpo enquanto o buff durar |
| Zone | `src/zone/CombatCoreEngine.cpp` | Lê os paths do banco (cache recarregado por `reload_skills`) e envia nos opcodes 97/99 |

> **Não** adicione lógica no Event Graph.

## 6) QA (PIE)

PIE com **Number of Players ≥ 2**.

| Cenário | Esperado |
|---------|----------|
| Usar cada skill ativa | Efeito aparece no frame do golpe, sem cobrir o personagem |
| Ver o outro player usando | Mesmo efeito no remoto |
| Buff | Aura enquanto dura; some ao acabar |
| Cast interrompido | O hit não aparece (o `vfx_path` inicial já pode ter saído) |
| Sistema com sufixo de mão/arma | Efeito acompanha a mão/arma durante o golpe |

## 7) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Nada aparece; log `Niagara skill nao carregou` | Path errado ou sem `.NS_X` no fim | Corrigir o path no Manager → **reload_skills** |
| Efeito antigo continua | Zone não recarregou | Manager → **reload_skills** |
| Impacto atrasado no básico | Sistema do básico com Spawn Time > 0 | Zerar Spawn Time (o hit já sai aos 300 ms) |
| Efeito com sufixo `_HandR` nasce no peito | Socket ausente no skeleton | Conferir `HandGrip_R`/`HandGrip_L` no skeleton da classe |
| Aura sumiu depois de ajuste | Velocity/Scale baixos demais (ver §4) | Subir Velocity e Scale |

## 8) Referência de código

- Cliente: `UmbraEternumUE/Source/UmbraEternumUE/Core/UmbraGameInstance.cpp` (`SpawnSkillNiagaraAtActor`, `PlaySkillCastVfx`)
- Servidor: `src/zone/CombatCoreEngine.cpp` (`preloadSkillAnimPaths`, `loadBasicAttacks`, `reloadSkills`)
- SQL: `www/umbra_api/scripts/set_skill_vfx_<classe>.sql`

## 9) Classes 2–6: sistemas por skill

Colunas: **V** = `vfx_path`, **H** = `hit_vfx_path`, **B** = `buff_vfx_path`, **P** = `projectile_vfx_path`. Modelo = de qual sistema do Barbarian (prefixo `NS_Barb_`) ou do pacote a cópia saiu. Passivas ficam sem VFX. O básico de todas usa só **H** (`NS_<Pref>_BasicHit`, modelo `BasicHit`).

### Templar — `/Game/VFX/Templar/` (dourado e brasa)

| Skill | V | H | B | Modelo |
|---|---|---|---|---|
| Golpe Consagrado | — | `NS_Tmpl_HolyStrike_Hit` | — | RuinStrike_Hit |
| Escudo de Voto | — | `NS_Tmpl_VowShield_Hit` | `NS_Tmpl_VowShield_Buff` | Recovery_Hit / WarCry_Buff |
| Desafio | `NS_Tmpl_Challenge_Ground` | — | — | Stomp_Ground |
| Luz das Cinzas | — | `NS_Tmpl_AshLight_Ground` | — | CrushingImpact_Ground |
| Aura do Guardião | `NS_Tmpl_GuardianAura_Ground` | — | `NS_Tmpl_GuardianAura_Buff` | WarCry_Ground / WarCry_Buff |
| Passo Guardião | `NS_Tmpl_GuardianStep_Ground` | — | — | WildCharge_Ground |
| Julgamento | — | `NS_Tmpl_Judgment_Ground` | — | Avatar_Burst_Ground (escala 0,65) |
| Barreira Rúnica | — | `NS_Tmpl_RunicBarrier_Hit` | `NS_Tmpl_RunicBarrier_Buff` | Recovery_Hit / Avatar_Aura |
| Oração de Campo | `NS_Tmpl_Prayer_Cast` | `NS_Tmpl_Prayer_Hit` | — | Recovery_Cast / Recovery_Hit |
| Marca do Juramento | — | `NS_Tmpl_VowMark_Hit` | `NS_Tmpl_VowMark_Debuff` | BasicHit / WarCry_Buff |
| Interposição | `NS_Tmpl_Interpose` | — | — | Retaliation |
| Chama do Voto | `NS_Tmpl_VowFlame_Ground` | — | `NS_Tmpl_VowFlame_Buff` | WarCry_Ground / WarCry_Buff |
| Milagre das Cinzas | `NS_Tmpl_Miracle_Charge_Ground` | `NS_Tmpl_Miracle_Burst_Ground` | — | Avatar_Charge / Avatar_Burst |

### DarkMage — `/Game/VFX/DarkMage/` (carmesim e roxo do vazio)

| Skill | V | H | B / P | Modelo |
|---|---|---|---|---|
| Rajada de Névoa Carmesim | `NS_DMage_Charge_HandL` | — | P `NS_DMage_CrimsonMist_Proj` | Recovery_Cast / Projectile1_Base |
| Marca Dimensional | — | `NS_DMage_Mark_Hit` | B `NS_DMage_Mark_Debuff` | BasicHit / WarCry_Buff |
| Correntes Sombrias | — | — | P `NS_DMage_Chains_Proj` | Projectile1_Base |
| Selo de Ruptura | — | `NS_DMage_Seal_Hit` | B `NS_DMage_Seal_Debuff` | RendingCut_Hit / WarCry_Buff |
| Orbe da Corrupção | `NS_DMage_Charge_HandL` | `NS_DMage_CorruptionOrb_Ground` | — | CrushingImpact_Ground |
| Dreno Carmesim | — | `NS_DMage_Drain_Hit` | — | Frenzy_Burst |
| Convergência Rubicina | — | `NS_DMage_Convergence_Hit` | B `NS_DMage_Convergence_Aura` | Recovery_Hit / Frenzy_Aura |
| Torção da Realidade | — | `NS_DMage_Twist_Hit` | B `NS_DMage_Twist_Debuff` | RendingCut_Hit / Avatar_Aura |
| Passo Entre Fendas | `NS_DMage_RiftStep` | — | — | Frenzy_Burst |
| Colapso Arcano | `NS_DMage_Charge_HandL` | `NS_DMage_Collapse_Ground` | — | Avatar_Burst_Ground (0,7) |
| Onda do Vazio | `NS_DMage_VoidWave_Ground` | — | — | Stomp_Ground |
| Abertura do Portal Menor | `NS_DMage_Portal_Charge_Ground` | `NS_DMage_Portal_Burst_Ground` | — | Avatar_Charge / Avatar_Burst |

`NS_DMage_Charge_HandL` é o primeiro sistema preso à mão (socket `HandGrip_L`).

### Alchemist — `/Game/VFX/Alchemist/` (uma cor por frasco)

| Skill | V | H | B / P | Cor |
|---|---|---|---|---|
| Frasco Ácido | — | — | P `NS_Alch_Acid_Proj` | verde-ácido |
| Elixir Ofensivo | — | `NS_Alch_OffElixir_Hit` | B `NS_Alch_OffElixir_Buff` | laranja-vermelho |
| Tônico de Campo | — | `NS_Alch_Tonic_Hit` | — | verde-água |
| Elixir Defensivo | — | `NS_Alch_DefElixir_Hit` | B `NS_Alch_DefElixir_Buff` | azul-aço |
| Gás Paralisante | — | `NS_Alch_Gas_Ground` | — | amarelo-esverdeado |
| Bomba Incendiária | — | `NS_Alch_Fire_Ground` | — | fogo |
| Névoa Restauradora | `NS_Alch_Mist_Ground` | — | — | verde-água |
| Revestimento Protetor | — | `NS_Alch_Coat_Hit` | B `NS_Alch_Coat_Buff` | âmbar |
| Estimulante de Combate | — | `NS_Alch_Stim_Hit` | B `NS_Alch_Stim_Buff` | rosa-vermelho |
| Neutralizador | — | `NS_Alch_Neutralizer_Hit` | — | branco-ciano |
| Ampola de Estabilização | — | `NS_Alch_Stab_Hit` | B `NS_Alch_Stab_Buff` | amarelo claro |
| Catalisador de Mana | — | `NS_Alch_Catalyst_Hit` | B `NS_Alch_Catalyst_Buff` | azul |
| Bomba Disruptiva | — | `NS_Alch_Disrupt_Ground` | B `NS_Alch_Disrupt_Debuff` | magenta |
| Protocolo de Sobrevivência | `NS_Alch_Protocol_Charge_Ground` | `NS_Alch_Protocol_Burst_Ground` | — | verde-água |

Modelos: `_Hit` dos frascos = Recovery_Hit; `_Buff` = WarCry_Buff (Stim = Frenzy_Burst/Frenzy_Aura); Gás = WildCharge_Ground; Fogo = Stomp_Ground; Névoa = WarCry_Ground; Disruptiva = CrushingImpact_Ground.

### Assassin — `/Game/VFX/Assassin/` (fumaça roxa escura e sangue)

| Skill | V | H | B / P | Modelo |
|---|---|---|---|---|
| Golpe nas Sombras | `NS_Assn_ShadowStrike_Ground` | `NS_Assn_ShadowStrike_Hit` | — | WildCharge / RendingCut_Hit |
| Passo Invisível | `NS_Assn_Vanish` | — | — | Frenzy_Burst |
| Lâmina Precisa | — | — | P `NS_Assn_Blade_Proj` | Projectile1_Base |
| Ataque Duplo | — | `NS_Assn_DoubleAttack_Hit` | — | RendingCut_Hit |
| Corte de Tendão | — | `NS_Assn_TendonCut_Hit` | — | RendingCut_Hit |
| Sangramento Profundo | — | `NS_Assn_Bleed_Hit` | B `NS_Assn_Bleed_Debuff` | BasicHit / Frenzy_Aura |
| Reflexos Mortais | `NS_Assn_Reflex` | — | — | Retaliation |
| Bomba de Fumaça | `NS_Assn_SmokeBomb_Ground` | — | — | WildCharge_Ground |
| Execução | — | `NS_Assn_Execution_Hit` | — | RuinStrike_Hit |
| Olho do Predador | — | `NS_Assn_PredatorEye_Hit` | B `NS_Assn_PredatorEye_Buff` | Recovery_Hit / WarCry_Buff |
| Passo Entre Golpes | `NS_Assn_StepBetween` | — | B `NS_Assn_StepBetween_Buff` | Frenzy_Burst / Frenzy_Aura |
| Assassinato Perfeito | — | `NS_Assn_PerfectKill_Ground` | — | Avatar_Burst_Ground (0,6) |

### Martial — `/Game/VFX/Martial/` (chi azul-claro e impacto dourado)

| Skill | V | H | B | Modelo |
|---|---|---|---|---|
| Corte Técnico | — | `NS_Mart_TechCut_Hit` | — | RendingCut_Hit |
| Guarda Alta | — | `NS_Mart_HighGuard_Hit` | `NS_Mart_HighGuard_Buff` | Recovery_Hit / WarCry_Buff |
| Sequência Disciplinada | — | `NS_Mart_Sequence_Hit` | — | RuinStrike_Hit |
| Passo Tático | `NS_Mart_TacticalStep_Ground` | — | — | WildCharge_Ground |
| Golpe Quebrador | — | `NS_Mart_Breaker_Ground` | — | CrushingImpact_Ground |
| Ripostar | `NS_Mart_Riposte` | — | — | Retaliation |
| Respiração de Combate | `NS_Mart_Breath_Cast` | `NS_Mart_Breath_Hit` | — | Recovery_Cast / Recovery_Hit |
| Chute Giratório | `NS_Mart_SpinKick_Ground` | — | — | Stomp_Ground (rachadura 0,5) |
| Varredura | `NS_Mart_Sweep_Ground` | — | — | WildCharge_Ground (0,3 s) |
| Execução Marcial | — | `NS_Mart_Execution_Ground` | — | Avatar_Burst_Ground (0,6) |
| Ritmo de Guerra | — | `NS_Mart_Rhythm_Hit` | `NS_Mart_Rhythm_Aura` | Frenzy_Burst / Frenzy_Aura |
| Forma do Veterano | `NS_Mart_Veteran_Charge_Ground` | `NS_Mart_Veteran_Burst_Ground` | `NS_Mart_Veteran_Aura` | Avatar_Charge / Burst / Aura |

SQL (rodar todos; depois **reload_skills**):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\set_skill_vfx_templar.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\set_skill_vfx_darkmage.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\set_skill_vfx_alchemist.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\set_skill_vfx_assassin.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\set_skill_vfx_martial.sql
```

**Fim do guia.**
