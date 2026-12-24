# GUIA — NPCs legíveis: golpe em 2 tempos (UE 5.6.1)

O golpe do mob passa a ser **anunciado** (animação + "!" sobre a cabeça) e só acerta **depois da preparação**, se o alvo ainda estiver no alcance e no arco da frente do mob. Dá para sair do arco, dar dash (i-frames), bloquear ou aparar no momento certo.

**O C++ já resolve tudo:** zone, aviso e cliente. Não há WBP novo: o "!" é criado em C++ no widget sobre a cabeça do NPC.

Fase A5 do `docs_main/PLANO_MIGRACAO_ACTION_UE561.md`.

## Objetivo

- **Golpe básico do mob:**
  - anunciado pelo **99** (animação) e pelo **167** (aviso);
  - o dano sai depois da preparação do perfil (padrão **450 ms**), limitada a 80% do intervalo de ataque do template;
  - durante a preparação o mob fica parado;
  - atordoado ou arremessado nesse meio-tempo, o golpe não sai.
- **No impacto:**
  - o alvo precisa estar dentro do alcance mais a folga **e** dentro do arco, que fica travado na direção em que o mob olhava ao anunciar o golpe;
  - fora disso, aparece **"Errou"**;
  - dash com i-frames também escapa.
- **Sem compensação de latência na defesa:** vale a posição do jogador no servidor no instante do impacto. A folga do alcance cobre o atraso de rede.
- **Skill de mob de alvo:**
  - no fim do cast, acerta até `skill_end_range_pct` % do alcance (antes era 150% fixo);
  - a de **corpo a corpo** (alcance até `skill_melee_range`) também testa o arco;
  - a **instantânea** ganha a mesma preparação do golpe básico (pode ser desligado).
- **Imbloqueável / inaparável:**
  - o golpe básico tem uma chance de ser imbloqueável, definida no perfil;
  - a skill de mob tem as duas flags;
  - **imbloqueável:** a guarda não segura nada e o aviso fica **vermelho**;
  - **inaparável:** a janela de parry vira bloqueio comum.
- **Sem mudança:** os opcodes existentes e as skills com forma (círculo, linha, cone, projétil), que já eram esquiváveis pelo telegraph.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `npc_ai_profiles.strike_windup_ms` | Manager → NPCs → Perfis de IA → "Golpe legível" → **Preparação (ms)** | Tempo entre o anúncio e o impacto (0 = acerta na hora) |
| `npc_ai_profiles.strike_arc_deg` | idem → **Arco do golpe** | Abertura (graus) na frente do mob |
| `npc_ai_profiles.strike_reach_slack` | idem → **Folga do alcance (cm)** | Somada ao alcance no impacto |
| `npc_ai_profiles.unblockable_pct` | idem → **Golpe básico imbloqueável (%)** | Chance por golpe |
| `npc_ai_profiles.skill_end_range_pct` | idem → **Skill de alvo: alcance no fim (%)** | Tolerância no fim do cast |
| `npc_ai_profiles.skill_melee_range` | idem → **Corpo a corpo até (cm)** | Até esse alcance, a skill de alvo testa o arco (0 = nunca) |
| `npc_ai_profiles.skill_melee_arc_deg` | idem → **Arco da skill** | Arco da skill corpo a corpo |
| `npc_ai_profiles.instant_skill_windup` | idem → checkbox **Skill instantânea de alvo também tem preparação** | |
| `npc_skills.guard_flags` | Manager → Skills de mob → checkboxes **Imbloqueável** / **Inaparável** | bit0 / bit1 |

- **Mob sem perfil** (Perfil de IA = "Padrão pelo papel") usa os padrões acima.
- **Salvar o perfil** manda `reload_npc_ai`; **salvar a skill**, `reload_skills`. Os dois valem na hora, sem reiniciar.

SQL (já rodado no banco de dev em 2026-12-23):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_npc_strike_readability.sql
```

---

## 0) Pré-requisitos

1. SQL acima aplicado.
2. PHP sincronizado com o WAMP: `scripts_main\sync_umbra_api_to_wamp.bat`. Arquivos: `api/admin/npc_ai_admin_helpers.php` e `api/admin/npc_skill_admin_helpers.php`.
3. `zone_server` recompilado e reiniciado.
4. Rebuild do módulo `UmbraEternumUE`.
5. Manager recompilado (`dotnet build tools/UmbraManagerWpf/UmbraManager.sln`).

**Assets:** nenhum novo.

---

## 1) Editor

Nada para montar. O "!" (`TXT_StrikeWarning`) é criado pelo `UUmbraNpcOverheadWidget` em C++, no lugar do marcador de quest.

Ajustes opcionais na Class Defaults do widget sobre a cabeça do NPC:

| Propriedade | Padrão | Uso |
|-------------|--------|-----|
| `StrikeWarningLeadSec` | 0,6 s | Quanto antes do impacto o "!" aparece |
| `StrikeWarningColor` | amarelo | Golpe que dá para bloquear |
| `StrikeUnblockableColor` | vermelho | Golpe imbloqueável |

**Para casar com a animação:** a preparação do perfil deve bater com o quadro do impacto na animação de ataque do mob. Abra o clipe, veja em que tempo a arma acerta e use esse valor no perfil. Se os mobs tiverem ritmos diferentes, crie um perfil para cada.

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Regras puras | `src/zone/NpcStrike.hpp` | Limite da preparação, teste de alcance + arco no impacto, sorteio do imbloqueável, alcance no fim do cast |
| Golpe agendado | `CombatCoreEngine.cpp` (`processNpcBasicAttack`, `tickPendingNpcStrikes`, `resolveNpcBasicStrike`) | Anuncia (99 + 167), trava o mob (`strikeLockUntilMs`) e resolve no impacto |
| Skills de mob | `CombatCoreEngine.cpp` (`processNpcSkillCast`, `resolveNpcSkillCast`) | Direção travada, preparação da instantânea, aviso 167, alcance/arco no fim |
| Guarda | `ActionVitals.hpp` (`resolveIncoming`) | Flags imbloqueável/inaparável |
| Perfil | `MobBrainRules.hpp`, `NpcManager.cpp` (`refreshAiBrainMap`) | Campos novos lidos por query própria (o SELECT posicional não muda) |
| Flags da skill | `SkillService.cpp` (`loadNpcGuardFlags`) | Lê `npc_skills.guard_flags` |
| Cliente | `UmbraGameInstance.cpp` (`HandleNpcStrikeWarningMessage`) → `AUmbraNpcCharacter::ShowStrikeWarning` → `UUmbraNpcOverheadWidget` | O "!" cresce até o impacto e some logo depois. Delegate `OnNpcStrikeWarning` |

---

## 3) Protocolo

### Opcode 167 (`NpcStrikeWarning`) — zone → jogadores perto do NPC

| Campo | Tipo | Observação |
|-------|------|------------|
| `npcId` | `u32` | NPC que vai golpear |
| `kind` | `u8` | 0 = golpe básico, 1 = skill |
| `impactMs` | `u16` | Quanto falta até o impacto |
| `flags` | `u8` | bit0 imbloqueável, bit1 inaparável |
| `reach` | `u16` | A6, trailing: alcance do cone no chão (uu). 0 = sem cone |
| `arcDeg` | `u16` | A6, trailing: abertura do cone |
| `yawTenths` | `i16` | A6, trailing: direção travada do golpe (décimos de grau) |

São 15 bytes, em little-endian. O decoder aceita o frame antigo de 9 bytes (sem cone). O cone, a piscada da janela de parry e o rastro do mob estão no `GUIA_POSICIONAMENTO_UE561.md` §1.3.

- **Servidor:** `src/zone/MovementProtocol.hpp` (`encodeNpcStrikeWarning`), `CombatCoreEngine::broadcastNpcStrikeWarning` (raio de 8000, camada do NPC).
- **Cliente:** forward no `NetMovementClient.cpp` e `UUmbraGameInstance::HandleNpcStrikeWarningMessage`. Cliente antigo ignora.
- **Também mudou:** o 99 do NPC agora leva `hitWindowMs` = preparação (antes, 300 fixo).

---

## 4) Manager — passo a passo

1. **UmbraManager** → **NPCs** → aba **Perfis de IA** → **Atualizar**.
2. Escolha o perfil (por exemplo, "Corpo a corpo") e ajuste a seção **Golpe legível (combate action, A5)**.
3. **Salvar perfil** (manda `reload_npc_ai`).
4. Para um golpe especial de chefe: **Skills de mob** → a skill → marque **Imbloqueável** e/ou **Inaparável** → **Salvar** (manda `reload_skills`).

---

## 5) QA (PIE)

PIE com **Number of Players ≥ 2**; depois repita com o lagsim.

| Cenário | Esperado |
|---------|----------|
| Ficar parado na frente do mob | O "!" amarelo aparece e cresce; o dano chega quando o "!" está no maior tamanho |
| Andar para o lado ou para trás quando o "!" aparece | "Errou" no jogador, sem dano |
| Dash no momento do "!" | Sem dano (i-frames) |
| Erguer a guarda logo antes do impacto | "Aparado"; o mob fica atordoado |
| Guarda erguida há mais tempo | Bloqueio (dano reduzido, gasta guarda) |
| Perfil com imbloqueável em 100% | "!" vermelho; a guarda não segura nada |
| Skill de mob marcada Inaparável | Guarda no último instante = bloqueio, não parry |
| Atordoar o mob durante o "!" | O golpe não sai |
| Mob parado durante a preparação | Não persegue nem desliza até o impacto |
| Player 2 olhando o combate | Vê o "!" sobre o mob e a animação |
| Perfil com preparação 0 | Comportamento antigo (acerta na hora), sem "!" |

Log de depuração (nível debug):
- `NpcStrike npc=... -> player=... esquivado (fora do arco)`
- `NpcStrike npc=... cancelado (CC na preparação)`

## 6) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Dano chega antes da animação acertar | Preparação menor que o quadro de impacto do clipe | Aumentar a **Preparação (ms)** do perfil |
| Dano chega depois da animação | Preparação maior que o quadro de impacto | Diminuir; lembre do limite de 80% do intervalo de ataque |
| Sempre "Errou" mesmo parado | Arco ou folga pequenos; mob girando | Aumentar o **Arco** ou a **Folga** |
| Com lag, toma dano depois de sair | Defesa sem compensação de latência | Aumentar a preparação ou diminuir a folga |
| Sem "!" | UE sem rebuild ou zone antiga | Compilar o UE e reiniciar a zone |
| Campos novos não salvam | PHP do WAMP antigo | Sincronizar o WAMP |

## 7) Referência de código

- **Servidor:**
  - `src/zone/NpcStrike.hpp`
  - `src/zone/CombatCoreEngine.{hpp,cpp}`
  - `src/zone/ActionVitals.hpp`
  - `src/zone/MobBrainRules.hpp`
  - `src/zone/NpcManager.{hpp,cpp}`
  - `src/zone/MovementProtocol.hpp`
  - `src/services/SkillService.cpp`
  - `src/services/SkillTypes.hpp`
- **Testes:** `tests/test_npc_strike.cpp` (`NpcStrikeTests`).
- **Cliente** (`UmbraEternumUE/Source/UmbraEternumUE/`):
  - `Core/UmbraGameInstance.{h,cpp}`
  - `Core/UmbraActionVitals.h`
  - `Actors/UmbraNpcCharacter.{h,cpp}`
  - `UI/UmbraNpcOverheadWidget.{h,cpp}`
  - `Network/NetMovementClient.cpp`
- **PHP/SQL:**
  - `www/umbra_api/api/admin/npc_ai_admin_helpers.php`
  - `www/umbra_api/api/admin/npc_skill_admin_helpers.php`
  - `www/umbra_api/scripts/add_npc_strike_readability.sql`
- **Manager** (`tools/UmbraManagerWpf/UmbraManager/`):
  - `Models/NpcAiProfileRow.cs`
  - `ViewModels/MainViewModel.NpcAiProfiles.cs`
  - `ViewModels/MainViewModel.NpcSkills.cs`
  - `Views/Npcs/NpcEditorView.xaml`
  - `Views/MobSkillsEditorView.xaml`

**Fim do guia.**
