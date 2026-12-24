# GUIA — Guarda, parry e emboscada por classe: Templar, Martial e Assassin (A10, UE 5.6.1)

Cada classe pode ter guarda e parry próprios, por cima das Fórmulas. O Templar segura o escudo andando e bloqueia mais. Depois do parry, Templar e Martial ganham um **contra-golpe**; no Martial, o próximo básico ainda **pula para a última etapa do combo**. O **C++ já faz tudo**: no Editor não há nada novo (o contra-golpe acende o `CounterIcon` que já existe no `WBP_ActionStatus`).

## Objetivo

- **Templar:**
  - anda mais rápido com a guarda erguida (80% em vez dos 50% das Fórmulas);
  - bloqueia 15 pontos de % a mais e tem 40 ms a mais de janela de parry;
  - depois do parry, o próximo golpe em até 1,5 s ganha +50% de crítico.
- **Martial:**
  - 60 ms a mais de janela de parry;
  - depois do parry, o próximo golpe em até 1,5 s ganha +25% de crítico;
  - o próximo básico vai direto para a **última etapa do combo** (a mais forte).
- **Assassin:**
  - esquiva perfeita com 80 ms a mais de janela;
  - **emboscada:** atacar (básico ou skill hostil) quebrando a furtividade (skill 77, Passo Invisível) arma 1,5 s em que os golpes saem com **crítico garantido** e, pelas costas, +50% de dano. A janela cobre a ida do golpe e do projétil.
- As outras classes ficam com as Fórmulas (tudo 0).

### Protocolo

Nenhum opcode novo.

| Opcode | Mudança |
|--------|---------|
| Config da estamina/guarda | Agora vai **por player**, com a guarda da classe por cima (velocidade andando com a guarda e janela de parry). Formato igual |
| **166** GuardEvent | Evento `11` ParryCounter: o parry armou o contra-golpe. `durationMs` = janela. Cliente antigo ignora |

## Dados / Manager

**Manager → Classes**, grupo **"Guarda e parry da classe (combate action, A10)"**:

| Campo | Label | Templar | Martial |
|-------|-------|---------|---------|
| `classes.guard_move_speed_pct` | "Andar com a guarda (%, 0 = Fórmulas)" | 80 | 0 |
| `classes.block_reduction_bonus_pct` | "Bloqueio extra (+%)" | 15 | 0 |
| `classes.parry_window_bonus_ms` | "Janela de parry extra (ms)" | 40 | 60 |
| `classes.parry_counter_ms` | "Contra-golpe após parry (ms, 0 = sem)" | 1500 | 1500 |
| `classes.parry_counter_crit_pct` | "Crítico do contra-golpe (+%)" | 50 | 25 |
| `classes.parry_combo_skip` | "Parry pula para o fim do combo" | não | sim |

Assassin (mesmo grupo, bloco "Esquiva e emboscada"):

| Campo | Label | Assassin |
|-------|-------|----------|
| `classes.perfect_dodge_bonus_ms` | "Esquiva perfeita extra (ms)" | 80 |
| `classes.ambush_ms` | "Emboscada (ms, 0 = sem)" | 1500 |
| `classes.ambush_crit_pct` | "Crítico da emboscada (+%, 100 = garantido)" | 100 |
| `classes.ambush_back_damage_pct` | "Dano pelas costas na emboscada (+%)" | 50 |

Depois de salvar, o Manager manda o `reload_*`: a zone recarrega e reenvia o config para quem está na zone.

SQL (já rodado no banco local em 2026-12-24; idempotente, valores iniciais só na criação das colunas):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_action_class_guard.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_action_class_ambush.sql
```

---

## 0) Pré-requisitos

1. Compilar o editor (Live Coding serve: só arquivos alterados).
2. `zone_server` recompilado (já feito) e **reiniciado**.
3. PHP sincronizado com o WAMP (já feito).

---

## 1) Editor

Nada novo. O contra-golpe usa o `CounterIcon` do `WBP_ActionStatus` (o mesmo da esquiva perfeita).

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| `ActionVitals::ClassGuardTuning` / `withClassGuard` | `src/zone/ActionVitals.hpp` | Soma o bloqueio e a janela de parry da classe às Fórmulas; troca a velocidade com a guarda |
| `CombatCoreEngine::applyGuardToIncoming` | `src/zone/CombatCoreEngine.cpp` | Usa a guarda da classe; no parry arma o crítico (`counterCrits_`) e o pulo de combo, e manda o 166 evento 11 |
| `CombatCoreEngine::armAmbush` / `applyAmbushToHit` | `src/zone/CombatCoreEngine.cpp` | Quebrar a furtividade atacando arma a emboscada; cada golpe dentro dela soma o crítico e o dano pelas costas (`ActionVitals::applyAmbush`) |
| `CombatCoreEngine::notePerfectDodge` | `src/zone/CombatCoreEngine.cpp` | Janela da esquiva perfeita = Fórmulas + a da classe |
| `CombatCoreEngine::advanceBasicCombo` | `src/zone/CombatCoreEngine.cpp` | Com o pulo armado, o golpe é a última etapa do combo |
| `CombatCoreEngine::loadClassFury` | `src/zone/CombatCoreEngine.cpp` | Lê `classes.guard_*`/`parry_*` no reload e reenvia o config por player |
| `UUmbraGameInstance` | `UmbraEternumUE/Source/UmbraEternumUE/Core/UmbraGameInstance.cpp` | Evento 11 acende o `CounterIcon` pela janela |
| `UUmbraActionVitalsComponent` | `.../Components/UmbraActionVitalsComponent.cpp` | Anda na velocidade da guarda que veio no config (já era assim) |

---

## 3) QA (PIE com 2 players)

Player A = Templar; player B = Martial. Um mob que bate devagar (ou um bot da arena).

1. A ergue a guarda e anda: anda bem mais rápido que antes (80%).
2. A bloqueia um golpe: o dano que passa é menor que o de outra classe com a mesma guarda.
3. A apara (RMB logo antes do golpe): o `CounterIcon` acende. Bater em até 1,5 s: crítico mais frequente.
4. B apara e bate logo depois: o golpe sai como a **última etapa** do combo (animação e dano dela). O `CounterIcon` acende.
5. B espera mais de 1,5 s depois do parry: o combo volta ao normal.
6. Assassin: usar **Passo Invisível**, chegar pelas costas de um mob e bater: crítico com número grande (dano maior que pela frente). Bater de novo depois de 1,5 s: volta ao normal.
7. Assassin: dash bem no momento do golpe do mob, um pouco mais tarde que antes: ainda conta esquiva perfeita.
8. Manager: mudar `parry_counter_ms` do Templar para 0 e salvar. Sem reiniciar a zone, o parry não acende mais o ícone.

| Sintoma | Causa | Ação |
|---------|-------|------|
| Templar anda devagar com a guarda | Zone antiga ou coluna em 0 | Reiniciar a zone; conferir Manager → Classes |
| `CounterIcon` não acende no parry | `parry_counter_ms` 0 ou WBP sem `CounterIcon` | Conferir o Manager e o `WBP_ActionStatus` |
| Martial não pula o combo | Básico com uma etapa só (sem combo) | Conferir o combo do básico da classe (Manager → Skills) |
| Parry da classe igual ao das outras | `parry_window_bonus_ms` 0 | Ajustar no Manager |
| Emboscada sem crítico | Golpe chegou depois da janela (`ambush_ms`) ou a furtividade já tinha caído | Aumentar `ambush_ms`; conferir se o 104 da furtividade estava ativo |
