# GUIA — Barbarian: golpe carregado e fúria (A10, UE 5.6.1)

Primeira mecânica de classe do combate action. Segurar o LMB carrega o próximo golpe. Bloquear, aparar e apanhar enchem a fúria. A zone mede o tempo da carga e decide o dano. O **C++ já faz tudo**: no Editor, só a barra de fúria no `WBP_ActionStatus` (opcional) e os clipes no Manager.

## Objetivo

**Golpe carregado:**
- **Toque** (soltou antes de 0,35 s): o golpe normal sai **na soltura**, e o combo segue a cada toque.
- **Segurar:** só carrega. Nenhum básico sai enquanto o botão está apertado (antes, a repetição do LMB encadeava básicos e a carga nunca enchia).
- Vale para **todas as classes** cujo básico carrega (todas, depois do `add_action_charge_all_classes.sql`). Classe com `charge_max_ms = 0` golpeia no aperto, um golpe por aperto.
- Segurando o LMB mais de **0,35 s**, começa a carga. O personagem anda devagar e gasta estamina. Um anel enche em volta da cruz.
- Soltar dá o golpe carregado, com dano e equilíbrio maiores conforme o tempo segurado (linear até o máximo).
- A partir de uma porcentagem da carga, o golpe tem super armor (não cambaleia).
- A carga é cancelada por guarda, skill, dash, CC, morte ou estamina zerada.

**Fúria** (por classe; hoje só a Barbarian):
- **Ganha:** ao bloquear (pela guarda gasta), no parry e ao tomar golpe.
- **Perde:** cai sozinha alguns segundos depois do último ganho.
- **Efeito:** dano extra passivo proporcional à fúria (PvE e PvP).
- **Carga cheia com fúria:** o golpe carregado cheio consome toda a fúria e ganha um bônus extra.

### Protocolo

Nenhum opcode novo. Todos os campos novos vão no fim do frame e são opcionais, então cliente e zone antigos continuam funcionando.

| Opcode | Mudança |
|--------|---------|
| **164** ActionInput | `kind 2` = carga (`active 1` começa, `0` cancela) |
| **98** BasicAttack | `flags` bit1 (`0x02`) = soltura carregada. O cliente manda `flags 3` |
| **99** broadcast do básico | `[chargePct:u8]` depois de `strikeArcDeg`. `> 0` = golpe carregado (o cliente toca `charge_release`) |
| **165** vitals | `[fury10:u16][furyMax:u16]` só em classe com fúria (frame de 11 B; 7 B = sem fúria). Flag `0x08` = carregando |
| **166** GuardEvent | Evento `9` ChargeStarted (`durationMs` = carga máxima, `sourceId` = % de velocidade andando) e `10` ChargeEnded |

## Dados / Manager

**Manager → Skills** (só no ataque básico da classe, `is_basic_attack`), grupo **"Golpe carregado (A10, só ataque básico)"**:

| Campo | Label | Uso |
|-------|-------|-----|
| `skills.charge_max_ms` | "Carga máxima (ms, 0 = não carrega)" | Tempo até a carga cheia. 0 = a classe não carrega |
| `skills.charge_damage_pct` | "Dano no máximo (%)" | Dano com carga cheia (250 = 2,5×). Linear a partir de 100% |
| `skills.charge_poise_pct` | "Equilíbrio no máximo (%)" | Dano no equilíbrio com carga cheia |
| `skills.charge_stamina_per_sec` | "Estamina por segundo" | Gasto enquanto segura. Estamina zerada cancela |
| `skills.charge_move_speed_pct` | "Andar carregando (%)" | Velocidade andando durante a carga |
| `skills.charge_super_armor_pct` | "Super armor a partir de (%)" | 100 = só na carga cheia; 101 = nunca |

**Manager → Classes**, grupo **"Fúria (combate action, A10)"**:

| Campo | Label | Padrão |
|-------|-------|--------|
| `classes.fury_enabled` | "Classe tem fúria" | Barbarian ligada |
| `classes.fury_max` | "Fúria máxima" | 100 |
| `classes.fury_per_block` | "Por 10 de guarda gasta" | 4 |
| `classes.fury_per_parry` | "Por parry" | 20 |
| `classes.fury_per_hit_taken` | "Por golpe recebido" | 2 |
| `classes.fury_decay_per_sec` | "Perde por segundo" | 8 |
| `classes.fury_decay_delay_ms` | "Atraso até cair (ms)" | 4000 |
| `classes.fury_damage_pct` | "Dano extra cheia (%)" | 15 |
| `classes.fury_charge_bonus_pct` | "Golpe carregado consome (+%)" | 50 |

Depois de salvar, o Manager manda o `reload_*` e a zone recarrega sem reiniciar.

**Clipes** (Manager → Classes → `anim_set_json` da classe):

| Chave | Uso | Vazio |
|-------|-----|-------|
| `charge_hold` | Pose em loop enquanto carrega (montage dinâmica no `DefaultSlot`) | Sem pose; a carga funciona igual |
| `charge_release` | Golpe da soltura | Usa o básico normal |

SQL (já rodado no banco local em 2026-12-24; é idempotente):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_action_charge_fury.sql
```

O SQL liga a carga no básico da Barbarian (skill 91, `charge_max_ms = 1200`) e a fúria na classe 1.

Carga nas outras classes (já rodado em 2026-12-24; só preenche básico com `charge_max_ms = 0`):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_action_charge_all_classes.sql
```

| Classe | Carga | Dano | Equilíbrio | Andar | Estamina/s | Super armor |
|--------|-------|------|------------|-------|------------|-------------|
| Templar | 1000 ms | 200% | 350% | 45% | 10 | carga cheia |
| Assassin | 700 ms | 180% | 150% | 60% | 12 | nunca |
| Martial | 900 ms | 200% | 250% | 50% | 10 | carga cheia |
| DarkMage | 1100 ms | 230% | 150% | 50% | 8 | nunca |
| Alchemist | 1100 ms | 220% | 200% | 50% | 8 | nunca |

O cliente sabe se o básico carrega pelo `aim.charge_max_ms` que o `get_available_skills.php` devolve (helper `skill_aim_json`). Os clipes de cada classe (`charge_hold`/`charge_release`) estão descritos em `docs_main/PLANO_MIGRACAO_ACTION_UE561.md` §4.1.

---

## 0) Pré-requisitos

1. Rebuild do editor (os binds novos aparecem na reflexão). Junto com a A13, precisa ser **rebuild completo**.
2. **Parar o PIE** antes de editar o Designer.
3. SQL aplicado e PHP sincronizado (já feito).
4. `zone_server` recompilado e reiniciado.

---

## 1) Designer — `WBP_ActionStatus` (opcional)

Sem fazer nada, o C++ cria uma barra fina de fúria logo abaixo do `GuardGroup`. Para ter layout próprio:

### 1.1 Hierarquia

```
[painel das barras]
  GuardGroup          ← já existe
  FuryGroup           ← NOVO (HorizontalBox ou Overlay)
    FuryBar           ← NOVO (ProgressBar)
    FuryText          ← NOVO (TextBlock, opcional)
```

### 1.2 Criar

1. Hierarchy → botão direito no painel do `GuardGroup` → **Horizontal Box**. Renomear para `FuryGroup`.
2. Dentro dele: **Progress Bar** → `FuryBar`; **Text** → `FuryText`.
3. **Is Variable** ligado nos três. **Visibility** = **Collapsed** (o C++ mostra em classe com fúria).
4. **Compile** + **Save**.

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `FuryBar` | `UProgressBar` | Não | Fúria atual / máxima; muda para `FuryFullColor` quando cheia |
| `FuryText` | `UTextBlock` | Não | "42 / 100" |
| `FuryGroup` | `UWidget` | Não | Some em classe sem fúria |

Cores em **Class Defaults**: `FuryColor`, `FuryFullColor`, `AutoFuryBarHeight`.
Anel da cruz (`UmbraCrosshairWidget`, sem WBP): `ChargeRingRadius`, `ChargeRingColor`, `ChargeRingFullColor`.

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| `UUmbraActionVitalsComponent::TickCharge` | `UmbraEternumUE/Source/UmbraEternumUE/Components/UmbraActionVitalsComponent.cpp` | LMB segurado ≥ `ChargeHoldThresholdSec` → 164 kind 2; soltar → `TryChargedRelease`; anda na velocidade da carga; sem corrida |
| `UUmbraBasicAttackComponent::TryChargedRelease` | `.../Components/UmbraBasicAttackComponent.cpp` | 98 com flags 3 na direção da cruz e prevê o `charge_release` |
| `UUmbraGameInstance` | `.../Core/UmbraGameInstance.cpp` | Lê a fúria (165), a carga (166 eventos 9/10) e o `chargePct` (99); pose de carga nos outros players |
| `UUmbraNpcAnimInstance` | `.../Animation/UmbraNpcAnimInstance.cpp` | Carrega `charge_hold`/`charge_release`; `SetChargePose` em loop |
| `UUmbraActionStatusWidget` | `.../UI/UmbraActionStatusWidget.cpp` | Barra de fúria (cria se faltar) |
| `UUmbraCrosshairWidget` | `.../UI/UmbraCrosshairWidget.cpp` | Anel da carga em volta da cruz |
| `ActionVitals` | `src/zone/ActionVitals.hpp` | Carga no relógio da zone, gasto de estamina, fúria (ganho, queda, bônus) |
| `CombatCoreEngine` | `src/zone/CombatCoreEngine.cpp` | Multiplicadores de dano/equilíbrio, super armor, cancelamentos, fúria no bloqueio/parry/dano |

---

## 3) QA (PIE com 2 players)

Player A = Barbarian; player B = outra classe.

1. A segura o LMB: **nenhum** golpe sai; depois de 0,35 s, o anel aparece e A anda devagar. Tocar rápido várias vezes: o combo segue normal, um golpe por toque. B vê a pose de carga (se `charge_hold` estiver cadastrado).
2. A solta com o anel cheio num mob: o número de dano é bem maior que o do toque.
3. A segura e ergue a guarda (RMB): a carga cancela, e o anel some.
4. A segura com pouca estamina: a carga cai quando a estamina zera.
5. A bloqueia golpes do mob: a barra de fúria sobe. Parry: sobe 20. Depois de 4 s sem ganhar, cai.
6. Fúria cheia + carga cheia: o golpe consome toda a fúria.
7. Player B (sem fúria): nem barra de fúria nem anel ao segurar o LMB.
8. Manager: mudar `charge_max_ms` para 600 e salvar. Sem reiniciar a zone, o anel enche na metade do tempo.

| Sintoma | Causa | Ação |
|---------|-------|------|
| Segurar o LMB não mostra o anel | Básico sem `charge_max_ms`, ou zone antiga | Conferir Manager → Skills (skill 91) e reiniciar a zone |
| Anel aparece e some logo | Estamina baixa ou CC | Esperar a estamina encher |
| Barra de fúria não aparece | Classe sem `fury_enabled`, ou zone antiga (165 com 7 B) | Ligar no Manager → Classes e reiniciar a zone |
| Soltura toca o golpe normal | `charge_release` vazio no `anim_set_json` | Cadastrar o clipe |
| Golpe carregado não cambaleia o alvo | `charge_poise_pct` baixo, ou o alvo está em super armor | Ajustar no Manager |

## 4) Limites da v1

- **Básico à distância** (projétil, A9): desde a carga em todas as classes, o projétil carregado leva o bônus de dano e de equilíbrio até o acerto.
- O toque sai na soltura: cerca de 0,1 s mais tarde que no aperto (decisão do usuário, para segurar nunca soltar básico).
- **Velocidade andando na carga:** só no cliente. A zone aceita a velocidade normal (sem teto de velocidade, decisão anterior).
