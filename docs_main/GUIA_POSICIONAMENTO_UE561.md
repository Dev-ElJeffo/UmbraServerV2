# GUIA — Costas, flancos, toasts e guarda sobre a cabeça (A6, UE 5.6.1)

A zone decide se cada golpe veio pela **frente**, pelo **flanco** ou pelas **costas** do alvo e aplica o bônus da classe de quem bateu. O cliente mostra "Costas!"/"Flanco!" sobre o alvo, "Evade" perto da cabeça de quem desviou e os toasts **BACK ATTACK!**, **PARRY!** e **APARADO!**. Todo golpe vindo na sua direção (mob ou jogador hostil) desenha um **cone no chão** e faz o atacante **piscar** na janela de parry; o golpe do mob ganha **rastro na arma**. O escudo da guarda saiu do HUD e foi para cima da cabeça do player, como os ícones de CC. **O C++ já resolve tudo**: o WBP do toast só define a parent class e o layout.

## Objetivo

- **Bônus de posição:**
  - pelas costas e pelos flancos, o golpe ganha o dano e o crítico extra da classe;
  - vale no básico action e nas skills de dano, contra NPC e contra player (duelo e arena);
  - o DOT não entra.
- **Condições nas skills:** `from_behind` / `from_flank` no `effects_json`, para um efeito sair só pelas costas (ex.: sangramento do Assassin).
- **Chefe:** com **Costas protegidas** no perfil de IA, não dá bônus.
- **Toasts no centro da tela:**
  - **BACK ATTACK!**: quem acertou pelas costas;
  - **ATINGIDO PELAS COSTAS**: quem apanhou pelas costas (menor);
  - **PARRY!**: quem aparou;
  - **APARADO!**: o player que teve o golpe aparado.
- **Evade:** texto flutuante ciano "Evade" perto da cabeça de quem desviou (todos veem; sem toast no centro).
- **Errou × Evade:**
  - **Errou** fica só para o erro calculado pelos status (precisão × esquiva);
  - **Evade** é o desvio real: saiu do arco do golpe ou da skill do mob, ou estava nos i-frames do dash dentro da forma do golpe.
- **Guarda sobre a cabeça:**
  - escudo azul com a guarda erguida e ícone vermelho na quebra, no nameplate de todos os players (o seu também);
  - o HUD (`WBP_ActionStatus`) não mostra mais o escudo.
- **Golpe chegando (mob e jogador hostil):**
  - **cone vermelho no chão** a partir do pé do atacante, que enche até o impacto (mais forte se imbloqueável);
  - **piscada** no atacante (overlay `M_Umbra_ParryFlash`) exatamente na janela em que erguer a guarda vira parry, já adiantada pela latência (um RTT antes do impacto que você vê). Golpe inaparável não pisca;
  - **rastro na arma do mob** (`NS_Mob_Strike_Trail`) quando o golpe dele não tem `_Trail` próprio.
- **Protocolo:** sem opcode novo (último em uso continua **167**); detalhes em §5.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `classes.back_damage_pct` / `back_crit_pct` | Manager → **Classes** → "Posicionamento" | Dano (%) e crítico extra (pontos de %) pelas costas |
| `classes.flank_damage_pct` / `flank_crit_pct` | Manager → **Classes** → "Posicionamento" | Idem pelo flanco |
| `combat_formula_settings.position_front_arc_deg` | Manager → **Fórmulas de combate** → "Posicionamento" | Cone da frente sem bônus (padrão 120°) |
| `combat_formula_settings.position_back_arc_deg` | idem | Cone das costas (padrão 90°); entre os dois = flanco |
| `npc_ai_profiles.back_protected` | Manager → **NPCs** → Perfis de IA → "Costas protegidas" | Golpe pelas costas/flanco sem bônus (chefe) |

**Valores iniciais** (já aplicados no banco em 2026-12-23):

| Classe | Costas: dano | Costas: crítico | Flanco: dano | Flanco: crítico |
|---|---|---|---|---|
| Assassin | 150% | +20% | 115% | +5% |
| As outras 5 | 110% | +0% | 100% | +0% |

Salvar a classe ou as fórmulas manda `reload_combat_formulas` para as zones, e o bônus vale na hora. O perfil de IA usa o `reload_npc_ai`, que já existia.

SQL (já rodado; idempotente):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_action_position_bonus.sql
```

---

## 0) Pré-requisitos

1. Rebuild do módulo `UmbraEternumUE` (classe nova `UmbraActionToastWidget`).
2. **Parar o PIE** antes de editar o Designer.
3. SQL acima aplicado e PHP sincronizado com o WAMP (feito).
4. `zone_server` recompilado (feito) e **reiniciado**.

**Assets:**

| Asset | Path | Parent Class |
|-------|------|--------------|
| WBP_ActionToast (novo) | `/Game/UI/HUD/WBP_ActionToast` | `UmbraActionToastWidget` |
| HUD | `/Game/Widgets/HUD/WBP_PlayerHUD` | (já existe) |
| Ícones da guarda | `/Game/Widgets/UI/Status/Source/T_CC_Shield`, `T_CC_Stun` | — |

---

## 1) Designer — WBP_ActionToast

### 1.1 Hierarquia

```
[Root — SizeBox (opcional)]
  ToastRoot       ← NOVO (qualquer painel: Overlay/Border) — opcional
    ToastText     ← NOVO TextBlock — opcional
```

O WBP pode ficar **vazio**. Sem `ToastText`, o C++ monta o texto (Bold 40 com contorno) no root.

### 1.2 Montar

1. Criar o widget em **`/Game/UI/HUD`**: **User Interface → Widget Blueprint → `UmbraActionToastWidget`**.
2. (Opcional) Pôr um TextBlock e renomear **exatamente** para `ToastText`. O C++ troca o texto, a cor e a escala.
3. Em `WBP_PlayerHUD`, arrastar o `WBP_ActionToast` para o `CanvasPanel_47`:
   - **Anchors** no centro (0,5 / 0,35);
   - **Alignment** 0,5 / 0,5;
   - **Size To Content** ligado.
4. **Compile** + **Save**.

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `ToastRoot` | `UWidget` | Não | Painel que pulsa e some (sem ele, anima o `ToastText`) |
| `ToastText` | `UTextBlock` | Não | Texto do toast (montado em C++ se faltar) |

Ajustes no **Class Defaults** do WBP (opcional):
- textos `BackAttackText`, `HitFromBehindText`, `ParryText`, `ParriedText`, `EvadeText`;
- as cores de cada um;
- `FontSize`, `PunchSec`, `HoldSec`, `FadeSec`, `PunchScale`.

### 1.3 Cone, piscada e rastro do golpe chegando

Os assets já foram criados pelo MCP:

| Asset | Para quê | Ajuste à mão |
|-------|----------|--------------|
| `/Game/Materials/FX/M_Umbra_ParryFlash` | Overlay translúcido (fresnel) aplicado no corpo e nas armas do atacante durante a janela de parry | Parâmetros `FlashColor`, `GlowBoost` (3) e `Intensity` (o C++ anima de 0 a 1) |
| `/Game/VFX/Mobs/NS_Mob_Strike_Trail` | Rastro padrão da arma do mob (cópia do `NS_Barb_Basic_Trail`) | Abrir e trocar a cor/largura como quiser. O nome **precisa** terminar em `_Trail` |
| `/Game/UI/SkillIndicators/M_Umbra_AimCone` | Cone no chão (o mesmo das skills) | Cor em **TelegraphDangerColor** do componente de mira |

- **Rastro do mob sem arma** (garra/mordida): crie os sockets `TrailTip` e `TrailBase` no esqueleto do mob (ex.: na mão ou na boca). Sem arma na mão e sem esses sockets, o mob fica só com o cone e a piscada.
- **Class Defaults do GameInstance** (categoria `Umbra|Combat|Incoming`): `IncomingStrikeMaxDistance` (2500 uu), `NpcDefaultStrikeTrail` e `ParryFlashColor`.

### 1.4 Guarda sobre a cabeça

Não precisa fazer nada. O nameplate (`UmbraRemoteNameplateWidget`) monta o `IMG_GuardState` logo abaixo do `IMG_CcBreak`.
- Para posicionar à mão, crie um **Image** chamado exatamente `IMG_GuardState` no WBP do nameplate.
- Os ícones e as cores ficam no **Class Defaults**: `GuardRaisedIcon`, `GuardBrokenIcon`, `GuardRaisedTint`, `GuardBrokenTint` e `GuardIconSize`.
- Para voltar a ver o escudo também no HUD, ligue **bShowGuardIconsInHud** no `WBP_ActionStatus`.

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Regra da posição | `src/zone/PositionBonus.hpp` | Classifica frente/flanco/costas pelo yaw do alvo e aplica os limites (dano 50–300%, crítico 0–100) |
| Aplicação | `src/zone/CombatCoreEngine.cpp` | `resolveHitPosition`, com a posição recuada do alvo no golpe action (mesma da cápsula). Dano e crítico entram no `CombatCalculator`. Condições `from_behind` e `from_flank`. |
| Evade | `src/zone/CombatCoreEngine.cpp` | `broadcastEvade` (92 reason 8) para o golpe do mob fora do arco, a skill do mob fora do alcance ou do arco e os i-frames do dash dentro da forma. Manda no máximo 1 a cada 300 ms por player. |
| Toast | `UI/UmbraActionToastWidget.cpp` | Escuta `OnActionToast` do GameInstance: entra com escala, segura e some |
| Evade | `Components/UmbraCombatFloatingTextComponent.cpp` | Reason 8 → `ShowEvade` (tipo `Evade`, ciano) no pawn de quem desviou, local ou remoto |
| Cone + piscada | `Core/UmbraGameInstance.cpp` (`PresentIncomingStrike`) | 167 do mob e 99 de jogador hostil (`GetPvpRelationTo == 2`): `SpawnTelegraph` modo 5 e `UUmbraParryFlashComponent::ArmOn` na janela `[impacto − RTT − ParryWindowSec, impacto − RTT]` |
| Piscada | `Components/UmbraParryFlashComponent.cpp` | Overlay Material nas malhas do atacante só durante a janela; devolve o overlay anterior no fim |
| Rastro do mob | `Core/UmbraGameInstance.cpp` (`StartNpcDefaultStrikeTrail`, ramo `_Trail`) | Arma da mão direita (100) ou o corpo com `TrailTip`; `_Dual_Trail` usa a mão esquerda |
| Disparo | `Core/UmbraGameInstance.cpp` | Lê o fim do 92/103 e o 166 Parried. Manda "Costas!"/"Flanco!" para o texto flutuante e o toast do local. |
| Guarda remota | `Core/UmbraGameInstance.cpp` | `IsPlayerGuardRaised` / `IsPlayerGuardBroken`: local pela previsão do 165, remoto pelo 166 |
| Ícone na cabeça | `UI/UmbraRemoteNameplateWidget.cpp` | `IMG_GuardState` atualizado todo frame (só mexe no widget quando o estado muda) |

> **Não** adicione lógica no Event Graph. O `OnToastShownCosmetic` existe só para som.

## 3) Condições nas skills (Manager → Skills → efeitos)

```json
{ "type": "DOT", "value": 30, "duration": 6, "conditions": { "from_behind": true } }
```

- `from_behind`: o efeito só sai pelas costas.
- `from_flank`: pelo flanco **ou** pelas costas.
- Num efeito DAMAGE, o hit inteiro só sai na posição.
- Num efeito no próprio caster (buff), a posição é a do caster em relação ao alvo da skill.

## 4) QA (PIE com 2 players + 1 mob)

1. **Assassin nas costas do mob:** o número sai maior, com "Costas!" acima dele, e aparece o toast **BACK ATTACK!**. Pela frente, nada.
2. **Pelo lado:** sai "Flanco!" sem toast. Para o Assassin, o dano fica em 115%.
3. **Duelo:**
   - P1 bate nas costas de P2: P1 vê **BACK ATTACK!**, P2 vê **ATINGIDO PELAS COSTAS**;
   - P2 com a guarda erguida virado de costas: a guarda não segura.
4. **Parry:** P2 apara um golpe de P1. P2 vê **PARRY!**, P1 vê **APARADO!**. Contra mob, só o **PARRY!**.
5. **Evade:**
   - sair do arco durante o "!" do mob mostra "Evade" (ciano, perto da cabeça), não "Errou" e nada no centro da tela;
   - dar dash dentro da área do golpe de outro player mostra "Evade" sobre quem desviou, para os dois.
6. **Golpe chegando:**
   - o mob golpeia: aparece o cone vermelho no chão, que enche até o impacto, e a arma deixa rastro;
   - o mob pisca rápido um pouco antes do impacto: erguer a guarda (RMB) nessa piscada dá **PARRY!**;
   - golpe imbloqueável: cone mais forte e sem piscada;
   - duelo: P1 bate em P2 e P2 vê o cone e a piscada em P1. Um aliado não vê nada.
7. **Errou:** continua aparecendo só no erro por precisão, sem toast.
8. **Escudo:**
   - erguer a guarda (RMB) mostra o escudo azul sobre a cabeça, e P2 vê o de P1;
   - na quebra, aparece o ícone vermelho por cerca de 1,2 s;
   - o HUD não mostra mais o escudo.
9. **Chefe:** ligar **Costas protegidas** no perfil e **Salvar**. Pelas costas, não aparece "Costas!" nem o toast.
10. **Manager:** mudar o dano pelas costas do Barbarian para 200% e **Salvar** a classe. Vale sem reiniciar a zone.

| Sintoma | Causa | Ação |
|---------|-------|------|
| Sem toast nenhum | `WBP_ActionToast` fora do HUD | §1.2 passo 3 |
| "Costas!" sai, mas o dano não muda | Classe com 110% (padrão) | Manager → Classes → Posicionamento |
| Sempre "Flanco!", nunca costas | `position_back_arc_deg` = 0 | Fórmulas → Cone das costas |
| Escudo não aparece no outro player | Zone antiga (sem 166 Raised) ou nameplate sem coluna | Reiniciar a zone; criar `IMG_GuardState` à mão |
| "Errou" ao sair do arco do mob | Zone antiga | Reiniciar a zone |
| Sem cone no golpe do mob | Zone antiga (167 de 9 bytes) ou mob a mais de 2500 uu | Reiniciar a zone; `IncomingStrikeMaxDistance` |
| Mob não pisca | `M_Umbra_ParryFlash` ausente (Warning `[UmbraParryFlashComponent]` no log) ou golpe inaparável | Conferir o asset; flag no perfil |
| Piscada parece cedo | É de propósito: adianta um RTT para o parry chegar à zone a tempo | — |
| Mob sem rastro | Sem arma na mão e sem socket `TrailTip` | §1.3 |

## 5) Protocolo (sem opcode novo)

| Opcode | Mudança | Compatibilidade |
|--------|---------|-----------------|
| **92** | Trailing `[positionFlag:u8]` depois do `impactFlags` (0 frente, 1 flanco, 2 costas). Vai junto do bloco `[shake][hitStop][flags]`, que passa a ir também quando só há posição. | Cliente antigo ignora o byte; frame sem posição mantém o tamanho antigo |
| **103** | Trailing `[positionFlag:u8]` depois do `hitStopMs`, com a mesma regra | Idem |
| **92** reason **8** | `Evade`: desvio real, delta 0 | Cliente antigo não mostra nada (delta 0) |
| **167** | Trailing `[reach:u16][arcDeg:u16][yawTenths:i16]` (15 B no total). Reach 0 = sem cone (skill à distância). | Cliente antigo lê só os 9 B; frame de 9 B = sem cone |
| **99** | Trailing `[strikeReach:u16][strikeArcDeg:u16]` depois do `hitShapesJson`, só no básico action de player (arco aproximado das cápsulas) | Cliente antigo ignora; sem os 4 B = sem cone |
