# GUIA — Defesa expandida (UE 5.6.1)

Fase **A8** do [PLANO_MIGRACAO_ACTION_UE561.md](PLANO_MIGRACAO_ACTION_UE561.md). Toda a regra fica na zone e no C++ do cliente. No Editor só há um ícone opcional no HUD.

## Objetivo

- **Guarda frontal por skill:** a skill liga uma guarda frontal por N ms a partir do início do cast, sem segurar RMB (por exemplo, o escudo do Templar).
  - Reduz X% do dano que vem de frente.
  - Não gasta a barra de guarda e não apara.
  - Golpe imbloqueável, pelas costas ou pelo flanco passa direto.
  - Mostra o escudo sobre a cabeça enquanto dura.
- **I-frames por skill:** uma janela de invulnerabilidade contada do início do cast (rolamento, salto). Golpe dentro dela vira **Evade**, como nos i-frames do dash.
- **Esquiva perfeita:** golpe que cai nos primeiros ms do dash.
  - Devolve estamina.
  - Arma um crítico extra no próximo golpe do player (básico ou skill).
  - Mostra "Esquiva perfeita!" sobre quem esquivou.
  - Vale uma vez por dash e só no dash; os i-frames de skill não contam.
- **Protocolo:** o **166** ganha os eventos **7** (guarda de skill) e **8** (esquiva perfeita), mais `[durationMs:u16]` no fim. Nenhum opcode novo.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `skills.frontal_guard_ms` | Manager → Skills → **Defesa (A8)** → "Guarda frontal (ms)" | Duração da guarda da skill (0 = sem) |
| `skills.frontal_guard_pct` | Manager → Skills → **Defesa (A8)** → "Redução frontal (%)" | Quanto do dano frontal ela tira |
| `skills.iframe_start_ms` / `iframe_end_ms` | Manager → Skills → **Defesa (A8)** → "I-frames: início/fim (ms)" | Janela de invulnerabilidade (fim ≤ início = sem) |
| `combat_formula_settings.perfect_dodge_window_ms` | Manager → Fórmulas de combate → **Esquiva perfeita (A8)** → "Janela" | Primeiros N ms do dash (padrão 120; 0 desliga) |
| `combat_formula_settings.perfect_dodge_stamina` | idem → "Estamina devolvida" | Padrão 25 (= um dash) |
| `combat_formula_settings.perfect_dodge_crit_pct` | idem → "Crítico do contra-ataque (%)" | Chance somada ao próximo golpe (100 = garantido) |
| `combat_formula_settings.perfect_dodge_bonus_ms` | idem → "Tempo do contra-ataque (ms)" | Depois disso o crítico some (padrão 2000) |

O cone da guarda da skill é o mesmo do bloqueio (Fórmulas → Guarda → "Cone do bloqueio").

SQL (já aplicado no banco local em 2026-12-24; idempotente):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_action_defense.sql
```

---

## 0) Pré-requisitos

1. Compilar o UE: mudaram headers, então feche o editor e recompile.
2. `zone_server` recompilado e **reiniciado** (feche as zones antes do build: o `.exe` fica preso).
3. PHP sincronizado com o WAMP: `scripts_main\sync_umbra_api_to_wamp.bat`.
4. SQL acima aplicado.

## 1) Designer — ícone do contra-ataque (opcional)

No `WBP_ActionStatus` (Parent `UmbraActionStatusWidget`), acrescente um **Image** perto das cargas do dash:

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `CounterIcon` | `UImage` (qualquer `UWidget`) | Não (`BindWidgetOptional`) | Aceso enquanto o crítico da esquiva perfeita espera o próximo golpe |

- **Visibility** = **Collapsed** (o C++ controla).
- **Compile** + **Save**.

Sem o bind, a esquiva perfeita funciona igual. Só não há o aviso no HUD.

> **Já montado (2026-12-24, via EngineWire):** `CounterIcon` em `HB_ActionIcons` (índice 3, depois do `SprintIcon`),
> textura `/Game/Widgets/UI/Status/Source/T_CC_Execute` tingida de dourado (1, 0.78, 0.2), Collapsed.
> Para trocar o desenho, basta mudar o **Brush → Image** no Designer.
>
> **Skills de teste da Barbarian (banco):** 9 Recuperação Instintiva com guarda frontal de 2500 ms / 60%;
> 13 Impacto Esmagador com i-frames de 200 a 1000 ms (contados do início do cast). Ajuste em
> **Manager → Skills → Defesa (A8)**.

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Regras puras | `src/zone/ActionVitals.hpp` | `applySkillGuard`, `isPerfectDodge`, `refundStamina` |
| Guarda da skill | `CombatCoreEngine::startSkillDefense` / `applyGuardToIncoming` | Liga no início do cast e reduz o golpe frontal antes da guarda de RMB; 166 evento 7 com a duração |
| I-frames da skill | `CombatCoreEngine::isDashDodging` | A janela da skill conta como os i-frames do dash (Evade) |
| Esquiva perfeita | `CombatCoreEngine::notePerfectDodge` / `consumeCounterCrit` | Devolve estamina (165), arma o crítico e manda o 166 evento 8. O próximo golpe gasta o crítico |
| Escudo sobre a cabeça | `UUmbraGameInstance::IsPlayerGuardRaised` | Também fica aceso durante a guarda da skill (`SkillGuardUntil`) |
| Rótulo | `UUmbraCombatFloatingTextComponent::ShowPerfectDodge` | "Esquiva perfeita!" logo acima do "Evade" |
| HUD | `UUmbraActionStatusWidget` | `CounterIcon` aceso até o primeiro dano causado ou o fim da janela |

## 3) Fluxo de nós

Nenhum.

## 4) Protocolo

Campo trailing no **166** (`GuardEvent`):

```
[166][playerId:u32][event:u8][sourceType:u8][sourceId:u32]                     = 11 bytes
[166][playerId:u32][event:u8][sourceType:u8][sourceId:u32][durationMs:u16]     = 13 bytes (A8)
```

- Evento **7** `SkillGuard`: `durationMs` = duração da guarda da skill.
- Evento **8** `PerfectDodge`: `durationMs` = janela do crítico; `source` = quem errou o golpe.
- Os decoders dos dois lados aceitam o frame de 11 bytes (duração 0).

## 5) Manager — passo a passo

1. **Skills** → abrir a skill (ex.: escudo do Templar) → bloco **Defesa (A8)**:
   - "Guarda frontal (ms)" = 4000 e "Redução frontal (%)" = 60.
   - Para um rolamento: "I-frames: início" = 50 e "fim" = 350.
2. **Salvar**. A zone recarrega com o `reload_skills`.
3. **Fórmulas de combate** → **Esquiva perfeita (A8)** → ajustar e **Salvar** (`reload_combat_formulas`).

## 6) QA (PIE, 2 players)

1. Pôr uma guarda frontal numa skill de teste (60%, 4000 ms). Usar perto de um goblin: o escudo aparece sobre a cabeça e some em 4 s.
2. Com a guarda ativa, apanhar de frente: o dano cai cerca de 60%, sai o bloqueio e a barra de guarda não muda.
3. Com a guarda ativa, apanhar pelas costas: dano cheio.
4. O player B vê o escudo sobre a cabeça do A.
5. Skill com i-frames (50–350): golpe do mob nessa janela mostra **Evade**, sem dano.
6. Dash bem em cima do golpe do mob: sai "Evade" e "Esquiva perfeita!", a estamina volta e o `CounterIcon` acende.
7. O golpe seguinte em até 2 s sai crítico (com 100%), e o ícone apaga.
8. Dash cedo demais (o golpe cai depois dos 120 ms): só **Evade**, sem estamina de volta.
9. Dois golpes no mesmo dash: só uma esquiva perfeita.
10. "Janela" = 0 nas Fórmulas: nunca há esquiva perfeita.

## 7) Troubleshooting

| Sintoma | Causa | Ação |
|---------|-------|------|
| Guarda da skill não reduz | Zone sem o build novo ou SQL não aplicado | Reiniciar a zone; conferir no log `skills: N com guarda frontal ou i-frames (A8)` |
| Escudo não aparece | Cliente sem o build novo | Recompilar o UE |
| Nunca há esquiva perfeita | Janela maior que os i-frames do dash, ou 0 | Janela < "I-frames do dash" (Fórmulas → Dash) |
| Manager não salva a esquiva perfeita (409) | SQL não aplicado | Rodar `add_action_defense.sql` |
| Crítico não sai | "Crítico do contra-ataque" em 0 ou janela vencida | Ajustar nas Fórmulas |

## 8) Arquivos

- **SQL:** `www/umbra_api/scripts/add_action_defense.sql`
- **Zone:**
  - `src/zone/ActionVitals.hpp`
  - `src/zone/CombatCoreEngine.{hpp,cpp}`
  - `src/zone/MovementProtocol.hpp`
  - `src/services/SkillTypes.hpp`
  - `src/services/SkillService.cpp`
- **Testes:** `tests/test_action_vitals.cpp` (`ActionDefense.*`)
- **PHP:**
  - `www/umbra_api/helpers/combat_formula_helper.php`
  - `www/umbra_api/api/admin/save_combat_formulas.php`
  - `www/umbra_api/api/admin/skill_admin_helpers.php`
- **Manager:**
  - `ViewModels/MainViewModel.CombatFormulas.cs`
  - `ViewModels/MainViewModel.Skills.cs`
  - `Views/Admin/CombatFormulasView.xaml`
  - `Views/SkillsEditorView.xaml`
- **UE:**
  - `Core/UmbraActionVitals.h`
  - `Core/UmbraGameInstance.{h,cpp}`
  - `Components/UmbraCombatFloatingTextComponent.{h,cpp}`
  - `UI/UmbraActionStatusWidget.{h,cpp}`
