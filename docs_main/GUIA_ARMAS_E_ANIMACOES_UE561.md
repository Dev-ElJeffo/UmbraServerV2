# GUIA — Armas das classes e animações próprias (UE 5.6.1)

## Objetivo

- Malhas reais para as armas das 6 classes, com uma cor por conjunto nível 50.
- Arma encaixada na mão e nas costas, com sockets calculados no rig de cada classe.
- Animações próprias das 6 classes (206 clipes).

O cadastro já foi gravado no banco local em 2026-12-20. Testado no jogo pelo usuário em 2026-12-20 (2ª versão dos clipes e NPCs). Quando as 6 classes estiverem prontas, haverá um repasse geral das animações.

## 0) O que já está pronto

| Peça | Onde |
|---|---|
| Animações | `/Game/Game/Animations/Combat/<Classe>/`: `A_Barb_F_*` (37), `A_DarkMage_F_*` (38), `A_Alchemist_M_*` (40), `A_Martial_M_*` (38), `A_Templar_F_*` (39), `A_Assassin_M_*` (38). Cada classe tem `Dash_F/B/L/R` próprios (repasse de 2026-12-21) |
| Armas normais | `/Game/Models/weapons/<Classe>/SM_<Classe>_<Arma>` |
| Armas lendárias | mesma pasta, `SM_<Classe>_<Arma>_Legend_<Cor>` |
| Materiais | `/Game/Models/weapons/Materials/`: `M_Umbra_Weapon` e os `MI_Weapon_*` |
| Malha líder | `/Game/Characters/Umbra/<Classe>V2/SK_Umbra<F ou M>_<Classe>_Leader`: cópia invisível do corpo, que toca a animação |
| Sockets | `SK_Mannequin`: `HandGrip_*` e `WeaponBack_*` de Barbarian, DarkMage, Alchemist e Martial; `HandGrip_R/L`, `WeaponHip_L` e `ShieldBack` da Templar; `HandGrip_R/L` e `WeaponHip_R/L` do Assassin |

**Armas:** Barbarian = `Axe`; DarkMage = `Scythe`; Alchemist = `Mace`; Assassin = `Dagger` (a mesma nas duas mãos); Templar = `Sword` e `Shield`; Martial = `Cestus_R` e `Cestus_L`.

**Cores por conjunto:**

| Conjunto | Sufixo |
|---|---|
| Fúria | `_Black` |
| Bastião | `_Blue` |
| Gladiador | `_Purple` |
| Caçador | `_Green` |

> Cada cor é uma malha separada. O campo **material** do item pinta todos os slots da malha com um material só, e a arma tem até 4 slots (metal, detalhe, cabo e brilho). Deixe o campo **material** vazio nas armas.

## 1) Antes de testar

1. **Reinicie as zones.** As skills ficam em memória; sem reiniciar, o básico e as skills continuam com a animação antiga. O comando `reload_skills` do Manager também recarrega as skills.
2. **Relogue** nos clientes: as classes são lidas no login.
3. Confira o retargeting do esqueleto (uma vez, vale para todas as classes). Se já fez esse passo, só confira os valores:
   1. Abra `/Game/Characters/Mannequins/Meshes/SK_Mannequin`.
   2. Na aba **Skeleton Tree**, clique na engrenagem e marque **Show Retargeting Options**.
   3. Na coluna **Translation Retargeting**, `pelvis` deve estar em **Animation Scaled**.
   4. `root` e todos os ossos que começam com `ik_` devem estar em **Animation**.
   5. Clique em **Save**.

   Sem isso o quadril não desce nos agachamentos, e os pés é que sobem.
4. Nada a fazer, só saber: cada clipe tem o corpo da classe em **Retarget Source Asset**. Se importar um clipe novo à mão:
   1. Abra o clipe e vá à aba **Asset Details**.
   2. Em **Retarget Source**, escolha **Retarget Source Asset** = `SK_Umbra<F ou M>_<Classe>_Body`.
   3. Clique em **Save**. Sem isso o personagem fica alguns centímetros acima do chão.

## 2) Mudar a cor ou o brilho de uma arma

1. Abra `/Game/Models/weapons/Materials/`.
2. Dê dois cliques no material da parte e da cor. Exemplo: `MI_Weapon_Metal_Blue` é o metal das armas do Bastião.
3. No painel **Details**, marque a caixinha ao lado do parâmetro e mude o valor:

| Parâmetro | O que faz |
|---|---|
| `BaseColor` | Cor principal |
| `EdgeColor` / `EdgeAmount` | Cor e força do fio da lâmina |
| `WearColor` / `WearAmount` | Cor e força do desgaste nas quinas |
| `AOAmount` | Escurece os vãos |
| `Metallic` / `Roughness` | Metal ou fosco; liso ou áspero |
| `RoughnessVariation` / `VariacaoTex` | Manchas na superfície e a textura delas (dá para arrastar outra) |
| `EmissiveColor` / `EmissiveStrength` | Cor e força do brilho (peças `Glow`) |

4. Clique em **Save**. A mudança vale para **todas** as armas que usam esse material.

## 3) Ajustar a posição da arma

### 3.1 Uma arma só (as outras da classe não mudam)

1. Dê dois cliques na malha da arma.
2. **Window → Socket Manager → Create Socket**.
3. Dê o nome `Grip` para ajustar a arma na mão, ou `Back` para ajustar a arma guardada.
4. Mova o socket até o ponto da arma que deve ficar na mão (ou nas costas). **Save**.

### 3.1.1 Rastro e aura na lâmina: `TrailBase` e `TrailTip`

O rastro das skills (VFX `_Trail`) e a aura presa na arma (`_Weapon`) acham a lâmina sozinhos pela **maior
extensão da malha**. Isso funciona em espada, machado, adaga e maça. Em arma cuja lâmina **não segue o maior
eixo**, como a **foice** (cabo comprido, lâmina de lado), o rastro sairia do topo do cabo. Para essas armas:

1. Abra a malha → **Window → Socket Manager → Create Socket**.
2. `TrailTip`: coloque na **ponta da lâmina**.
3. `TrailBase`: coloque na **raiz da lâmina** (onde ela nasce no cabo). Opcional; sem ele a base é calculada do
   `Grip` até a ponta.
4. **Save**.

**Toda foice nova precisa desses dois sockets.** As 6 foices atuais já têm (comum, lendária e as 4 cores).
Sem eles, a arma continua funcionando, só que o rastro fica no cabo.

| Malha | `TrailBase` | `TrailTip` |
|---|---|---|
| `SM_DarkMage_Scythe` | (95, -8, 0) | (70,6, -73,2, 0) |
| `SM_DarkMage_Scythe_Legend` e `_Legend_Black/Blue/Green/Purple` | (103, -8, 0) | (73,6, -80,2, 0) |

Ao criar uma foice nova pelo pipeline, adicione os valores dela em `TRAIL_SOCKETS` no
`tools/ue/import_weapons.py`. Assim a reimportação recria os sockets.

### 3.2 Todas as armas da classe

1. Abra o `SK_Mannequin`.
2. No **Skeleton Tree**, procure o socket da classe, por exemplo `WeaponBack_Barbarian`.
3. Botão direito nele → **Add Preview Asset** → escolha a malha da arma.
4. Mova o socket na janela até ficar bom. **Save**.

> Se mover o `WeaponBack_*`, a mão deixa de pegar a arma no ponto exato ao sacar. Confira o clipe `DrawWeapon` parado em **0,267 s**: a arma das costas e a da mão devem coincidir.

Valores atuais (escala 1,0):

| Socket | Osso | Location (X, Y, Z) | Rotation (Pitch, Yaw, Roll) |
|---|---|---|---|
| `HandGrip_R_Barbarian` | `hand_r` | −9,92; 1,95; 1,07 | 87,00; 130,32; −141,24 |
| `WeaponBack_Barbarian` | `spine_05` | −39,89; −27,62; 17,00 | −30,17; 12,24; 90,00 |
| `HandGrip_R_DarkMage` | `hand_r` | −12,46; 1,85; 1,67 | 78,94; −31,01; 57,95 |
| `WeaponBack_DarkMage` | `spine_05` | −42,17; −22,63; 18,00 | −36,87; 12,24; 90,00 |
| `HandGrip_R_Alchemist` | `hand_r` | −11,83; −0,29; 0,76 | 85,17; −112,42; −34,70 |
| `WeaponBack_Alchemist` | `spine_05` | 9,06; −22,43; 13,00 | −22,78; −169,87; 90,00 |
| `HandGrip_R_Martial` | `hand_r` | −13,54; 0,20; 1,30 | 78,45; −96,41; −18,07 |
| `HandGrip_L_Martial` | `hand_l` | 13,54; −0,20; −1,30 | −78,46; 83,58; 18,07 |

Sockets da Templar (espada na direita e no quadril esquerdo; escudo na esquerda e nas costas, sobre a capa):

| Socket | Osso | Posição | Rotação (Pitch; Yaw; Roll) |
|---|---|---|---|
| `HandGrip_R_Templar` | `hand_r` | −10,58; 2,15; 1,83 | 73,40; −123,81; −32,28 |
| `HandGrip_L_Templar` | `hand_l` | 10,59; −1,92; −1,77 | −73,41; 56,19; −147,73 |
| `WeaponHip_L_Templar` | `pelvis` | 7,97; 9,45; −23,50 | −5,74; −146,22; 0,00 |
| `ShieldBack_Templar` | `spine_05` | −4,77; −21,60; −3,00 | 0,00; 12,24; 90,00 |

Sockets do Assassin (adagas em pegada reversa, com a lâmina saindo pelo lado do mindinho; uma em cada quadril):

| Socket | Osso | Posição | Rotação (Pitch; Yaw; Roll) |
|---|---|---|---|
| `HandGrip_R_Assassin` | `hand_r` | −10,42; −0,04; 0,96 | −75,91; 63,69; 37,45 |
| `HandGrip_L_Assassin` | `hand_l` | 10,42; 0,04; −0,96 | 75,90; −116,28; −37,42 |
| `WeaponHip_R_Assassin` | `pelvis` | 10,17; 0,61; 21,50 | 6,87; −158,84; 0,00 |
| `WeaponHip_L_Assassin` | `pelvis` | 10,17; 0,61; −21,50 | −6,87; −158,84; 0,00 |

Os sockets genéricos dos NPCs não mudaram.

## 4) O que o C++ já faz (não precisa de Graph)

- `UmbraPlayerAppearanceComponent` coloca a arma no socket da classe e aplica `Grip`/`Back` da malha.
- `UmbraCombatStanceComponent` toca sacar/guardar e troca a arma de socket em 267 ms (sacar) e 433 ms (guardar).
- `UmbraNpcAnimInstance` troca idle, andar e correr entre relaxado e combate.

- `UmbraNpcCharacter` usa `SKM_Quinn_Simple` para NPC sem malha cadastrada. Antes copiava a malha do jogador, que agora é invisível. **Precisa compilar o cliente.**

Não houve mudança de PHP nem de protocolo.

## 5) Banco de dados

Em outro banco, rode nesta ordem. Os scripts podem ser repetidos.

```bash
mysql -u root -p umbra_eternum < www/umbra_api/scripts/seed_level50_class_weapons.sql
mysql -u root -p umbra_eternum < www/umbra_api/scripts/set_alchemist_animations.sql
mysql -u root -p umbra_eternum < www/umbra_api/scripts/set_class_animations.sql
mysql -u root -p umbra_eternum < www/umbra_api/scripts/set_class_weapon_meshes.sql
mysql -u root -p umbra_eternum < www/umbra_api/scripts/set_class_leader_meshes.sql
```

> `set_class_leader_meshes.sql` troca a malha que toca a animação. Antes o caminho da classe apontava para um asset que não existe (`SKM_Manny`), o jogo usava a Quinn e esticava os braços e os dedos para as medidas dela.

> `set_class_animations.sql` também grava os dashes de cada classe em `classes.anim_set_json` (`dodge_fwd`, `dodge_bwd`, `dodge_left`, `dodge_right`).

> O ataque básico é lido primeiro da linha `is_basic_attack = 1` da tabela `skills` e só depois de `basic_attacks`. Era essa a causa do básico do Alchemist não funcionar. Os scripts preenchem as duas.

**Voltar atrás:** o estado anterior está em `D:/UmbraArt/backup_ue/2026-12-20/` (`Combat/`, `SK_Mannequin.uasset` e `db_*.json`). Feche o editor antes de copiar os `.uasset` de volta.

## 6) Refazer armas ou clipes por script

```bash
# armas: modela, gera as folhas de conferência e exporta os FBX
bash D:/UmbraArt/weapons/w.sh sheet export
# animações: alchemist | assassin | barbarian | darkmage | martial | templar (nomes de clipes no fim são opcionais; aceita curinga, ex.: Dash_*)
bash D:/UmbraArt/anim/run.sh barbarian bake+sheet+export RuinStrike
```

| Saída | Pasta |
|---|---|
| FBX das armas | `D:/UmbraArt/weapons/export/` |
| FBX das animações | `D:/UmbraArt/anim/<classe>/UmbraAnimExport/` |
| Folhas de quadros | pasta `qa/` de cada um |

Depois de importar clipes, rode `tools/ue/set_retarget_source.py` no editor. Se o corpo de uma classe mudar, rode `tools/ue/make_leader_meshes.py`. Se a pega mudar, rode `set_weapon_sockets.py`.

As armas entram no UE com `tools/ue/import_weapons.py`. Ele **recria as malhas**, então sockets `Grip`/`Back` feitos à mão nelas se perdem. Os `MI_Weapon_*` que já existem são mantidos. Os sockets `TrailBase`/`TrailTip` são recriados pelo próprio script a partir de `TRAIL_SOCKETS` (ver §3.1.1).

### 6.1) Ícones das armas lendárias (nível 50)

Mesmo fluxo dos ícones dos conjuntos: render no Blender, import no UE e `icon_path` no banco. As cores vêm do `COLOR`/`FINISH` do `import_weapons.py` (as mesmas dos `MI_Weapon_*_<Cor>`).

```bash
# 1) render 256 px (Blender, sem janela) -> D:/UmbraArt/weapons/export/icons/ICO_Weapon_<Classe>_<Cor>.png
"C:/Program Files/Blender Foundation/Blender 5.2/blender.exe" -b --factory-startup --python tools/blender/umbra_weapon_icons.py -- [Classe ...]
# 2) no editor, com o PIE fechado (execute_python): tools/ue/import_weapon_icons.py -> /Game/Models/weapons/Icons/
# 3) banco
mysql -u root -p umbra_eternum < www/umbra_api/scripts/set_level50_weapon_icons.sql
```

| Conjunto | Cor do ícone | Asset |
|---|---|---|
| Fúria | `Black` | `/Game/Models/weapons/Icons/ICO_Weapon_<Classe>_Black` |
| Bastião | `Blue` | `..._Blue` |
| Gladiador | `Purple` | `..._Purple` |
| Caçador | `Green` | `..._Green` |

Armas de duas peças aparecem juntas no ícone: espada + escudo (Templar), par de adagas (Assassin), cestus direito + esquerdo (Martial). Se o `DT_ItemIcons` ganhar uma linha `Item_<id>` para a arma, ela vence o `icon_path`.

## 7) QA (PIE)

PIE com **Number of Players ≥ 2**. Repita com as 6 classes.

| Cenário | Esperado |
|---|---|
| Logar | Arma nas costas e idle relaxada, nos dois clientes. O Martial fica sempre com os cestus nas mãos |
| Tecla de combate (Z) | A mão pega a arma nas costas, sem a arma "pular", e termina na guarda |
| Z de novo | A arma volta para as costas |
| Andar e correr nas 4 direções, relaxado e em combate | Pés sem deslizar muito e pernas sem abrir |
| Ataque básico várias vezes | Alterna entre A e B; o dano sai junto com o golpe |
| Cada skill ativa | Animação própria, e o outro cliente vê a mesma |
| Olhar as mãos de perto | Dedos fechados em volta do cabo; punho do Martial fechado dentro do cestus |
| Soco do Martial visto de lado | O braço estica até o fim e a guarda fica afastada do rosto |
| Equipar uma lendária de cada conjunto | Malha na cor do conjunto |
| Templar com lendária | Espada e escudo novos, com a face do escudo para fora |
| Toque duplo numa direção (dash), nas 4 direções | Dash próprio da classe, e o outro cliente vê o mesmo |
| Ficar parado ~10 s, relaxado e em combate | O gesto da classe aparece no meio do idle, sem salto na volta do loop |
| Assassin, tecla Z | As duas mãos tiram as adagas dos quadris e a lâmina fica para trás (pegada reversa) |

## 8) Troubleshooting

| Sintoma | Causa | Ação |
|---|---|---|
| Skill ou básico com a animação antiga | Zone não reiniciada | §1, passo 1 |
| Idle ou corrida antigas | Cliente não relogou | §1, passo 2 |
| Dedos tortos, mãos grandes ou punhos no rosto | Classe sem a malha `_Leader` (SQL não rodou ou cliente não relogou) | §5 e §1, passo 2 |
| NPC sem malha cadastrada fica invisível | Cliente sem a versão nova do `UmbraNpcCharacter.cpp` | Compilar o cliente |
| Personagem flutua | Clipe sem **Retarget Source Asset** | §1, passo 4 |
| Pés sobem no agachamento | Retargeting em *Skeleton* | §1, passo 3 |
| Arma toda de uma cor só | Campo **material** preenchido no item | Limpar o campo no Manager |
| Dash com a animação antiga ou do Manequim | SQL dos dashes não rodou ou o cliente não relogou | §5 e §1, passo 2 |
| Arma "pula" ao sacar | Socket das costas movido | §3.2, conferir em 0,267 s |
| Arma não aparece | Caminho errado no item ou na classe | Conferir o path em §0 |

## 9) Limitações conhecidas

- **Assassin:** em `HamstringCut` (golpe baixo agachado) a adaga esquerda encosta ~4 cm na coxa esquerda por poucos quadros.
- **Templar:** ao sacar e guardar, o escudo troca de lugar em 1 quadro (a mão passa ao lado do ombro, sem alcançar o centro das costas). Nas poses agachadas a ponta do escudo encosta até 7 cm na coxa esquerda por poucos quadros.
- **Contatos:** em alguns golpes o cabo encosta na coxa ou no quadril por até ~10 cm (pior caso: `ChainThrow` da Barbarian).
- **DarkMage:** em `ArcaneCollapse` a lâmina vai até o chão de propósito (é cravada) e o cabo encosta ~3 cm na coxa no fim.
- **Barbarian:** `RuinStrike` fica com ganho 0,65 (no máximo o machado entra 13 cm no chão); as poses-chave foram ampliadas para compensar.
- **Pulso:** vários golpes passam de 64° em 1 quadro (pior caso: `TechnicalCut` do Martial, 71°).
- **Sacar e guardar:** o pulso dobra perto de 90° em 1 ou 2 quadros (Barbarian e DarkMage).
- **Martial:** o passo de combate é alternado, e não o "arrasta-e-vem" do plano. O `buffs` dele ainda usa uma animação emprestada.

## 10) Referência de código

- Blender: `tools/blender/umbra_weapons.py`, `umbra_anim_solver.py`, `umbra_anim_kit.py`, `umbra_anim_scene.py`, `umbra_anim_hands.py` (dedos e pega), `umbra_anim_{alchemist,barbarian,darkmage,martial,templar}.py`
- UE: `tools/ue/import_weapons.py`, `tools/ue/set_weapon_sockets.py`, `make_leader_meshes.py`, `set_retarget_source.py`
- SQL: `www/umbra_api/scripts/set_class_animations.sql`, `set_class_weapon_meshes.sql`, `set_alchemist_animations.sql`, `seed_level50_class_weapons.sql`

**Fim do guia.**
