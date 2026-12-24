# GUIA — Resistência e chance próprias de cada controle (UE 5.6.1)

Cada controle (CC) agora tem a **sua** resistência (no alvo) e a **sua** chance extra (no atacante). Antes, knockback e puxão usavam os valores de enraizar, provocar usava os de atordoar e interromper usava os de silêncio. O C++ resolve a rolagem, a carga dos stats, a ficha do personagem e a janela de CC. O WBP só tem o layout.

## Objetivo

- Os 9 CCs, cada um com chance e resistência próprias:

  | CC | Efeito na skill | Resistência | Chance extra |
  |----|-----------------|-------------|--------------|
  | Atordoar | `STUN` | `stun_resist` | `stun_chance` |
  | Silenciar | `SILENCE` | `silence_resist` | `silence_chance` |
  | Enraizar | `ROOT` | `root_resist` | `root_chance` |
  | Lentidão | `SLOW` | `slow_resist` | `slow_chance` |
  | Derrubar | `KNOCKDOWN` | `knockdown_resist` | `knockdown_chance` |
  | Empurrar | `KNOCKBACK` (valor positivo) | `knockback_resist` | `knockback_chance` |
  | Puxar | `KNOCKBACK` (valor negativo) | `pull_resist` | `pull_chance` |
  | Provocar | `TAUNT` | `taunt_resist` | `taunt_chance` |
  | Interromper | `INTERRUPT` | `interrupt_resist` | `interrupt_chance` |

- Chance final = `chance_percent` do efeito + chance extra do atacante − (resistência do alvo − `resist_penetration`), limitada entre 0 e 100.
- O silêncio que o `INTERRUPT` aplica depois de interromper (com `duration_ms`) continua garantido, como antes.
- **Nenhum opcode novo.** Os stats novos chegam pela ficha do personagem (PHP `character_info_helper.php`). A mudança de protocolo desta entrega é a da derrubada nos mobs (ver `GUIA_DERRUBADA_UE561.md` §3).

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `npc_templates.knockback_resist`, `pull_resist`, `taunt_resist`, `interrupt_resist` | Manager → NPCs → template → seção **Controle de combate (CC)** | Resistência do mob (0–100) |
| `*_resist` / `*_chance` em `stats_json` de itens | Manager → Itens → stats | Equipamento dá resistência ou chance extra (pontos percentuais) |
| mesmas chaves em `target_stat` de `BUFF_STAT`/`DEBUFF_STAT` | Manager → Skills → efeitos | Buff que aumenta a resistência ou a chance |
| mesmas chaves nos encantamentos | Manager → Encantamentos | Rolagem de encantamento (contam como stat de CC) |

SQL (já rodado nesta máquina; rodar nas outras):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_cc_resist_all.sql
```

---

## 0) Pré-requisitos

1. SQL acima aplicado.
2. PHP sincronizado com o WAMP (`scripts_main\sync_umbra_api_to_wamp.bat`).
3. `zone_server` recompilado e reiniciado.
4. Manager novo (`dotnet build tools/UmbraManagerWpf/UmbraManager.sln`).
5. UE recompilado. Há header alterado, então feche o editor e compile sem Live Coding.

**Assets:**

| Asset | Path | Parent Class |
|-------|------|--------------|
| Janela de CC | `/Game/Widgets/UI/CharacterInfo/WBP_CcChances` | `UmbraCcChancesWidget` |

---

## 1) Designer — `WBP_CcChances`

As linhas novas **já foram montadas** (cópias de `Border_Row_SlowChance` / `Border_Row_SlowResist`), e o WBP foi compilado e salvo.

```
VB_Rows_Cause                       VB_Rows_Resist
  Border_Row_StunChance               Border_Row_StunResist
  ...                                 ...
  Border_Row_SlowChance               Border_Row_SlowResist
  Border_Row_KnockdownChance  ← NOVO  Border_Row_KnockdownResist  ← NOVO
  Border_Row_KnockbackChance  ← NOVO  Border_Row_KnockbackResist  ← NOVO
  Border_Row_PullChance       ← NOVO  Border_Row_PullResist       ← NOVO
  Border_Row_TauntChance      ← NOVO  Border_Row_TauntResist      ← NOVO
  Border_Row_InterruptChance  ← NOVO  Border_Row_InterruptResist  ← NOVO
    HB_<X> > Cc_<X> (TextBlock com o valor)
```

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `Cc_KnockdownChance` / `Cc_KnockdownResist` | `UTextBlock` | Não (`BindWidgetOptional`) | % de derrubar / resistir |
| `Cc_KnockbackChance` / `Cc_KnockbackResist` | `UTextBlock` | Não | % de empurrar / resistir |
| `Cc_PullChance` / `Cc_PullResist` | `UTextBlock` | Não | % de puxar / resistir |
| `Cc_TauntChance` / `Cc_TauntResist` | `UTextBlock` | Não | % de provocar / resistir |
| `Cc_InterruptChance` / `Cc_InterruptResist` | `UTextBlock` | Não | % de interromper / resistir |

O rótulo à esquerda (`Cc_<X>_Label`) é criado pelo C++. Se algum bind faltar no WBP, o C++ monta a linha logo depois da anterior da mesma coluna, copiando o estilo dela.

**Se a janela cortar as linhas de baixo:** selecione `Border_Window` → **Slot (Canvas Panel Slot)** → ligue **Size To Content** (ou aumente o **Size Y**) → **Compile** + **Save**.

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Stats | `src/services/SkillTypes.hpp`, `StatKeyMapping.hpp` | 8 campos novos em `CharacterStats` e as chaves canônicas |
| Carga | `src/zone/CharacterStateLoader.cpp`, `NpcManager.cpp` | Soma de itens, buffs e encantamentos (pontos percentuais); resistências do template de NPC em consulta separada (sem mexer no SELECT posicional) |
| Rolagem | `src/zone/CombatEffectRuntime.cpp`, `CombatCoreEngine.cpp` | Cada CC lê a própria resistência e chance; puxão = `KNOCKBACK` com `value_flat` negativo |
| Encantamento | `src/zone/EnchantRoll.hpp`, `helpers/enchant_helper.php` | As chaves novas contam como stat de CC |
| Ficha | `helpers/character_info_helper.php` → `UUmbraGameInstance` → `FUmbraCharacterInfo` | Campos `KnockbackChance`, `KnockbackResist`, `PullChance`, `PullResist`, `TauntChance`, `TauntResist`, `InterruptChance`, `InterruptResist` |
| Janela | `UI/UmbraCcChancesWidget.cpp` | Preenche as 18 linhas; monta a que faltar (`EnsureCcRow`) |
| Rótulos | `Systems/UmbraItemPowerLibrary.cpp`, `UI/UmbraBuffLabelHelper.cpp`, `UI/UmbraItemEnchantWidget.cpp` | Nomes em pt-BR nos tooltips de item, buff e encantamento |

> **Não** adicione lógica no Event Graph.

## 3) Manager — passo a passo

1. **UmbraManager** → **NPCs** → selecionar o template → seção **Controle de combate (CC)**.
2. Preencher **Resist. empurrão**, **Resist. puxão**, **Resist. provocar** e **Resist. interromper** (0–100).
3. **Salvar** (o Manager manda `reload_npc_templates` para a zone).
4. Itens/buffs: nas listas de stat aparecem `knockback_resist`, `knockback_chance`, `pull_resist`, `pull_chance`, `taunt_resist`, `taunt_chance`, `interrupt_resist` e `interrupt_chance`.

## 4) QA (PIE com 2 players)

| Cenário | Esperado |
|---------|----------|
| Abrir a janela de CC (character info) | 9 linhas em "Causar" e 9 em "Resistir" |
| Item com `knockback_resist` 30 equipado | Linha "Empurrar" em Resistir mostra 30% |
| Mob com "Resist. empurrão" 100 | Skill de empurrão não move o mob; enraizar continua pegando |
| Mob com "Resist. enraizar" 100 e "Resist. empurrão" 0 | Empurrão pega (antes não pegava) |
| Mob com "Resist. puxão" 100 | Puxão não pega; empurrão pega |
| Mob com "Resist. interromper" 100 | `INTERRUPT` não corta o cast; silêncio comum continua pegando |
| P1 provoca P2 com `taunt_resist` 100 | Provocar não pega |

Log da zone em nível debug: `[CombatCoreEngine] CC skill=... effect=KNOCKBACK chance=... resistance=...` e `INTERRUPT skill=... resist=...`.

## 5) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Linhas novas mostram 0% sempre | PHP antigo no WAMP | Rodar o sync do WAMP |
| Erro ao salvar template no Manager (coluna desconhecida) | SQL não rodado | Rodar `add_cc_resist_all.sql` |
| Resistência do mob não vale | Zone antiga ou sem `reload_npc_templates` | Reiniciar a zone |
| Janela sem as linhas novas | UE antigo | Rebuild do editor |
| Linhas cortadas embaixo | `Border_Window` com tamanho fixo | §1, Size To Content |

## 6) Referência de código

- Servidor: `src/zone/CombatEffectRuntime.cpp` (`crowdControlResistance`, `crowdControlChance`), `src/zone/CombatCoreEngine.cpp` (ramo `KNOCKBACK`/`TAUNT`, ramo `INTERRUPT`)
- Cliente: `UmbraEternumUE/Source/UmbraEternumUE/UI/UmbraCcChancesWidget.cpp` (`EnsureCcRow`, `SetFromCharacterInfo`)
- PHP/SQL: `www/umbra_api/helpers/character_info_helper.php`, `scripts/add_cc_resist_all.sql`
- Manager: `tools/UmbraManagerWpf/UmbraManager/Views/Npcs/NpcEditorView.xaml`
- Testes: `tests/test_combat_effects.cpp` (`EachCrowdControlHasOwnResistAndChance`), `tests/test_instances.cpp` (`NpcSpawnReactionAnimsIsTrailing`)

**Fim do guia.**
