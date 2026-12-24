# GUIA — Derrubada como efeito de controle (KNOCKDOWN, UE 5.6.1)

A derrubada é um **efeito de controle** das skills, como STUN, ROOT, SLOW e KNOCKBACK. Tem chance, resistência e retorno decrescente próprios. **Não tem nada a ver com o equilíbrio**: o equilíbrio só faz cambalear (`GUIA_EQUILIBRIO_UE561.md`). **O C++ já resolve tudo.** Não há WBP novo nem Event Graph; o que fica com você são os valores no Manager e os clipes de animação.

## Objetivo

- **Efeito `KNOCKDOWN`** no `effects_json` de skills de player e de mob:
  - `chance_percent` (padrão 100);
  - `duration_ms` = tempo no chão (0 = padrão das Fórmulas, 1500 ms);
  - `resist_penetration`.
- **No chão:** não anda, não ataca, não conjura (o cast em curso é cancelado) e leva dano × "Dano no chão" (70%). Ao levantar: invulnerável por "I-frames ao levantar" (600 ms), com o ícone de i-frames sobre a cabeça.
- **Resistência:** `knockdown_resist` no alvo (itens, encantamentos, buffs, passivas e templates de NPC) e `knockdown_chance` no atacante. A fórmula é a mesma dos outros CCs.
- **Retorno decrescente:** categoria própria. A 2ª derrubada em 15 s dura metade; a 3ª vira imunidade. Não afeta o stun.
- **Chefe imune a CC** (`cc_immune`): não cai.
- **Ataque básico não derruba.** Só skill.
- **Protocolo:** sem opcode novo nem mudança de formato. O **118** continua com o bit 6 (no chão) e o bit 7 (i-frames), só que agora vêm do efeito, não do equilíbrio. O ícone de CC chega pelo **104** (`effectType` = `KNOCKDOWN`).

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| Efeito `KNOCKDOWN` | Manager → Skills (ou Skills de mob) → **Efeitos** → tipo **KNOCKDOWN** | Chance, "Duração (ms)" = tempo no chão, penetração de resistência |
| `npc_templates.knockdown_resist` | Manager → NPCs → template → **Resistências** → "Resist. derrubada (0–100)" | Chance de anular a derrubada |
| `knockdown_resist` / `knockdown_chance` | Stats de item, encantamento, buff (BUFF_STAT/DEBUFF_STAT) e passiva | Resistência / chance extra, em pontos (1 = 1%) |
| `combat_formula_settings.poise_knockdown_ms` | Manager → Fórmulas de combate → **Derrubada** → "No chão padrão (ms)" | Tempo no chão quando o efeito não tem duração (1500) |
| `combat_formula_settings.poise_getup_iframes_ms` | idem → "I-frames ao levantar (ms)" | 600 |
| `combat_formula_settings.poise_downed_damage_pct` | idem → "Dano no chão (%)" | 70 |

SQL (já rodado no banco de desenvolvimento em 2026-12-24; idempotente):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_knockdown_cc.sql
```

O script cria `npc_templates.knockdown_resist`. Na skill 13 (Impacto Esmagador), troca a flag antiga pelo efeito `KNOCKDOWN` (100%, 1500 ms) e volta o `poise_damage` ao padrão.

---

## 0) Pré-requisitos

1. `zone_server` recompilado e reiniciado.
2. PHP sincronizado com o WAMP (`scripts_main\sync_umbra_api_to_wamp.bat`).
3. Manager novo (`dotnet build tools/UmbraManagerWpf/UmbraManager.sln`).
4. UE recompilado. Há header alterado, então feche o editor e compile sem Live Coding.

## 1) Editor — animações

Nada novo para montar. A queda e o levantar usam os clipes que já existem no conjunto de animação (Manager → Classes / NPC → conjunto de animações):

| Chave | Quando toca | Sem clipe |
|-------|-------------|-----------|
| `knockdown` | Ao cair. Segura a última pose até levantar | `knockback` → `MM_HitReact_Front_Hvy_01` |
| `getup` | Ao levantar | Nada (volta à locomoção) |

Os mobs humanoides (`ABP_PlayerHumanoid`) já têm `A_Shared_F_Knockdown` / `A_Shared_F_Getup` no `anim_states_json` do template. A zone manda as chaves de reação do template no fim do `NpcSpawnNotify` (ver §4), e o cliente carrega esses clipes no mob ao surgir. Antes disso só os bots (conjunto da classe) tocavam a queda. Os bonecos de treino (`dummy_treino`, `dummy_upado`) não têm, então neles a queda aparece só como o tranco de acerto.

**Ícone:** provisório `T_CC_Knockback`. Quando houver um ícone próprio, importe como `/Game/Widgets/UI/Status/Source/T_CC_Knockdown` e me avise para trocar o mapa em `UmbraGameInstance::ResolveEffectTypeIcon`.

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Tipo | `src/services/SkillTypes.hpp`, `SkillService.cpp` | `EffectType::KNOCKDOWN`; stats `knockdownResist` / `knockdownChance` |
| Stats | `StatKeyMapping.hpp`, `CharacterStateLoader.cpp`, `NpcManager.cpp` | `knockdown_resist` / `knockdown_chance` de itens, buffs e template de NPC |
| Aplicação | `CombatCoreEngine.cpp` (caminho genérico de CC) | Chance × resistência, chefe imune, retorno decrescente (categoria 4), cancela o cast, aplica o debuff (no chão = sem agir, como o stun) |
| Estado no chão | `CombatCoreEngine::startKnockdownState` + `PoiseRules::startKnockdown` | No chão por `duration_ms` e depois i-frames; bits 6/7 do 118; dano no chão; `tickPoise` avisa ao levantar |
| Equilíbrio | `CombatCoreEngine::applyPoiseHit` | Quebrou = só cambaleio |
| Animação | `Core/UmbraGameInstance.cpp` (`PresentPoiseTransition`), `Animation/UmbraNpcAnimInstance.cpp` | Toca `knockdown`, segura a pose e toca `getup`; log `[UmbraGameInstance] 118 estado: ... (derrubada)` |
| Clipes do mob | `NpcManager.cpp` (`parseAnimStatesJson`), `Actors/UmbraNpcCharacter.cpp` (`SetReactionAnimsJson`), `UmbraNpcAnimInstance::ApplyReactionClipsJson` | Chaves de reação do template chegam no spawn e entram no anim instance do mob, sem mexer na locomoção |
| Acerto no chão | `Actors/UmbraNpcCharacter.cpp`, `Components/UmbraCombatComponent.cpp` | O acerto (103/92) não toca por cima da queda (`IsKnockedDown`) |
| HUD | `Core/UmbraGameInstance.cpp`, `UI/UmbraBuffLabelHelper.cpp` | Ícone e nome "Derrubado" no CC; descrição da skill "Derruba o alvo por X s" |

> **Não** adicione lógica no Event Graph.

## 3) Protocolo

### Opcode 100 (`NpcSpawnNotify`): campo trailing novo

| Campo | Tipo | Observação |
|-------|------|------------|
| `reactionAnimsJson` | `u16` + UTF-8, até 4096 B | **Trailing**, depois do `spawnAnimPath`. JSON só com as chaves `stun`, `rooted`, `knockback`, `pulled`, `interrupted`, `hit_heavy`, `stagger`, `knockdown`, `getup`, `parried`, `parry`, `guard_idle`, `guard_walk`, `guard_block` e `guard_break`. Frame antigo = vazio = padrões do Manequim |

Servidor: `src/zone/MovementProtocol.hpp` (`NpcSpawnPayload::reactionAnimsJson`, `kNpcReactionAnimsJsonMax`), `NpcManager::parseAnimStatesJson`. Passou de 4096 B: a zone não manda e avisa no log (`clipes de reação passam de`).
Cliente: `UUmbraGameInstance` (parse do NpcSpawnNotify) → `AUmbraNpcCharacter::SetReactionAnimsJson`.

## 4) QA (PIE com 2 players + mobs humanoides)

1. **Queda no mob:** use a skill 13 · Impacto Esmagador num Goblin ou Mob_Chase. O mob cai, fica no chão 1,5 s, levanta e não anda nem ataca nesse tempo. No Output Log aparece `118 estado: ... (derrubada)` e depois `(levantar)`.
2. **Dano durante a queda:** bata no mob caído. O número aparece com 70% do dano e o mob continua no chão (não levanta com o tranco de acerto).
3. **Resistência:** template com "Resist. derrubada" 100 → não cai. Com 50 → cai mais ou menos metade das vezes.
4. **Retorno decrescente:** derrube o mesmo mob 3 vezes em 15 s. A 2ª dura metade e a 3ª mostra "Imune".
5. **Chefe imune a CC:** não cai.
6. **Equilíbrio separado:** golpes normais fazem o mob **cambalear**, nunca cair.
7. **PvP (duelo):** P1 derruba P2 com a skill 13. P2 vê o ícone de CC e não consegue andar até levantar; ao levantar fica 0,6 s invulnerável.

| Sintoma | Causa | Ação |
|---------|-------|------|
| Cai na zone, mas só o tranco de acerto na tela | NPC sem clipe `knockdown` (ex.: bonecos de treino), ou zone/UE antigos sem o campo trailing do spawn | Cadastrar `knockdown`/`getup` no `anim_states_json` do template; reiniciar a zone e recompilar o UE |
| Nada acontece e o log da zone não mostra `derrubada (KNOCKDOWN)` | Skill sem o efeito, resistência alta, retorno decrescente ou chefe | Conferir o efeito na skill e o "Resist. derrubada" |
| `118 estado` não aparece no Output Log | UE antigo | Rebuild do editor |
| Levanta logo depois de cair | Clipe `knockdown` com loop ou terminando em pé | Clipe sem loop terminando deitado |
| Mob caído continua atacando | Zone antiga | Reiniciar a zone |
