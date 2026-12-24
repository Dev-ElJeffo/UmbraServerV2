# GUIA — Bots no combate action (A12) (UE 5.6.1)

Os bots da arena lutam como um jogador no action:
- o básico sai por **cápsula** (ou projétil, no básico à distância) na direção em que o bot mira;
- ele **ergue a guarda** contra golpe anunciado e às vezes **acerta o parry**;
- e continua **dando o dash** para sair das formas.

Tudo roda na zone (`ArenaBotBrain`) e as chances ficam no perfil do bot no Manager. **Nada a fazer no Editor.**

## Objetivo

- **Básico do bot.** Sai como golpe action (`kBasicAttackFlagAction`): cápsula do golpe com o yaw da mira e o erro do perfil ("Erro de mira", pela metade). O bot à distância mira onde o alvo vai estar.
- **Guarda.** Quando um inimigo prepara um golpe contra o bot e ele não vai (ou não pode) dar o dash, o bot sorteia **Chance de guarda**. Os golpes que contam:
  - básico (99);
  - skill de alvo (96 sem forma);
  - forma que ele não esquivou.

  Ele ergue a guarda de frente para a origem e fica parado até o golpe passar.
- **Parry.** Das guardas, **Chance de parry** cronometra o erguer para cair na janela `parry_window_ms` antes do impacto. Isso só vale para golpe de hora conhecida (básico corpo a corpo e skill de alvo). Projétil e forma têm hora estimada: o bot só bloqueia.
- **Reação.** A guarda sai em 60% da reação sorteada (`reaction_ms ±30%`). Se a reação não alcança o golpe, o bot não ergue.
- **Opcodes:** nenhum novo. O bot usa os mesmos caminhos do jogador:
  - **164** (guarda);
  - **149** (dash);
  - **98** com a flag action (básico).

  Duelo e arena já usavam guarda, parry e costas; nada muda para os jogadores.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `arena_bot_profiles.guard_chance` | Manager → Arena → Bots → perfil → "Chance de guarda (0-1)" | Chance de erguer a guarda contra golpe anunciado |
| `arena_bot_profiles.parry_chance` | Manager → Arena → Bots → perfil → "Chance de parry (0-1)" | Das guardas, chance de cronometrar o parry |
| `dodge_chance`, `reaction_ms`, `aim_error_deg` | mesmo bloco (já existiam) | Dash, tempo de reação e erro de mira (o básico usa metade) |

Predefinições (botões **easy / normal / hard**):

| Predefinição | Guarda | Parry |
|--------------|--------|-------|
| easy | 0.15 | 0.05 |
| normal | 0.40 | 0.20 |
| hard | 0.75 | 0.45 |

SQL (já rodado em 2026-12-24; rodar de novo não muda nada):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_arena_bot_guard.sql
```

Na primeira execução, os perfis receberam os valores pela dificuldade. Os perfis **Elite** são `custom` e ficaram com 0.40 / 0.20: ajuste-os no Manager se quiser que sejam mais difíceis (sugestão: 0.75 / 0.45).

---

## 0) Pré-requisitos

1. `zone_server` recompilado (já está) e a zone da arena **reiniciada**.
2. PHP sincronizado com o WAMP (já está).
3. Manager recompilado (já está).

Não precisa recompilar o UE para esta parte.

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Plano de guarda | `src/zone/BotBrainRules.hpp` (`planGuard`) | Decide quando erguer e baixar (parry: 25-75% da janela antes do impacto; bloqueio: 200-450 ms antes) |
| Ameaças | `src/zone/ArenaBotBrain.cpp` (`onBasicObserved`, `onCastObserved`) | Guarda o golpe anunciado (origem, alvo, alcance e hora do impacto) |
| Execução | `ArenaBotBrain::thinkBot` | Ergue pelo `enqueueActionInput(bot, 1, true)`, vira para a origem, segura e baixa. O dash vence a guarda |
| Básico action | `ArenaBotBrain::thinkBot` | `actionFlags = kBasicAttackFlagAction` e `aimYawDeg` com predição e erro |
| Observador | `src/zone/CombatCoreEngine.cpp` (`broadcastBasicAttack`) | Avisa o cérebro de todo básico de jogador anunciado |
| Perfil | `src/zone/BotService.cpp` | Lê `guard_chance`/`parry_chance` se as colunas existirem (padrão 0.4 / 0.2) |

## 5) Manager — passo a passo

1. **UmbraManager → Arena → Bots**, escolher o perfil.
2. No bloco **Comportamento**, preencher **Chance de guarda** e **Chance de parry**, com ponto decimal (ex.: `0.6`). Também dá para clicar em **easy / normal / hard**.
3. **Salvar perfil**, depois **Recarregar** (reload da arena), ou reiniciar a zone.

---

## 6) QA (PIE)

Arena de treino com bots. Para ver o bot reagir: PIE com 1 player contra 1 bot e outro PIE assistindo da plateia.

| Cenário | Esperado |
|---------|----------|
| Atacar o bot de frente com LMB várias vezes | Às vezes ele ergue a guarda (animação de guarda, "Bloqueado"). Às vezes apara (você fica atordoado) |
| Perfil com guarda 0 e parry 0 | O bot nunca ergue a guarda |
| Perfil com guarda 1 e parry 1, reação 150 | Quase todo básico corpo a corpo é aparado |
| Skill de forma no bot com o dash dele em cooldown | Ele ergue a guarda em vez de esquivar |
| Bot corpo a corpo batendo em você de lado | O golpe sai na direção em que ele mira (cápsula), não acerta quem está atrás dele |
| Bot DarkMage | O básico sai como projétil, mirando à frente do seu movimento |

Logs esperados (a cada 30 s):
`"[BotBrain] bot N: X skill(s), Y básica(s), Z dash(es), G guarda(s) (P no tempo do parry) na partida M"`.

## 7) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Bot nunca ergue a guarda | Zone antiga, perfil com 0, ou sem o SQL | Reiniciar a zone; conferir o perfil; rodar o SQL |
| Bot fica parado demais | Chance de guarda alta contra muitos atacantes | Baixar a chance de guarda |
| Parry nunca sai | Reação lenta demais (o bot só alcança o bloqueio) ou `parry_chance` 0 | Reação menor (200-300) ou parry maior |
| Bot erra muitos básicos | "Erro de mira" alto | Baixar o erro de mira (o básico usa metade) |

## 8) Referência de código

- Servidor:
  - `src/zone/ArenaBotBrain.{hpp,cpp}`;
  - `src/zone/BotBrainRules.hpp` (`planGuard`);
  - `src/zone/BotService.{hpp,cpp}`;
  - `src/zone/CombatCoreEngine.cpp`: `setPlayerBasicObserver` e `getParryWindowMs`;
  - `src/zone/ZoneServer.cpp`.
- Testes: `tests/test_arena_bots.cpp` (`BotGuard.*`).
- PHP/SQL:
  - `www/umbra_api/api/admin/arena_admin_helpers.php`;
  - `save_arena_bot_profile.php`;
  - `list_arena_bot_profiles.php`;
  - `scripts/add_arena_bot_guard.sql`.
- Manager:
  - `Models/ArenaBotProfileRow.cs`;
  - `ViewModels/MainViewModel.ArenaBots.cs`;
  - `Views/Admin/ArenaView.xaml`.

**Fim do guia.**
