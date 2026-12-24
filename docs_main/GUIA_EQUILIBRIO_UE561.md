# GUIA — Equilíbrio, cambaleio e cápsulas de depuração (A7, UE 5.6.1)

> **Mudou em 2026-12-24:** quebrar o equilíbrio **só faz cambalear**. A derrubada virou um efeito de controle próprio (**KNOCKDOWN**), com chance, resistência e retorno decrescente próprios, como STUN e ROOT: ver `GUIA_DERRUBADA_UE561.md`. A caixa **Derruba** das skills e a **Chance de derrubar** do Perfil de IA saíram do Manager; as colunas `knockdown` / `knockdown_pct` ficam no banco, mas a zone não lê mais.

Cada golpe que acerta tira **equilíbrio** do alvo. Quando zera, o alvo **cambaleia** (atordoamento curto que interrompe o golpe ou o cast). **Super armor** e chefes imunes a CC ignoram. **O C++ já resolve tudo**: não há WBP novo nem Event Graph; o que fica com você são os clipes de animação e os valores no Manager.

## Objetivo

- **Equilíbrio:** por classe (player) e por Perfil de IA (mob). Recupera sozinho depois de alguns segundos sem apanhar.
- **Quanto cada golpe tira:** básico do player (por classe), básico do mob (Perfil de IA) e skills (por skill, de player e de mob; 0 = padrão das Fórmulas). Uma vez por skill, não por hit.
- **Guarda no meio = não tira equilíbrio** (bloqueio, parry ou quebra de guarda seguem as regras da A3).
- **Derrubada:** não é mais do equilíbrio. É o efeito KNOCKDOWN das skills (`GUIA_DERRUBADA_UE561.md`).
- **Proteção:** skill com **Super armor** segura até o contato (ícone de super armor sobre a cabeça); chefe imune a CC nunca cambaleia; depois de quebrar, o alvo fica imune por "Imunidade após quebrar" (não trava em cambaleio infinito).
- **PvP:** liga/desliga em Fórmulas (ligado por padrão).
- **Recuo de quem foi aparado:** o atacante toca o clipe `parried` quando o golpe dele é aparado (166 Parried).
- **Cápsulas de depuração:** com `umbra.ShowHitCapsules 1`, além das cápsulas do básico do player, aparecem o setor do golpe de mob (167) e o contorno das skills (97).
- **Protocolo:** sem opcode novo (último em uso continua **167**). O **118** ganha os bits 5–7 (§5).

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `classes.poise_max` | Manager → Classes → **Equilíbrio** → "Equilíbrio do player" | 100; 0 = nunca cambaleia |
| `classes.basic_poise_damage` | Manager → Classes → **Equilíbrio** → "Básico tira do alvo" | 10 |
| `skills.poise_damage` | Manager → Skills → "Equilíbrio tirado" | 0 = padrão das Fórmulas (20) |
| `npc_skills.poise_damage` | Manager → Skills de mob → "Equilíbrio tirado do player" | Idem |
| `npc_ai_profiles.poise_max` | Manager → NPCs → Perfil de IA → **Equilíbrio (A7)** → "Equilíbrio do mob" | 60; 0 = nunca cambaleia |
| `npc_ai_profiles.basic_poise_damage` | idem → "Golpe tira do player" | 15 |
| `combat_formula_settings.poise_*` | Manager → Fórmulas de combate → **Equilíbrio (cambaleio)** | Recuperação 25/s depois de 3000 ms; cambaleio 500 ms; imunidade 1500 ms; PvP ligado. "No chão", "I-frames ao levantar" e "Dano no chão" agora ficam no bloco **Derrubada** |

SQL (já rodado no banco de desenvolvimento em 2026-12-23; idempotente):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_action_poise.sql
```

Tudo vale sem reiniciar a zone: o Manager manda `reload_combat_formulas` / `reload_skills` / `reload_npc_ai` ao salvar.

---

## 0) Pré-requisitos

1. `zone_server` recompilado e reiniciado.
2. PHP sincronizado com o WAMP (`scripts_main\sync_umbra_api_to_wamp.bat`).
3. Manager novo (`dotnet build tools/UmbraManagerWpf/UmbraManager.sln`). O Manager antigo não mostra os campos.
4. UE recompilado (header novo: feche o editor e compile, sem Live Coding).

## 1) Editor — animações (Manager → Classes / NPC → conjunto de animações)

Chaves novas do `anim_set_json` (players e NPCs humanoides usam o mesmo `UUmbraNpcAnimInstance`):

| Chave | Quando toca | Sem o clipe |
|-------|-------------|-------------|
| `stagger` | Cambaleio (bit 5 do 118 liga) | `hit_heavy` → `interrupted` → padrão |
| `knockdown` | Cai (bit 6 liga). Segura a última pose até levantar: o clipe é **queda + pose no chão**, sem loop | `knockback` → padrão |
| `getup` | Levanta (bit 6 desliga) | Só sai da pose do chão |
| `parried` | O golpe deste personagem foi aparado | `interrupted` → padrão |

Os clipes compartilhados de teste estão na fila do Blender (`docs_main/LISTA_ANIMACOES_PERSONAGENS.md`).

### 1.1 Ícones sobre a cabeça

Não precisa fazer nada: o `IMG_GuardState` do nameplate (A6) mostra, por prioridade, **i-frames** > **super armor** > guarda quebrada > guarda erguida. Ícones e cores no **Class Defaults** do nameplate: `IframesIcon` (`T_CC_Invulnerable`), `SuperArmorIcon` (`T_CC_BuffStat`), `IframesTint`, `SuperArmorTint`.

### 1.2 Barras de equilíbrio (opcode 168)

**Já montado (2026-12-24, via EngineWire)**, os dois WBPs estão salvos e compilam sem erro:

| WBP | Binds (todos `BindWidgetOptional`) | Onde |
|-----|------------------------------------|------|
| `/Game/UI/HUD/WBP_ActionStatus` | `PoiseGroup` (HorizontalBox, Collapsed) → `SB_PoiseBar` → `PoiseBar` (ProgressBar) e `PoiseText` (TextBlock) | Entre a estamina e a guarda |
| `/Game/UI/HUD/WBP_OverheadBars` | `SB_Poise` (SizeBox, altura 3, Collapsed) → `PB_Poise` (ProgressBar laranja) | Logo abaixo da mana |

- **Sua barra:** aparece quando você perde equilíbrio e some 1,5 s depois de encher (`HideDelaySeconds`). Fica vazia e vermelha, com o texto "Quebrado", enquanto você cambaleia ou está no chão.
- **Barra do mob:** aparece sob a vida só nos mobs que **você** acertou. Fica vermelha durante o cambaleio (ou no chão, se uma skill derrubou) e some quando o equilíbrio enche.
- **Cores:** em **Class Defaults**, `PoiseColor` no `WBP_ActionStatus`; `PoiseColor` e `PoiseBrokenColor` no `WBP_OverheadBars`.

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Regra | `src/zone/PoiseRules.hpp` | Consumo, recuperação, cambaleio, imunidade, limites e bits do 118; `startKnockdown` guarda o estado no chão do CC KNOCKDOWN |
| Zone | `src/zone/CombatCoreEngine.cpp` | `applyPoiseHit` nos 4 pontos de dano (básico e skill de player, básico e skill de mob), só sem guarda no meio; `adjustPoiseIncomingDamage` (no chão / i-frames) no dano de player e de mob; `tickPoise` manda o 118 quando os bits mudam; `notePlayerSuperArmor` no cast com super armor |
| Carga | `CombatCoreEngine::loadPoiseTuning`, `SkillService.cpp` (`loadPoiseColumns`), `NpcManager.cpp` (query própria do perfil) | Colunas detectadas; sem SQL = padrões |
| Animação | `Animation/UmbraNpcAnimInstance.cpp` | `PlayPoiseReaction` (stagger/knockdown/getup, segura a pose no chão) e `PlayParriedRecoil` |
| Cliente | `Core/UmbraGameInstance.cpp` | 118: guarda os bits por player/NPC e toca a transição; 97: super armor até o contato; 166 Parried: recuo na origem |
| Ícones | `UI/UmbraRemoteNameplateWidget.cpp` | i-frames e super armor no `IMG_GuardState` |
| Barras (168) | `CombatCoreEngine::applyPoiseHit` → `UmbraGameInstance::HandlePoiseStateMessage` / `GetPoiseView` → `UmbraActionStatusWidget`, `UmbraOverheadBarsComponent` | A zone manda o equilíbrio ao alvo (player) e a quem bateu; o cliente extrapola a recuperação e mostra/esconde as barras |
| Depuração | `Core/UmbraGameInstance.cpp` (`UmbraActionDebug`) | Setor do 167 (rosa) e forma do 97 (amarelo) com `umbra.ShowHitCapsules 1` |

> **Não** adicione lógica no Event Graph.

## 3) Cápsulas de depuração

| O que | Como ligar | Cor |
|-------|-----------|-----|
| Cápsulas do básico do player | Fórmulas → Combate action → **Desenhar cápsulas** + `umbra.ShowHitCapsules 1` | Laranja |
| Setor do golpe de mob (alcance + arco do 167) | `umbra.ShowHitCapsules 1` | Rosa |
| Forma da skill (círculo, linha/investida/projétil, cone) do 97 | `umbra.ShowHitCapsules 1` | Amarelo |

O setor do mob sai para qualquer mob perto, sem o filtro do cone vermelho. Desligue com `umbra.ShowHitCapsules 0`.

## 4) QA (PIE com 2 players + mobs)

1. **Cambaleio no mob:** bater no mob (equilíbrio 60, básico tira 10) → no 6º golpe sem pausa ele cambaleia e o golpe dele é interrompido. Logo depois não cambaleia de novo por 1,5 s.
2. **Recuperação:** bater 3 vezes, esperar 5 s, bater de novo → precisa de 6 golpes outra vez.
3. **Cambaleio no player:** perfil do mob com "Golpe tira do player" 100 → o player cambaleia (não cai). A derrubada tem QA próprio em `GUIA_DERRUBADA_UE561.md`.
4. **Guarda:** bloquear o golpe do mob → não tira equilíbrio.
5. **Super armor:** skill com Super armor → ícone sobre a cabeça até o contato; o mob batendo não faz cambalear nesse intervalo.
6. **Chefe imune a CC:** nunca cambaleia.
7. **PvP:** duelo com o PvP ligado → P1 faz P2 cambalear. Desligar em Fórmulas e **Salvar** → nada.
8. **Parry:** aparar o golpe do mob → o mob toca `parried` (ou `interrupted`).
9. **Depuração:** `umbra.ShowHitCapsules 1` → setor rosa no golpe do mob, contorno amarelo nas skills.

| Sintoma | Causa | Ação |
|---------|-------|------|
| Nunca cambaleia | Equilíbrio 0, SQL não rodado ou chefe imune | Conferir Classe/Perfil e `add_action_poise.sql` |
| Cambaleia mas sem animação | Sem `stagger`/`hit_heavy` no conjunto | Cadastrar o clipe (§1) |
| No chão volta a ficar em pé antes de levantar | Clipe `knockdown` com loop ou terminando em pé | Clipe sem loop terminando deitado |
| Ícone de i-frames não aparece | Nameplate antigo sem `IMG_GuardState` | Recompilar; A6 §1.4 |
| Setor rosa não aparece | `umbra.ShowHitCapsules 0` ou zone antiga (167 de 9 B) | Ligar o cvar; reiniciar a zone |
| Barra de equilíbrio nunca aparece | Zone antiga (sem 168) ou UE sem recompilar | Reiniciar a zone; rebuild do editor |
| Barra do mob não aparece | Você não acertou esse mob, ou o golpe foi bloqueado / o mob é imune a CC | Esperado; ela só aparece para quem bateu |

**Teste rápido das barras:** bata num mob com golpes normais. A barra laranja aparece sob a vida, desce a cada golpe, fica vermelha no cambaleio e some quando enche. Para a sua barra, deixe um mob bater em você.

## 5) Protocolo

| Opcode | Mudança | Compatibilidade |
|--------|---------|-----------------|
| **118** | `flags` bit 5 = cambaleando, bit 6 = no chão, bit 7 = i-frames ao levantar | Cliente antigo mascarava `0x1F` (ignora) |
| **97** | Sem mudança: o bit 0 do `strikeFlags` (super armor) passa a valer também na zone | — |
| **168** `PoiseState` (novo, 14 B) | `[168][targetType u8: 0 player, 1 npc][targetId u32][current u16][max u16][regenPerSec u16][regenDelayMs u16]`. Sai quando o equilíbrio muda num golpe ou quebra; vai ao alvo (se for player) e ao player que bateu | Cliente antigo ignora (fora da lista de forward); frame < 14 B é descartado |
