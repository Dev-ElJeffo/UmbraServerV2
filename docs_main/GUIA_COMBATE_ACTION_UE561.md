# GUIA — Combate action: magnetismo da mira e básico com cápsula (UE 5.6.1)

Na câmera de ação (V), o LMB ataca na direção da cruz, com ou sem alvo. A **zone** decide quem foi acertado: no contato do golpe ela testa as cápsulas daquele golpe do combo contra onde o atacante via cada alvo (compensação de latência). Não há auto-ataque nesse modo, e a cruz "puxa" o alvo mais perto dela.

**O C++ já resolve tudo.** Não há asset novo, WBP novo nem nó de Blueprint. Plano e fases seguintes (estamina, corrida, bloqueio): `docs_main/PLANO_COMBATE_ACTION_UE561.md`.

## Objetivo

- **Modo action (V):**
  - O LMB só golpeia com a **arma sacada** (tecla de sacar/guardar, opcode 119). Com a arma guardada, ou no meio da anim de sacar, o clique é ignorado.
  - O LMB golpeia na direção da cruz (o personagem vira para lá).
  - Acerta quem estiver na cápsula do golpe, até N alvos.
  - Golpe no ar não apaga o alvo.
- **Magnetismo (A0):** não precisa cobrir o alvo com o ponto central.
  - Vale o mais perto da cruz, num raio.
  - O alvo atual fica até sair de um raio maior.
  - A cruz fica avermelhada quando há alvo.
- **Skills:** a de alvo único (sem mira) vai em quem está na cruz. As de mira continuam usando o ponto da cruz.
- **Modo clássico** (sem V): nada muda (alvo + auto-ataque).
- **Opcodes:** **98** e **99** ganham campos no fim do pacote. Opcode novo, nenhum.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `skills.hit_shapes_json` | Manager → **Skills** → skill **ataque básico** da classe → grade **Cápsulas de acerto do combate action** | Cápsulas por golpe do combo. Vazio = reta à frente até o **Alcance** |
| `combat_formula_settings.action_lagcomp_max_ms` | Manager → **Fórmulas de combate** → **Combate action** → "Compensação de latência máx." | Até quanto a zone volta no tempo (padrão 200 ms; 0 = desligada) |
| `combat_formula_settings.action_max_targets` | idem → "Alvos por golpe" | Alvos por golpe (padrão 3) |
| `combat_formula_settings.action_debug_shapes` | idem → **Desenhar cápsulas** | Manda as cápsulas ao cliente para desenhar |

SQL (uma vez):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_action_combat.sql
```

---

## 0) Pré-requisitos

1. Rebuild do módulo `UmbraEternumUE`.
2. `zone_server` recompilado e reiniciado (`cmake --build . --config Release --target zone_server`).
3. SQL acima aplicado.
4. PHP sincronizado com o WAMP: `scripts_main\sync_umbra_api_to_wamp.bat`. Mudaram `api/admin/skill_admin_helpers.php`, `api/admin/save_combat_formulas.php` e `helpers/combat_formula_helper.php`.
5. Manager recompilado (`dotnet build tools/UmbraManagerWpf/UmbraManager.sln`).

**Assets:** nenhum novo.

---

## 1) Manager — cápsulas do golpe

As medidas são em cm a partir do **pé** do atacante:
- **Frente** é para onde a mira aponta (o personagem vira para lá);
- **Direita** é o lado direito dele;
- **Golpe** segue a ordem dos clipes do **Caminho da animação** (1 a 8). Com **0** em todas as linhas, a cápsula vale para todos os golpes.

1. **Skills** → filtrar a classe → abrir a skill de **ataque básico**.
2. Na grade **Cápsulas de acerto do combate action**, clicar **+ Cápsula** (até 3 por golpe).
3. Preencher:

| Coluna | Exemplo | Efeito |
|--------|---------|--------|
| Golpe | 1 | Golpe do combo |
| Início frente / Início direita | 30 / -80 | Começo do arco (aqui, à esquerda e perto) |
| Fim frente / Fim direita | 170 / 60 | Fim do arco (à frente e à direita) |
| Raio | 55 | Espessura (o corpo do alvo soma ~40) |
| Altura | 160 | Diferença de altura máxima entre os pés |

4. **Salvar**. O Manager manda `reload_skills`, e a zone lê as cápsulas novas sem reiniciar.

Dicas:
- Para um golpe horizontal (da esquerda para a direita), use uma cápsula de um lado ao outro. Para um 360°, use 2 ou 3 cápsulas em volta.
- Para uma estocada, use uma cápsula reta e fina, à frente.
- Golpe sem linha = reta à frente até o **Alcance** do básico.

### Ver as cápsulas no jogo

1. Manager → **Fórmulas de combate** → **Combate action** → ligar **Desenhar cápsulas** → **Salvar**.
2. No PIE, abrir o console (**`**) e digitar `umbra.ShowHitCapsules 1`.
3. A cada golpe action, as cápsulas aparecem em laranja no chão do atacante, até o contato.
4. Ao terminar, desligue **Desenhar cápsulas**: em produção ela só gasta banda.

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Magnetismo | `Components/UmbraPlayerSelectionComponent.cpp` | `FindAimAssistTarget` (raio na tela, alvo grudento, linha de visão); `SelectAimAssistTargetIfNew` |
| Cruz | `UI/UmbraCrosshairWidget.cpp` | Cor `TargetColor` e traços abertos com alvo |
| LMB | `UmbraEternumUEPlayerController.cpp` | No modo action, golpeia (não abre seleção nem menu); ligar V solta o auto-ataque |
| Golpe | `Components/UmbraBasicAttackComponent.cpp` | Exige `IsWeaponDrawnAndReady`; mira (alvo da cruz ou ponto sob ela), vira o personagem, 98 action |
| Arma sacada | `Components/UmbraCombatStanceComponent.cpp` | `IsWeaponDrawnAndReady`: postura de combate e a troca de socket do sacar já feita |
| Auto-ataque | `Components/UmbraAutoAttackComponent.cpp` | Não engaja no modo action |
| Atraso de visão | `Network/NetMovementClient.cpp` | `GetViewDelayMs` = RTT/2 + atraso de exibição dos remotos |
| Skill de alvo | `Core/UmbraGameInstance.cpp` (`UseSkill`) | `aim_mode 0` vai no alvo da cruz |
| Depuração | `Core/UmbraGameInstance.cpp` (opcode 99) | `umbra.ShowHitCapsules` desenha as cápsulas |
| Zone | `src/zone/CombatCoreEngine.cpp` | `resolveActionBasicHit`: cápsulas + histórico de posições + dano por alvo |

> **Não** adicione lógica no Event Graph.

### Ajustes no BP (opcionais)

`BP_ThirdPersonPlayerController` → componente **PlayerSelectionComponent** → **Umbra|AimAssist**. A tabela completa está em `GUIA_FLUIDEZ_COMBATE_UE561.md` §12.6.

---

## 3) Protocolo

| Opcode | Campos novos (no fim) | Frame antigo |
|--------|------------------------|--------------|
| 98 | `[flags:u8]` (bit0 = golpe action) `[aimYawCdeg:i16]` (graus × 100) `[viewDelayMs:u16]` | 10 bytes = golpe com alvo, como antes |
| 99 | `[aimYawCdeg:i16][hitShapesJson:u16+UTF-8 ≤ 512]` depois do `comboStep` | Termina no `comboStep`: sem direção, sem cápsulas |

A zone limita o recuo a `action_lagcomp_max_ms`. Um cliente que mente o atraso ganha no máximo esse tanto.

---

## 4) QA (PIE, Number of Players ≥ 2)

**Preparação:**
- SQL rodado, zone reiniciada, **Desenhar cápsulas** ligado e `umbra.ShowHitCapsules 1`.
- Para o teste de latência: lagsim no Editor Preferences → **Level Editor → Play → Multiplayer Options** (ou o simlag da zone), com 100–150 ms.

0. **Arma guardada:** com V ligado e a arma nas costas, clicar o LMB não faz nada. Saque a arma e clique de novo: agora golpeia.
1. **Golpe sem alvo:** com V ligado, a arma sacada e nada selecionado, clicar o LMB olhando para o vazio.
   - O personagem golpeia para onde a cruz aponta.
   - O combo avança e a cápsula aparece.
   - Não sai dano nem erro.
2. **Mob na cápsula:** golpear um mob à frente. Sai dano no contato (número e tremor), e o mob vira alvo.
3. **Vários mobs:** três mobs juntos à frente. Cada golpe acerta até **Alvos por golpe** (padrão 3).
4. **Magnetismo:**
   - Mirar perto de um mob, sem cobrir ele: a cruz fica vermelha e o golpe vira para ele.
   - Com dois mobs juntos, o alvo não fica trocando.
5. **Skill de alvo único:** com a cruz perto de outro mob, usar uma skill sem mira. Ela vai no mob da cruz.
6. **Modo clássico:** desligar o V. LMB seleciona e o auto-ataque volta como antes.
7. **PvP (duelo, 2 players):**
   - O player A golpeia B andando de lado. Com lagsim, deve acertar quando, na tela de A, B estava na cápsula.
   - Se A golpeia um aliado fora de duelo, não sai dano.
8. **Lagsim alto (300 ms):** o golpe ainda acerta pela posição de até 200 ms atrás (teto). Em B, às vezes parece que tomou de longe; é o preço da compensação, regulável no Manager.

---

## 5) Troubleshooting

| Sintoma | Causa | Ação |
|---------|-------|------|
| LMB não faz nada no modo action | Arma guardada | Sacar a arma (tecla de sacar/guardar) |
| LMB não faz nada no modo action | Cursor visível (janela aberta ou Alt) | Fechar a janela ou soltar o Alt |
| O golpe sai, mas nunca acerta | `hit_shapes_json` com a frente negativa ou o raio pequeno | Ver as cápsulas (`umbra.ShowHitCapsules 1`) e corrigir no Manager |
| As cápsulas não aparecem | **Desenhar cápsulas** desligado, CVar 0 ou zone sem o SQL | Ligar os dois; conferir no log da zone "action: ... cápsulas visíveis" |
| Acerta o alvo que já fugiu | Compensação alta | Reduzir **Compensação de latência máx.** |
| Erra o alvo andando, com ping | Compensação 0 ou baixa | Subir (150–200 ms) |
| Acerta mais de um alvo | Normal: **Alvos por golpe** | Colocar 1 se quiser alvo único |
| A skill de alvo vai no mob errado | O magnetismo pegou outro mais perto da cruz | Mirar em cima do alvo desejado |
| Log da zone: "hit_shapes_json inválido" | JSON quebrado no banco | Reabrir a skill no Manager e salvar a grade de novo |

**Fim do guia.**
