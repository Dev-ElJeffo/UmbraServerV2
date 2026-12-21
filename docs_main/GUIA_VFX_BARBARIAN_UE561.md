# GUIA — VFX das skills da Barbarian (UE 5.6.1)

17 sistemas Niagara novos em `/Game/VFX/Barbarian/`, refeitos do zero com efeitos contidos: brasa laranja, carmesim escuro e poeira de terra. Os 18 sistemas antigos foram apagados. Método, sufixos e ajuste à mão: `GUIA_VFX_SKILLS_UE561.md`.

**Piloto do kit (malha + erosão):** 12 dos 17 sistemas ganharam peças próprias do kit (`/Game/VFX/Lib/`, ver `GUIA_VFX_SKILLS_UE561.md` §3.1): corte em arco nos golpes, onda e rachadura incandescentes no chão, coluna de chama nos buffs e funil na carga do Avatar. O clarão, a onda e a rachadura genéricos do pacote foram **desligados** onde o kit os substitui (continuam no sistema, só com o emissor desmarcado). Os nomes não mudaram, então o banco não precisa de SQL novo.

## Objetivo

- Cada skill ativa tem impacto próprio; buffs têm aura discreta de brasas.
- O impacto sai no frame do golpe da animação (`cast_time_ms` ou Spawn Time no Niagara).
- Opcodes **97**/**99**: sem mudança.

## Dados / Manager

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\set_skill_vfx_barbarian.sql
```

Depois: Manager → **reload_skills**. O script também limpa `basic_attacks.vfx_path` da classe 1 (o path antigo não existia).

---

## 0) Pré-requisitos

1. Rebuild do módulo `UmbraEternumUE`.
2. SQL acima + **reload_skills**.

## 1) Paths por skill

Prefixo de todos: `/Game/VFX/Barbarian/` (valor completo: `/Game/VFX/Barbarian/NS_X.NS_X`).

| ID | Skill | ct (ms) | `vfx_path` (conjurador) | `hit_vfx_path` (alvo) | `buff_vfx_path` |
|---|---|---|---|---|---|
| 91 | Ataque Básico | hit 300 | — | `NS_Barb_BasicHit` | — |
| 1 | Golpe da Ruína | 500 | — | `NS_Barb_RuinStrike_Hit` | — |
| 3 | Investida Selvagem | 0 | `NS_Barb_WildCharge_Ground` | — | — |
| 5 | Rugido de Guerra | 1000 | `NS_Barb_WarCry_Ground` | — | `NS_Barb_WarCry_Buff` |
| 6 | Pisotear | 0 | `NS_Barb_Stomp_Ground` | — | — |
| 7 | Corte Dilacerante | 300 | — | `NS_Barb_RendingCut_Hit` | — |
| 8 | Arremesso de Corrente | 0 | — | — (projétil: `NS_Barb_ChainThrow_Proj`) | — |
| 9 | Recuperação Instintiva | 1500 | `NS_Barb_Recovery_Cast` | `NS_Barb_Recovery_Hit` | — |
| 10 | Retaliação Primitiva | 0 | `NS_Barb_Retaliation` | — | — |
| 11 | Frenesi Carmesim | 500 | — | `NS_Barb_Frenzy_Burst` | `NS_Barb_Frenzy_Aura` |
| 13 | Impacto Esmagador | 800 | — | `NS_Barb_CrushingImpact_Ground` | — |
| 15 | Avatar da Ruína | 2000 | `NS_Barb_Avatar_Charge_Ground` | `NS_Barb_Avatar_Burst_Ground` | `NS_Barb_Avatar_Aura` |
| 2, 4, 12, 14 | Passivas | — | — | — | — |

## 2) O que cada sistema é

| Sistema | Peças ativas (kit em **negrito**) | Desligado | Spawn Time | Visual |
|---|---|---|---|---|
| `NS_Barb_BasicHit` | **Slash** (0,75; vida 0,25 s) + Sparks1 | Flash | 0 | Corte curto de brasa + faíscas |
| `NS_Barb_RuinStrike_Hit` | **Slash** (1,3) + Sparks1 + Smoke | Flash | 0 | Corte largo de brasa que se desfaz em fissuras |
| `NS_Barb_WildCharge_Ground` | **KitRing** (0,9, cor de terra) + Smoke | — | 0 | Anel de poeira nos pés |
| `NS_Barb_WarCry_Ground` | **KitRing** (2,0) + Smoke | Wave | 1,0 s | Onda de brasa ~2 m |
| `NS_Barb_WarCry_Buff` | Sparks1 (Aura_Fire), loop | — | — | Poucas brasas subindo |
| `NS_Barb_Stomp_Ground` | **KitCrack** (1,3) + **KitRing** (1,6) + Smoke | Crack, Wave | 0,3 s | Rachadura incandescente + onda |
| `NS_Barb_RendingCut_Hit` | **Slash** (1,0, carmesim) + Sparks1 | Flash | 0 | Corte carmesim + faíscas |
| `NS_Barb_ChainThrow_Hit` | Sparks1 (Hit1) | — | 0,3 s | Reserva, fora do banco |
| `NS_Barb_ChainThrow_Proj` | Projectile1_Base (pacote) | — | loop | Projétil metálico com rastro |
| `NS_Barb_Retaliation` | **Slash** (1,1) + Sparks1 | Flash | 0,3 s | Contra-golpe em arco |
| `NS_Barb_Recovery_Cast` | Sparks1 (Aura_Fire), 1,5 s | — | — | Brasas durante o cast |
| `NS_Barb_Recovery_Hit` | **KitPillar** (0,55, quente e baixo) + Sparks2 + Flash | — | 0 | Coluna curta de chama |
| `NS_Barb_Frenzy_Burst` | **KitPillar** (0,6, carmesim) + Sparks1 + Smoke | — | 0 | Estouro carmesim em coluna |
| `NS_Barb_Frenzy_Aura` | Sparks1 (Aura_Fire), loop | — | — | Brasas carmesim |
| `NS_Barb_CrushingImpact_Ground` | **KitCrack** (1,2) + **KitRing** (1,4) + Sparks1 + Smoke | Crack, Wave | 0 | Rachadura + onda + faíscas |
| `NS_Barb_Avatar_Charge_Ground` | **KitSwirl** (0,8; 2 s) + Sparks1 + Smoke | — | — | Funil de brasa girando + fumaça |
| `NS_Barb_Avatar_Burst_Ground` | **KitCrack** (2,0) + **KitRing** (2,2) + **KitPillar** (1,0) + Smoke + Sparks1 + Flash | Wave, Crack | 0 | Explosão ~2 m com coluna |
| `NS_Barb_Avatar_Aura` | Sparks1 + Sparks2 (Aura_Fire), loop | — | — | Brasas + lascas de chama |

Os números entre parênteses são o `User.<Peça>_Scale`. Auras e o projétil continuam só com peças do pacote (o kit é de burst).

Ajuste à mão: **User Parameters** (`User.Scale_All`, `User.Color_*`, `User.Scale_*` do pacote; `User.Slash_*`, `User.Ring_*`, `User.Crack_*`, `User.Pillar_*`, `User.Swirl_*` do kit), ver `GUIA_VFX_SKILLS_UE561.md` §3.1 e §4.

---

## 3) O que o C++ já faz (não precisa de Graph)

Ver `GUIA_VFX_SKILLS_UE561.md` §5. Nenhum sistema da Barbarian usa sufixo de mão/arma; os `_Ground` nascem nos pés.

## 4) QA (PIE)

PIE com **Number of Players ≥ 2**, Barbarian contra um NPC e o outro player olhando.

| Cenário | Esperado |
|---------|----------|
| Básico A/B | Faísca pequena no alvo no golpe (~0,3 s) |
| Golpe da Ruína / Corte / Impacto | Impacto no frame do golpe, sem atraso perceptível |
| Pisotear / Investida | Efeito nos pés, não no peito |
| Rugido / Frenesi / Avatar | Efeito do cast + aura enquanto o buff dura; aura some ao acabar |
| Arremesso de Corrente | Projétil metálico voando até o fim do alcance ou o alvo |
| Remoto | Mesmos efeitos vistos pelo outro player |

## 5) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Efeitos antigos (`NS_Barb_HeavyImpact_Ground`...) no log | SQL não rodou ou zone sem reload | Rodar o SQL → **reload_skills** |
| Rugido de Guerra com veneno verde | `buff_vfx_path` antigo (`NS_Poison`) | Rodar o SQL |
| Warning `VFX_BasicHit_Physical` | `basic_attacks.vfx_path` antigo | Rodar o SQL (limpa) → **reload_skills** |
| Efeito forte demais | Gosto | Baixar `User.Scale_All` ou o Spawn Count do emissor |

**Fim do guia.**
