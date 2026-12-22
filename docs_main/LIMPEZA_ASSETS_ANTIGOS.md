# Limpeza de assets antigos (pré-V2) — lista para depois

Levantamento de 2026-12-22, feito depois que as malhas V2 viraram o padrão das 6 classes. **Nada daqui foi apagado.** A pasta `/Game/Characters/CharacterMeshes/Hair/BarbarianHair` (23 assets) já foi apagada.

## Como a lista foi montada

- Foram varridos 725 assets nas pastas antigas: `Characters/Anims_`, `Characters/CharacterMeshes`, `Characters/Item_Meshes`, `Characters/MobMeshes`, `Characters/Umbra/{AlchTest,AssTest,Barbarian,Base,BaseTest,BaseTest_02}`, `Models/*` (pastas de teste e placeholder) e `Widgets/UI/ClassSelectorItem`.
- Um asset conta como **em uso** quando aparece em alguma das fontes abaixo:
  - um caminho `/Game/...` no banco `umbra_eternum` (dump completo);
  - um caminho no `Source/` ou no `Config/` do UE;
  - uma referência de um asset fora do conjunto varrido (Asset Registry);
  - uma dependência de outro asset que já está em uso.
- **Exceção:** os caminhos de `classes.feet_mesh_path` e `classes.arms_mesh_path` não contam como uso. São colunas mortas: o cliente nunca lê e o PHP só repassa.
- **Limite:** um caminho guardado como texto dentro de um Blueprint não aparece no Asset Registry. Na hora de apagar, use o `bulk_delete` do editor, que mantém o asset ainda referenciado. Tudo continua recuperável pelo git do submódulo.

## Passos quando for limpar

1. Fechar o PIE (o editor recusa salvar ou apagar com ele rodando).
2. Refazer a varredura: algo pode ter passado a ser usado depois desta data.
3. Backup das linhas e depois o SQL abaixo (só com OK):
   ```sql
   UPDATE classes SET feet_mesh_path = NULL, arms_mesh_path = NULL;
   ```
4. Apagar no editor os assets da seção **Livres**. Esse passo vai **junto** com o 3: as malhas que só essas colunas apontam estão nesta lista.
5. **Fix Up Redirectors** em `/Game/Characters` e `/Game/Models`. Depois, compilar e testar no PIE: login, criação, troca de equipamento, NPCs e arena.
6. Commit no submódulo (`UmbraEternumUE`) e depois o bump do ponteiro no principal.

## Ainda em uso (não apagar sem mudar a origem antes)

| O que | Usado por | Para liberar |
|---|---|---|
| `barbarian_test_*`, `barb_accurig/boot`/`glove`, `dm_*_01`, `martial_*_01`, `tp_*_01`, `Assassin_Itens` (assarmor/assbelt/assboots), `Umbra/BaseTest_02/femarmor02_low` | `item_templates` 41, 44, 45 (Metal Mágico Umbral) e 118, 119, 120, 123, 124, 125, 127, 130, 131, 133, 135 (tropa de subjulgação); 14 cópias nos inventários | Apontar os itens para as malhas V2 ou desativá-los |
| `Anims_/WukongManny/Attack_B_Fast`, `Attack_PrimaryA`, `Primary_Melee_D_Slow_REcovery_MSA` | `npc_skills` #1, `npc_templates` #10 e #26, `anim_set_json` da classe 6 | Trocar pelas animações novas |
| `NPC/Knights_Guards/knight_01/knight` | `npc_templates` #25 | Fica (NPC) |
| `MobMeshes/goblinmagician`, `goblinranger`, `orc` | `npc_templates` 22–24 | Fica (mobs) |
| `Models/GoldPlateTemplar/GoldenPlateTemplarRIGGED` | `npc_templates` #26 | Trocar a malha do NPC |
| `Item_Meshes/Templar_Itens/Weapons/shield` e `sword_001` | `SK_Mannequin` (sockets/preview) | Tirar o preview do SK_Mannequin |
| `Umbra/Barbarian/Armor/T_Barb_F_Leather_BC`/`_N`/`_ORM` | `M_Umbra_PBR_Master` (padrão dos parâmetros) | Trocar o padrão no master |
| `Models/char01rig/char001/MAT_Translucent` | `BP_RemotePlayer` | Trocar o material no BP |
| `Widgets/UI/ClassSelectorItem/BP_*_Placeholder` + malhas (`Assassin_Placeholder`, `Monk_Placeholder`, `cleric_01_test`, `templar_01_test`, `DarkMage_01_Test`, `Barbarian_01_test/NewFolder1`) | Fallback `GetPlaceholderClassForID` no C++ e mapas | Tirar o fallback do código, depois apagar |

## Livres (590 assets, ~670 MB)

| Pasta | Livres |
|---|---|
| `/Game/Characters/Anims_/Magic_Sword_Slash` | 5 |
| `/Game/Characters/Anims_/WukongManny` | 218 |
| `/Game/Characters/Anims_/magic_sword_slash_Anim` | 1 |
| `/Game/Characters/CharacterMeshes/AlchemistMeshes` | 10 |
| `/Game/Characters/CharacterMeshes/BarbarianMeshes` | 109 |
| `/Game/Characters/CharacterMeshes/DarkMageMeshes` | 10 |
| `/Game/Characters/CharacterMeshes/MartialMeshes` | 14 |
| `/Game/Characters/CharacterMeshes/NPC` | 2 |
| `/Game/Characters/CharacterMeshes/NewFolder` | 19 |
| `/Game/Characters/CharacterMeshes/TemplarMeshes` | 6 |
| `/Game/Characters/Item_Meshes/Assassin_Itens` | 6 |
| `/Game/Characters/MobMeshes/goblinmagician` | 1 |
| `/Game/Characters/Umbra/AlchTest` | 6 |
| `/Game/Characters/Umbra/AssTest` | 6 |
| `/Game/Characters/Umbra/Barbarian` | 30 |
| `/Game/Characters/Umbra/Base` | 18 |
| `/Game/Characters/Umbra/BaseTest` | 3 |
| `/Game/Characters/Umbra/BaseTest_02` | 12 |
| `/Game/Models/Assassin_Placeholder` | 3 |
| `/Game/Models/Barbarian_01` | 4 |
| `/Game/Models/Barbarian_01_test` | 11 |
| `/Game/Models/Barbarian_Placeholder` | 5 |
| `/Game/Models/Cleric_Placeholder` | 13 |
| `/Game/Models/DarkMage` | 3 |
| `/Game/Models/FemaleEquip` | 21 |
| `/Game/Models/Fm_01` | 3 |
| `/Game/Models/GoldPlateTemplar` | 26 |
| `/Game/Models/Templar_Placeholder` | 2 |
| `/Game/Models/char01rig` | 13 |
| `/Game/Models/tP-testando` | 5 |
| `/Game/Models/testebase` | 5 |

### Lista completa

**`/Game/Characters/Anims_/Magic_Sword_Slash`**

```
/Game/Characters/Anims_/Magic_Sword_Slash/StickLine
/Game/Characters/Anims_/Magic_Sword_Slash/magic_sword_slash
/Game/Characters/Anims_/Magic_Sword_Slash/magic_sword_slash_Anim
/Game/Characters/Anims_/Magic_Sword_Slash/magic_sword_slash_PhysicsAsset
/Game/Characters/Anims_/Magic_Sword_Slash/magic_sword_slash_Skeleton
```

**`/Game/Characters/Anims_/WukongManny`**

```
/Game/Characters/Anims_/WukongManny/Ability_E
/Game/Characters/Anims_/WukongManny/Attack_A_Fast
/Game/Characters/Anims_/WukongManny/Attack_A_Fast_MSA
/Game/Characters/Anims_/WukongManny/Attack_A_Med
/Game/Characters/Anims_/WukongManny/Attack_A_Med_MSA
/Game/Characters/Anims_/WukongManny/Attack_A_Slow
/Game/Characters/Anims_/WukongManny/Attack_A_Slow_MSA
/Game/Characters/Anims_/WukongManny/Attack_A_Slow_Recovery
/Game/Characters/Anims_/WukongManny/Attack_A_Slow_Recovery_MSA
/Game/Characters/Anims_/WukongManny/Attack_B_Fast_MSA
/Game/Characters/Anims_/WukongManny/Attack_B_Med
/Game/Characters/Anims_/WukongManny/Attack_B_Med_MSA
/Game/Characters/Anims_/WukongManny/Attack_B_Slow
/Game/Characters/Anims_/WukongManny/Attack_B_Slow_MSA
/Game/Characters/Anims_/WukongManny/Attack_B_Slow_Recovery
/Game/Characters/Anims_/WukongManny/Attack_B_Slow_Recovery_MSA
/Game/Characters/Anims_/WukongManny/Attack_C_Fast
/Game/Characters/Anims_/WukongManny/Attack_C_Fast_MSA
/Game/Characters/Anims_/WukongManny/Attack_C_Med
/Game/Characters/Anims_/WukongManny/Attack_C_Med_MSA
/Game/Characters/Anims_/WukongManny/Attack_C_Slow
/Game/Characters/Anims_/WukongManny/Attack_C_Slow_MSA
/Game/Characters/Anims_/WukongManny/Attack_C_Slow_Recovery
/Game/Characters/Anims_/WukongManny/Attack_C_Slow_Recovery_MSA
/Game/Characters/Anims_/WukongManny/Attack_D_Fast
/Game/Characters/Anims_/WukongManny/Attack_D_Fast_MSA
/Game/Characters/Anims_/WukongManny/Attack_D_Med
/Game/Characters/Anims_/WukongManny/Attack_D_Med_MSA
/Game/Characters/Anims_/WukongManny/Attack_D_Slow
/Game/Characters/Anims_/WukongManny/Attack_D_Slow_MSA
/Game/Characters/Anims_/WukongManny/Attack_D_Slow_Recovery
/Game/Characters/Anims_/WukongManny/Attack_D_Slow_Recovery_MSA
/Game/Characters/Anims_/WukongManny/Attack_Melee_Air
/Game/Characters/Anims_/WukongManny/Attack_Melee_Air_MSA
/Game/Characters/Anims_/WukongManny/Attack_PrimaryB
/Game/Characters/Anims_/WukongManny/Attack_PrimaryC
/Game/Characters/Anims_/WukongManny/Attack_RMB
/Game/Characters/Anims_/WukongManny/Bound
/Game/Characters/Anims_/WukongManny/Cast
/Game/Characters/Anims_/WukongManny/Cast_MSA
/Game/Characters/Anims_/WukongManny/Combat_Mode_Additive
/Game/Characters/Anims_/WukongManny/Death
/Game/Characters/Anims_/WukongManny/DoublePain
/Game/Characters/Anims_/WukongManny/Emote_ComeHere
/Game/Characters/Anims_/WukongManny/Emote_MonkeyTaunt
/Game/Characters/Anims_/WukongManny/Emote_Sleepy
/Game/Characters/Anims_/WukongManny/Emote_StaffSpin
/Game/Characters/Anims_/WukongManny/Evade_Mode_Additive
/Game/Characters/Anims_/WukongManny/Evade_Mode_Additive_MSA
/Game/Characters/Anims_/WukongManny/Face_tests
/Game/Characters/Anims_/WukongManny/FrontEnd_FutureKing
/Game/Characters/Anims_/WukongManny/FrontEnd_Pose
/Game/Characters/Anims_/WukongManny/HitReact_Back
/Game/Characters/Anims_/WukongManny/HitReact_Front
/Game/Characters/Anims_/WukongManny/HitReact_Left
/Game/Characters/Anims_/WukongManny/HitReact_Right
/Game/Characters/Anims_/WukongManny/Idle
/Game/Characters/Anims_/WukongManny/Idle_Zero_Pose
/Game/Characters/Anims_/WukongManny/Jump_Apex
/Game/Characters/Anims_/WukongManny/Jump_Land
/Game/Characters/Anims_/WukongManny/Jump_Pad
/Game/Characters/Anims_/WukongManny/Jump_Recovery
/Game/Characters/Anims_/WukongManny/Jump_Recovery_Additive
/Game/Characters/Anims_/WukongManny/Jump_Start
/Game/Characters/Anims_/WukongManny/Knockback
/Game/Characters/Anims_/WukongManny/Knockfwd
/Game/Characters/Anims_/WukongManny/LevelStart
/Game/Characters/Anims_/WukongManny/Melee_Air_Attack
/Game/Characters/Anims_/WukongManny/Melee_Air_Attack_MSA
/Game/Characters/Anims_/WukongManny/PrimaryAttack_A_Slow
/Game/Characters/Anims_/WukongManny/PrimaryAttack_A_Slow_MSA
/Game/Characters/Anims_/WukongManny/PrimaryAttack_B_Slow
/Game/Characters/Anims_/WukongManny/PrimaryAttack_B_Slow_MSA
/Game/Characters/Anims_/WukongManny/PrimaryAttack_C_Slow
/Game/Characters/Anims_/WukongManny/PrimaryAttack_C_Slow_MSA
/Game/Characters/Anims_/WukongManny/Primary_Attack_A_Fast_V1
/Game/Characters/Anims_/WukongManny/Primary_Attack_A_Fast_V1_MSA
/Game/Characters/Anims_/WukongManny/Primary_Attack_A_Normal
/Game/Characters/Anims_/WukongManny/Primary_Attack_A_Normal_MSA
/Game/Characters/Anims_/WukongManny/Primary_Attack_A_Slow
/Game/Characters/Anims_/WukongManny/Primary_Attack_A_Slow_InMotion_Recovery
/Game/Characters/Anims_/WukongManny/Primary_Attack_A_Slow_InMotion_Recovery_MSA
/Game/Characters/Anims_/WukongManny/Primary_Attack_A_Slow_MSA
/Game/Characters/Anims_/WukongManny/Primary_Attack_A_Slow_Recovery
/Game/Characters/Anims_/WukongManny/Primary_Attack_A_Slow_Recovery_MSA
/Game/Characters/Anims_/WukongManny/Primary_Attack_B_Fast_InMotion
/Game/Characters/Anims_/WukongManny/Primary_Attack_B_Fast_InMotion_MSA
/Game/Characters/Anims_/WukongManny/Primary_Attack_B_Normal
/Game/Characters/Anims_/WukongManny/Primary_Attack_B_Normal_InMotion
/Game/Characters/Anims_/WukongManny/Primary_Attack_B_Normal_InMotion_MSA
/Game/Characters/Anims_/WukongManny/Primary_Attack_B_Normal_MSA
/Game/Characters/Anims_/WukongManny/Primary_Attack_B_Slow
/Game/Characters/Anims_/WukongManny/Primary_Attack_B_Slow_InMotion
/Game/Characters/Anims_/WukongManny/Primary_Attack_B_Slow_InMotion_MSA
/Game/Characters/Anims_/WukongManny/Primary_Attack_B_Slow_InMotion_Recovery
/Game/Characters/Anims_/WukongManny/Primary_Attack_B_Slow_InMotion_Recovery_MSA
/Game/Characters/Anims_/WukongManny/Primary_Attack_B_Slow_MSA
/Game/Characters/Anims_/WukongManny/Primary_Attack_B_Slow_Recovery
/Game/Characters/Anims_/WukongManny/Primary_Attack_B_Slow_Recovery_MSA
/Game/Characters/Anims_/WukongManny/Primary_Attack_Fast_InMotion
/Game/Characters/Anims_/WukongManny/Primary_Attack_Fast_InMotion_MSA
/Game/Characters/Anims_/WukongManny/Primary_Attack_Fast_V1
/Game/Characters/Anims_/WukongManny/Primary_Attack_Fast_V1_MSA
/Game/Characters/Anims_/WukongManny/Primary_Attack_Normal
/Game/Characters/Anims_/WukongManny/Primary_Attack_Normal_InMotion
/Game/Characters/Anims_/WukongManny/Primary_Attack_Normal_InMotion_MSA
/Game/Characters/Anims_/WukongManny/Primary_Attack_Normal_MSA
/Game/Characters/Anims_/WukongManny/Primary_Attack_Slow
/Game/Characters/Anims_/WukongManny/Primary_Attack_Slow_InMotion
/Game/Characters/Anims_/WukongManny/Primary_Attack_Slow_InMotion_MSA
/Game/Characters/Anims_/WukongManny/Primary_Attack_Slow_InMotion_Recovery
/Game/Characters/Anims_/WukongManny/Primary_Attack_Slow_InMotion_Recovery_MSA
/Game/Characters/Anims_/WukongManny/Primary_Attack_Slow_MSA
/Game/Characters/Anims_/WukongManny/Primary_Attack_Slow_Recovery
/Game/Characters/Anims_/WukongManny/Primary_Attack_Slow_Recovery_MSA
/Game/Characters/Anims_/WukongManny/Primary_Melee_A_Slow
/Game/Characters/Anims_/WukongManny/Primary_Melee_A_Slow_MSA
/Game/Characters/Anims_/WukongManny/Primary_Melee_A_Slow_Recovery
/Game/Characters/Anims_/WukongManny/Primary_Melee_A_Slow_Recovery_MSA
/Game/Characters/Anims_/WukongManny/Primary_Melee_Air
/Game/Characters/Anims_/WukongManny/Primary_Melee_Air_MSA
/Game/Characters/Anims_/WukongManny/Primary_Melee_B_Slow
/Game/Characters/Anims_/WukongManny/Primary_Melee_B_Slow_MSA
/Game/Characters/Anims_/WukongManny/Primary_Melee_B_Slow_Recovery
/Game/Characters/Anims_/WukongManny/Primary_Melee_B_Slow_Recovery_MSA
/Game/Characters/Anims_/WukongManny/Primary_Melee_C_Slow
/Game/Characters/Anims_/WukongManny/Primary_Melee_C_Slow_MSA
/Game/Characters/Anims_/WukongManny/Primary_Melee_C_Slow_Recovery
/Game/Characters/Anims_/WukongManny/Primary_Melee_C_Slow_Recovery_MSA
/Game/Characters/Anims_/WukongManny/Primary_Melee_D_Slow
/Game/Characters/Anims_/WukongManny/Primary_Melee_D_Slow_MSA
/Game/Characters/Anims_/WukongManny/Primary_Melee_D_Slow_REcovery
/Game/Characters/Anims_/WukongManny/Primary_Melee_E_Slow
/Game/Characters/Anims_/WukongManny/Primary_Melee_E_Slow_MSA
/Game/Characters/Anims_/WukongManny/Primary_Melee_E_Slow_Recovery
/Game/Characters/Anims_/WukongManny/Primary_Melee_E_Slow_Recovery_MSA
/Game/Characters/Anims_/WukongManny/Primary_Swing1_Fast
/Game/Characters/Anims_/WukongManny/Primary_Swing1_Fast_Additive
/Game/Characters/Anims_/WukongManny/Primary_Swing1_Fast_Additive_v2
/Game/Characters/Anims_/WukongManny/Primary_Swing1_Fast_v2
/Game/Characters/Anims_/WukongManny/Primary_Swing1_Medium
/Game/Characters/Anims_/WukongManny/Primary_Swing1_Medium_Additive
/Game/Characters/Anims_/WukongManny/Primary_Swing1_Medium_Additive_v2
/Game/Characters/Anims_/WukongManny/Primary_Swing1_Medium_v2
/Game/Characters/Anims_/WukongManny/Primary_Swing1_Recovery
/Game/Characters/Anims_/WukongManny/Primary_Swing1_Recovery_Additive
/Game/Characters/Anims_/WukongManny/Primary_Swing1_Recovery_Additive_v2
/Game/Characters/Anims_/WukongManny/Primary_Swing1_Recovery_v2
/Game/Characters/Anims_/WukongManny/Primary_Swing1_Slow
/Game/Characters/Anims_/WukongManny/Primary_Swing1_Slow_Additive
/Game/Characters/Anims_/WukongManny/Primary_Swing2_Fast
/Game/Characters/Anims_/WukongManny/Primary_Swing2_Fast_Additive
/Game/Characters/Anims_/WukongManny/Primary_Swing2_Fast_Additive_v2
/Game/Characters/Anims_/WukongManny/Primary_Swing2_Fast_v2
/Game/Characters/Anims_/WukongManny/Primary_Swing2_Medium
/Game/Characters/Anims_/WukongManny/Primary_Swing2_Medium_Additive
/Game/Characters/Anims_/WukongManny/Primary_Swing2_Medium_Additive_v2
/Game/Characters/Anims_/WukongManny/Primary_Swing2_Medium_v2
/Game/Characters/Anims_/WukongManny/Primary_Swing2_Recovery
/Game/Characters/Anims_/WukongManny/Primary_Swing2_Recovery_Additive
/Game/Characters/Anims_/WukongManny/Primary_Swing2_Recovery_Additive_v2
/Game/Characters/Anims_/WukongManny/Primary_Swing2_Recovery_v2
/Game/Characters/Anims_/WukongManny/Primary_Swing2_Slow
/Game/Characters/Anims_/WukongManny/Primary_Swing2_Slow_Additive
/Game/Characters/Anims_/WukongManny/Primary_Swing3_Fast
/Game/Characters/Anims_/WukongManny/Primary_Swing3_Fast_Additive
/Game/Characters/Anims_/WukongManny/Primary_Swing3_Fast_Additive_v2
/Game/Characters/Anims_/WukongManny/Primary_Swing3_Fast_v2
/Game/Characters/Anims_/WukongManny/Primary_Swing3_Medium
/Game/Characters/Anims_/WukongManny/Primary_Swing3_Medium_Additive
/Game/Characters/Anims_/WukongManny/Primary_Swing3_Medium_Additive_v2
/Game/Characters/Anims_/WukongManny/Primary_Swing3_Medium_v2
/Game/Characters/Anims_/WukongManny/Primary_Swing3_Recovery
/Game/Characters/Anims_/WukongManny/Primary_Swing3_Recovery_Additive
/Game/Characters/Anims_/WukongManny/Primary_Swing3_Recovery_Additive_v2
/Game/Characters/Anims_/WukongManny/Primary_Swing3_Recovery_v2
/Game/Characters/Anims_/WukongManny/Primary_Swing3_Slow
/Game/Characters/Anims_/WukongManny/Primary_Swing3_Slow_Additive
/Game/Characters/Anims_/WukongManny/Q_Fall_Loop
/Game/Characters/Anims_/WukongManny/Q_Flip_Bwd
/Game/Characters/Anims_/WukongManny/Q_Flip_Fwd
/Game/Characters/Anims_/WukongManny/Q_Slam
/Game/Characters/Anims_/WukongManny/Q_Slam_FallLoop
/Game/Characters/Anims_/WukongManny/Q_Slam_MSA
/Game/Characters/Anims_/WukongManny/RMB_Evade_CC
/Game/Characters/Anims_/WukongManny/RMB_Evade_CD
/Game/Characters/Anims_/WukongManny/RMB_Evade_CU
/Game/Characters/Anims_/WukongManny/RMB_Evade_Pose_A
/Game/Characters/Anims_/WukongManny/RMB_Evade_Pose_B
/Game/Characters/Anims_/WukongManny/RMB_Evade_Pose_C
/Game/Characters/Anims_/WukongManny/RMB_Evade_Start_Loop_CC
/Game/Characters/Anims_/WukongManny/RMB_Evade_Start_Loop_CD
/Game/Characters/Anims_/WukongManny/RMB_Evade_Start_Loop_CU
/Game/Characters/Anims_/WukongManny/RMB_Hit
/Game/Characters/Anims_/WukongManny/RMB_Hit_Down
/Game/Characters/Anims_/WukongManny/RMB_Hit_Down_MSA
/Game/Characters/Anims_/WukongManny/RMB_Hit_MSA
/Game/Characters/Anims_/WukongManny/RMB_Hit_Up
/Game/Characters/Anims_/WukongManny/RMB_Hit_Up_MSA
/Game/Characters/Anims_/WukongManny/RMB_Push
/Game/Characters/Anims_/WukongManny/RMB_Push_Down
/Game/Characters/Anims_/WukongManny/RMB_Push_Down_MSA
/Game/Characters/Anims_/WukongManny/RMB_Push_MSA
/Game/Characters/Anims_/WukongManny/RMB_Push_Up
/Game/Characters/Anims_/WukongManny/RMB_Push_Up_MSA
/Game/Characters/Anims_/WukongManny/RMB_Targeting_Loop
/Game/Characters/Anims_/WukongManny/RMB_Targeting_Loop_MSA
/Game/Characters/Anims_/WukongManny/RMB_Targeting_Start
/Game/Characters/Anims_/WukongManny/RMB_Targeting_Start_MSA
/Game/Characters/Anims_/WukongManny/Recall
/Game/Characters/Anims_/WukongManny/Recall_FutureKingSkin
/Game/Characters/Anims_/WukongManny/Recall_GreatSageSkin
/Game/Characters/Anims_/WukongManny/Respawn
/Game/Characters/Anims_/WukongManny/SelectScreen_IdleBreak
/Game/Characters/Anims_/WukongManny/SelectScreen_Loop
/Game/Characters/Anims_/WukongManny/SelectScreen_Start
/Game/Characters/Anims_/WukongManny/Stun_Loop
/Game/Characters/Anims_/WukongManny/Stun_Start
```

**`/Game/Characters/Anims_`**

```
/Game/Characters/Anims_/magic_sword_slash_Anim
```

**`/Game/Characters/CharacterMeshes/AlchemistMeshes`**

```
/Game/Characters/CharacterMeshes/AlchemistMeshes/ChatGPT_Image_19_de_set__de_2026__18_05_41
/Game/Characters/CharacterMeshes/AlchemistMeshes/Material
/Game/Characters/CharacterMeshes/AlchemistMeshes/alch_arms
/Game/Characters/CharacterMeshes/AlchemistMeshes/alch_arms_PhysicsAsset
/Game/Characters/CharacterMeshes/AlchemistMeshes/alch_body
/Game/Characters/CharacterMeshes/AlchemistMeshes/alch_body_PhysicsAsset
/Game/Characters/CharacterMeshes/AlchemistMeshes/alch_feet
/Game/Characters/CharacterMeshes/AlchemistMeshes/alch_feet_PhysicsAsset
/Game/Characters/CharacterMeshes/AlchemistMeshes/alch_head
/Game/Characters/CharacterMeshes/AlchemistMeshes/alch_head_PhysicsAsset
```

**`/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantest3`**

```
/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantest3/BARBAFEET3
/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantest3/BARBAFEET3_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantest3/BARBARMS3
/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantest3/BARBARMS3_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantest3/BARBBODY3
/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantest3/BARBBODY3_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantest3/BARBHEADY3
/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantest3/BARBHEADY3_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantest3/MAT_Barbarian
/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantest3/Material_002
/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantest3/low-color__1_
```

**`/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantestbody`**

```
/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantestbody/barbarian_test_armor_01
/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantestbody/barbarian_test_armor_01_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantestbody/barbarian_test_body_01
/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantestbody/barbarian_test_body_01_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantestbody/barbarian_test_feet_01
/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantestbody/barbarian_test_feet_01_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantestbody/barbarian_test_hands_01
/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantestbody/barbarian_test_hands_01_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantestbody/barbarian_test_head_01
/Game/Characters/CharacterMeshes/BarbarianMeshes/Barbariantestbody/barbarian_test_head_01_PhysicsAsset
```

**`/Game/Characters/CharacterMeshes/BarbarianMeshes`**

```
/Game/Characters/CharacterMeshes/BarbarianMeshes/Material_002
```

**`/Game/Characters/CharacterMeshes/BarbarianMeshes/armor_01`**

```
/Game/Characters/CharacterMeshes/BarbarianMeshes/armor_01/Material_004
/Game/Characters/CharacterMeshes/BarbarianMeshes/armor_01/fm_armor_02
/Game/Characters/CharacterMeshes/BarbarianMeshes/armor_01/fm_armor_02_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/armor_01/part_0000012-color
```

**`/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig`**

```
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/Material_athletic_female_3d_model
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/Material_athletic_female_3d_model_001
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/Material_athletic_female_3d_model_Diffuse
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/Material_athletic_female_3d_model_Opacity
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/NEW
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/NEW_Anim_0_Open_A_UE5
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/NEW_Anim_0_T-Pose
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/NEW_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/armor
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/armor_Anim_Armature_Armature_0_Open_A_UE5
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/armor_Anim_Armature_Armature_0_T-Pose
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/armor_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/b9608b10_6a98_4091_87da_1eee6ab5a1ad
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/body
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/body_Anim_Armature_Armature_0_Open_A_UE5
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/body_Anim_Armature_Armature_0_T-Pose
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/body_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/boot_Anim_Armature_Armature_0_Open_A_UE5
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/boot_Anim_Armature_Armature_0_T-Pose
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/e36b2f28_14e5_46a5_a9d9_e1ea47af560f_001
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/femhead_01
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/femhead_01_fbx_basecolor
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/glove_Anim_Armature_Armature_0_Open_A_UE5
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/glove_Anim_Armature_Armature_0_T-Pose
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/headtest
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/headtest_Anim_Armature_Armature_0_Open_A_UE5
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/headtest_Anim_Armature_Armature_0_T-Pose
/Game/Characters/CharacterMeshes/BarbarianMeshes/barb_accurig/headtest_PhysicsAsset
```

**`/Game/Characters/CharacterMeshes/BarbarianMeshes/barbarian_fullbody`**

```
/Game/Characters/CharacterMeshes/BarbarianMeshes/barbarian_fullbody/Barbarian_Base
/Game/Characters/CharacterMeshes/BarbarianMeshes/barbarian_fullbody/Barbarian_Base_Anim_0_Open_A_UE5
/Game/Characters/CharacterMeshes/BarbarianMeshes/barbarian_fullbody/Barbarian_Base_Anim_0_T-Pose
/Game/Characters/CharacterMeshes/BarbarianMeshes/barbarian_fullbody/Barbarian_Base_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/barbarian_fullbody/Material_tripo_55e3acde_1b80_47d0_8042_c1a96e96685f_001
/Game/Characters/CharacterMeshes/BarbarianMeshes/barbarian_fullbody/Material_tripo_55e3acde_1b80_47d0_8042_c1a96e96685f_001_Diffuse
```

**`/Game/Characters/CharacterMeshes/BarbarianMeshes/barbarianbase`**

```
/Game/Characters/CharacterMeshes/BarbarianMeshes/barbarianbase/Material_tripo_55e3acde_1b80_47d0_8042_c1a96e96685f_001
/Game/Characters/CharacterMeshes/BarbarianMeshes/barbarianbase/barbarian_base_rig
/Game/Characters/CharacterMeshes/BarbarianMeshes/barbarianbase/barbarian_base_rig_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/barbarianbase/muscular_humanoid_3d_model_basecolor
```

**`/Game/Characters/CharacterMeshes/BarbarianMeshes/barbariantest2`**

```
/Game/Characters/CharacterMeshes/BarbarianMeshes/barbariantest2/Material_002
/Game/Characters/CharacterMeshes/BarbarianMeshes/barbariantest2/arms_barb_02
/Game/Characters/CharacterMeshes/BarbarianMeshes/barbariantest2/arms_barb_02_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/barbariantest2/body_barb_02
/Game/Characters/CharacterMeshes/BarbarianMeshes/barbariantest2/body_barb_02_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/barbariantest2/feet_barb_02
/Game/Characters/CharacterMeshes/BarbarianMeshes/barbariantest2/feet_barb_02_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/barbariantest2/head_barb_02
/Game/Characters/CharacterMeshes/BarbarianMeshes/barbariantest2/head_barb_02_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/barbariantest2/low-color__1_
/Game/Characters/CharacterMeshes/BarbarianMeshes/barbariantest2/normalbarb
```

**`/Game/Characters/CharacterMeshes/BarbarianMeshes`**

```
/Game/Characters/CharacterMeshes/BarbarianMeshes/fm_arms_01
/Game/Characters/CharacterMeshes/BarbarianMeshes/fm_arms_01_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/fm_arms_2
/Game/Characters/CharacterMeshes/BarbarianMeshes/fm_arms_2_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/fm_body_01
/Game/Characters/CharacterMeshes/BarbarianMeshes/fm_body_01_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/fm_body_2
/Game/Characters/CharacterMeshes/BarbarianMeshes/fm_body_2_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/fm_body_full
/Game/Characters/CharacterMeshes/BarbarianMeshes/fm_body_full_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/fm_feet_01
/Game/Characters/CharacterMeshes/BarbarianMeshes/fm_feet_01_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/fm_feet_2
/Game/Characters/CharacterMeshes/BarbarianMeshes/fm_feet_2_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/fm_head_01
/Game/Characters/CharacterMeshes/BarbarianMeshes/fm_head_01_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/fm_head_2
/Game/Characters/CharacterMeshes/BarbarianMeshes/fm_head_2_PhysicsAsset
```

**`/Game/Characters/CharacterMeshes/BarbarianMeshes/newbarbarian`**

```
/Game/Characters/CharacterMeshes/BarbarianMeshes/newbarbarian/Material_002
/Game/Characters/CharacterMeshes/BarbarianMeshes/newbarbarian/Q2Dpx
/Game/Characters/CharacterMeshes/BarbarianMeshes/newbarbarian/barbarianARMS
/Game/Characters/CharacterMeshes/BarbarianMeshes/newbarbarian/barbarianARMS_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/newbarbarian/barbarianBODY
/Game/Characters/CharacterMeshes/BarbarianMeshes/newbarbarian/barbarianBODY_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/newbarbarian/barbarianFEET
/Game/Characters/CharacterMeshes/BarbarianMeshes/newbarbarian/barbarianFEET_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/newbarbarian/barbarianHEAD
/Game/Characters/CharacterMeshes/BarbarianMeshes/newbarbarian/barbarianHEAD_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/newbarbarian/normalbarb
```

**`/Game/Characters/CharacterMeshes/BarbarianMeshes/novo_teste_barbarian`**

```
/Game/Characters/CharacterMeshes/BarbarianMeshes/novo_teste_barbarian/body
/Game/Characters/CharacterMeshes/BarbarianMeshes/novo_teste_barbarian/body_PhysicsAsset
/Game/Characters/CharacterMeshes/BarbarianMeshes/novo_teste_barbarian/tripo_mat_2884e667
```

**`/Game/Characters/CharacterMeshes/BarbarianMeshes`**

```
/Game/Characters/CharacterMeshes/BarbarianMeshes/part_0000-color__7_
/Game/Characters/CharacterMeshes/BarbarianMeshes/part_0000-normal__7_
```

**`/Game/Characters/CharacterMeshes/DarkMageMeshes`**

```
/Game/Characters/CharacterMeshes/DarkMageMeshes/Material
/Game/Characters/CharacterMeshes/DarkMageMeshes/dm_body_01
/Game/Characters/CharacterMeshes/DarkMageMeshes/dm_body_01_PhysicsAsset
/Game/Characters/CharacterMeshes/DarkMageMeshes/dm_feet_01
/Game/Characters/CharacterMeshes/DarkMageMeshes/dm_feet_01_PhysicsAsset
/Game/Characters/CharacterMeshes/DarkMageMeshes/dm_hands_01
/Game/Characters/CharacterMeshes/DarkMageMeshes/dm_hands_01_PhysicsAsset
/Game/Characters/CharacterMeshes/DarkMageMeshes/dm_head_01
/Game/Characters/CharacterMeshes/DarkMageMeshes/dm_head_01_PhysicsAsset
/Game/Characters/CharacterMeshes/DarkMageMeshes/mesh_rep_0_ori_repair_quad-color__2_
```

**`/Game/Characters/CharacterMeshes/MartialMeshes`**

```
/Game/Characters/CharacterMeshes/MartialMeshes/Material_body
/Game/Characters/CharacterMeshes/MartialMeshes/martial_body_01
/Game/Characters/CharacterMeshes/MartialMeshes/martial_body_01_PhysicsAsset
/Game/Characters/CharacterMeshes/MartialMeshes/martial_chest_01
/Game/Characters/CharacterMeshes/MartialMeshes/martial_chest_01_PhysicsAsset
/Game/Characters/CharacterMeshes/MartialMeshes/martial_feet_01
/Game/Characters/CharacterMeshes/MartialMeshes/martial_feet_01_PhysicsAsset
/Game/Characters/CharacterMeshes/MartialMeshes/martial_hands_01
/Game/Characters/CharacterMeshes/MartialMeshes/martial_hands_01_PhysicsAsset
/Game/Characters/CharacterMeshes/MartialMeshes/martial_head_01
/Game/Characters/CharacterMeshes/MartialMeshes/martial_head_01_PhysicsAsset
/Game/Characters/CharacterMeshes/MartialMeshes/martial_helmet_01
/Game/Characters/CharacterMeshes/MartialMeshes/martial_helmet_01_PhysicsAsset
/Game/Characters/CharacterMeshes/MartialMeshes/mesh_rep_0_ori_repair_quad-color
```

**`/Game/Characters/CharacterMeshes/NPC/Knights_Guards/knight_01`**

```
/Game/Characters/CharacterMeshes/NPC/Knights_Guards/knight_01/knight_Anim_0_Open_A_UE5
/Game/Characters/CharacterMeshes/NPC/Knights_Guards/knight_01/knight_Anim_0_T-Pose
```

**`/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/Materials`**

```
/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/Materials/Darkness___
/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/Materials/Eye_Material
/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/Materials/Main_MAterial_
/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/Materials/New_Cloth_Material_
/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/Materials/Spear
```

**`/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/StaticMeshes`**

```
/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/StaticMeshes/Object_10
/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/StaticMeshes/Object_4
/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/StaticMeshes/Object_6
/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/StaticMeshes/Object_8
/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/StaticMeshes/Object_9
```

**`/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/Textures`**

```
/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/Textures/lizard_kin_warrior_character_rig_texture_0
/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/Textures/lizard_kin_warrior_character_rig_texture_1
/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/Textures/lizard_kin_warrior_character_rig_texture_2
/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/Textures/lizard_kin_warrior_character_rig_texture_3
/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/Textures/lizard_kin_warrior_character_rig_texture_4
/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/Textures/lizard_kin_warrior_character_rig_texture_5
/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/Textures/lizard_kin_warrior_character_rig_texture_6
/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/Textures/lizard_kin_warrior_character_rig_texture_7
/Game/Characters/CharacterMeshes/NewFolder/lizard_kin_warrior_character_rig/Textures/lizard_kin_warrior_character_rig_texture_8
```

**`/Game/Characters/CharacterMeshes/TemplarMeshes`**

```
/Game/Characters/CharacterMeshes/TemplarMeshes/mesh_rep_0_ori_repair_quad004-color
/Game/Characters/CharacterMeshes/TemplarMeshes/tp_BODY_01
/Game/Characters/CharacterMeshes/TemplarMeshes/tp_arms_01
/Game/Characters/CharacterMeshes/TemplarMeshes/tp_feet_01
/Game/Characters/CharacterMeshes/TemplarMeshes/tp_head_01
/Game/Characters/CharacterMeshes/TemplarMeshes/tp_mat
```

**`/Game/Characters/Item_Meshes/Assassin_Itens`**

```
/Game/Characters/Item_Meshes/Assassin_Itens/MAT_Asspats
/Game/Characters/Item_Meshes/Assassin_Itens/asspants
/Game/Characters/Item_Meshes/Assassin_Itens/asspants_PhysicsAsset
/Game/Characters/Item_Meshes/Assassin_Itens/asspants_basecolor
/Game/Characters/Item_Meshes/Assassin_Itens/asspants_metallic
/Game/Characters/Item_Meshes/Assassin_Itens/asspants_normal
```

**`/Game/Characters/MobMeshes/goblinmagician`**

```
/Game/Characters/MobMeshes/goblinmagician/Material_001
```

**`/Game/Characters/Umbra/AlchTest`**

```
/Game/Characters/Umbra/AlchTest/Material_001
/Game/Characters/Umbra/AlchTest/maletestbody
/Game/Characters/Umbra/AlchTest/maletestbody_PhysicsAsset
/Game/Characters/Umbra/AlchTest/maletesthead
/Game/Characters/Umbra/AlchTest/maletesthead_PhysicsAsset
/Game/Characters/Umbra/AlchTest/mesh_rep_0_ori_repair_quad002-color
```

**`/Game/Characters/Umbra/AssTest`**

```
/Game/Characters/Umbra/AssTest/Material_0
/Game/Characters/Umbra/AssTest/assbasecolor
/Game/Characters/Umbra/AssTest/assrigbody
/Game/Characters/Umbra/AssTest/assrigbody_PhysicsAsset
/Game/Characters/Umbra/AssTest/assrighead
/Game/Characters/Umbra/AssTest/assrighead_PhysicsAsset
```

**`/Game/Characters/Umbra/Barbarian/Armor`**

```
/Game/Characters/Umbra/Barbarian/Armor/MI_Barb_F_Bone
/Game/Characters/Umbra/Barbarian/Armor/MI_Barb_F_Fur
/Game/Characters/Umbra/Barbarian/Armor/MI_Barb_F_Leather
/Game/Characters/Umbra/Barbarian/Armor/MI_Barb_F_LeatherDark
/Game/Characters/Umbra/Barbarian/Armor/MI_Barb_F_Metal
/Game/Characters/Umbra/Barbarian/Armor/M_Barb_Bone
/Game/Characters/Umbra/Barbarian/Armor/M_Barb_Fur
/Game/Characters/Umbra/Barbarian/Armor/M_Barb_Leather
/Game/Characters/Umbra/Barbarian/Armor/M_Barb_LeatherDark
/Game/Characters/Umbra/Barbarian/Armor/M_Barb_Metal
/Game/Characters/Umbra/Barbarian/Armor/SK_Barb_F_Boots
/Game/Characters/Umbra/Barbarian/Armor/SK_Barb_F_Boots_PhysicsAsset
/Game/Characters/Umbra/Barbarian/Armor/SK_Barb_F_Bracers
/Game/Characters/Umbra/Barbarian/Armor/SK_Barb_F_Bracers_PhysicsAsset
/Game/Characters/Umbra/Barbarian/Armor/SK_Barb_F_Chest
/Game/Characters/Umbra/Barbarian/Armor/SK_Barb_F_Chest_PhysicsAsset
/Game/Characters/Umbra/Barbarian/Armor/SK_Barb_F_Legs
/Game/Characters/Umbra/Barbarian/Armor/SK_Barb_F_Legs_PhysicsAsset
/Game/Characters/Umbra/Barbarian/Armor/T_Barb_F_Bone_BC
/Game/Characters/Umbra/Barbarian/Armor/T_Barb_F_Bone_N
/Game/Characters/Umbra/Barbarian/Armor/T_Barb_F_Bone_ORM
/Game/Characters/Umbra/Barbarian/Armor/T_Barb_F_Fur_BC
/Game/Characters/Umbra/Barbarian/Armor/T_Barb_F_Fur_N
/Game/Characters/Umbra/Barbarian/Armor/T_Barb_F_Fur_ORM
/Game/Characters/Umbra/Barbarian/Armor/T_Barb_F_LeatherDark_BC
/Game/Characters/Umbra/Barbarian/Armor/T_Barb_F_LeatherDark_N
/Game/Characters/Umbra/Barbarian/Armor/T_Barb_F_LeatherDark_ORM
/Game/Characters/Umbra/Barbarian/Armor/T_Barb_F_Metal_BC
/Game/Characters/Umbra/Barbarian/Armor/T_Barb_F_Metal_N
/Game/Characters/Umbra/Barbarian/Armor/T_Barb_F_Metal_ORM
```

**`/Game/Characters/Umbra/Base`**

```
/Game/Characters/Umbra/Base/Arms
/Game/Characters/Umbra/Base/Feet
/Game/Characters/Umbra/Base/Hands
/Game/Characters/Umbra/Base/Head
/Game/Characters/Umbra/Base/Legs
/Game/Characters/Umbra/Base/MAT_UmbraF_Base
/Game/Characters/Umbra/Base/SK_UmbraF_Base_Body
/Game/Characters/Umbra/Base/SK_UmbraF_Base_Body_PhysicsAsset
/Game/Characters/Umbra/Base/SK_UmbraF_Base_Head
/Game/Characters/Umbra/Base/SK_UmbraF_Base_Head_PhysicsAsset
/Game/Characters/Umbra/Base/SK_UmbraM_Base_Body
/Game/Characters/Umbra/Base/SK_UmbraM_Base_Body_PhysicsAsset
/Game/Characters/Umbra/Base/SK_UmbraM_Base_Head
/Game/Characters/Umbra/Base/SK_UmbraM_Base_Head_PhysicsAsset
/Game/Characters/Umbra/Base/Torso
/Game/Characters/Umbra/Base/mesh_UmbraF_Skin_BaseColor
/Game/Characters/Umbra/Base/mesh_UmbraF_Skin_Normal
/Game/Characters/Umbra/Base/mesh_UmbraF_Skin_OcclusionRoughnessMetallic
```

**`/Game/Characters/Umbra/BaseTest`**

```
/Game/Characters/Umbra/BaseTest/Material_tripo_55e3acde_1b80_47d0_8042_c1a96e96685f_001_002
/Game/Characters/Umbra/BaseTest/model
/Game/Characters/Umbra/BaseTest/model_PhysicsAsset
```

**`/Game/Characters/Umbra/BaseTest_02`**

```
/Game/Characters/Umbra/BaseTest_02/Basecolor
/Game/Characters/Umbra/BaseTest_02/FULLARMOR_fbx_basecolor
/Game/Characters/Umbra/BaseTest_02/M_Femhead01
/Game/Characters/Umbra/BaseTest_02/M_femarmor-01
/Game/Characters/Umbra/BaseTest_02/M_fembody
/Game/Characters/Umbra/BaseTest_02/femarmor01
/Game/Characters/Umbra/BaseTest_02/femarmor01_PhysicsAsset
/Game/Characters/Umbra/BaseTest_02/fembody
/Game/Characters/Umbra/BaseTest_02/fembody_PhysicsAsset
/Game/Characters/Umbra/BaseTest_02/femhead01
/Game/Characters/Umbra/BaseTest_02/femhead01_PhysicsAsset
/Game/Characters/Umbra/BaseTest_02/headbasecolor
```

**`/Game/Models/Assassin_Placeholder/StaticMeshes/Cleric_Placeholder/Materials`**

```
/Game/Models/Assassin_Placeholder/StaticMeshes/Cleric_Placeholder/Materials/material_0_007
```

**`/Game/Models/Assassin_Placeholder/StaticMeshes/Cleric_Placeholder/StaticMeshes`**

```
/Game/Models/Assassin_Placeholder/StaticMeshes/Cleric_Placeholder/StaticMeshes/Cleric_Placeholder
```

**`/Game/Models/Assassin_Placeholder/StaticMeshes/Cleric_Placeholder/Textures`**

```
/Game/Models/Assassin_Placeholder/StaticMeshes/Cleric_Placeholder/Textures/material_0
```

**`/Game/Models/Barbarian_01`**

```
/Game/Models/Barbarian_01/BODY_FULL_UV_BASE_RIGGED
/Game/Models/Barbarian_01/BODY_FULL_UV_BASE_RIGGED_PhysicsAsset
/Game/Models/Barbarian_01/Material_athletic_female_3d_model
/Game/Models/Barbarian_01/athletic_female_3d_model-color
```

**`/Game/Models/Barbarian_01_test`**

```
/Game/Models/Barbarian_01_test/Material_0
```

**`/Game/Models/Barbarian_01_test/NewFolder`**

```
/Game/Models/Barbarian_01_test/NewFolder/Barb_Mat
/Game/Models/Barbarian_01_test/NewFolder/Material_0
/Game/Models/Barbarian_01_test/NewFolder/Mesh_0
/Game/Models/Barbarian_01_test/NewFolder/Mesh_1
/Game/Models/Barbarian_01_test/NewFolder/barb_no_riggingr
/Game/Models/Barbarian_01_test/NewFolder/basecolor_barbarian
/Game/Models/Barbarian_01_test/NewFolder/basecolor_barbarian2
```

**`/Game/Models/Barbarian_01_test`**

```
/Game/Models/Barbarian_01_test/barb_01_texture_test
/Game/Models/Barbarian_01_test/barb_blender
/Game/Models/Barbarian_01_test/barb_blender_PhysicsAsset
```

**`/Game/Models/Barbarian_Placeholder/Barbarian_F_Placeholder/Materials`**

```
/Game/Models/Barbarian_Placeholder/Barbarian_F_Placeholder/Materials/Material_012
```

**`/Game/Models/Barbarian_Placeholder/Barbarian_F_Placeholder/StaticMeshes`**

```
/Game/Models/Barbarian_Placeholder/Barbarian_F_Placeholder/StaticMeshes/Barbarian_F_Placeholder
```

**`/Game/Models/Barbarian_Placeholder/Barbarian_F_Placeholder/Textures`**

```
/Game/Models/Barbarian_Placeholder/Barbarian_F_Placeholder/Textures/texture_pbr_v128
/Game/Models/Barbarian_Placeholder/Barbarian_F_Placeholder/Textures/texture_pbr_v128_metallic-texture_pbr_v128_roughness
/Game/Models/Barbarian_Placeholder/Barbarian_F_Placeholder/Textures/texture_pbr_v128_normal
```

**`/Game/Models/Cleric_Placeholder`**

```
/Game/Models/Cleric_Placeholder/Material_002
```

**`/Game/Models/Cleric_Placeholder/Materials`**

```
/Game/Models/Cleric_Placeholder/Materials/material_0_007
```

**`/Game/Models/Cleric_Placeholder/NewFolder`**

```
/Game/Models/Cleric_Placeholder/NewFolder/BaseCleric_
/Game/Models/Cleric_Placeholder/NewFolder/BaseCleric__PhysicsAsset
/Game/Models/Cleric_Placeholder/NewFolder/BaseCleric__Skeleton
/Game/Models/Cleric_Placeholder/NewFolder/Material_002
/Game/Models/Cleric_Placeholder/NewFolder/basecolorclericteste1
```

**`/Game/Models/Cleric_Placeholder/StaticMeshes`**

```
/Game/Models/Cleric_Placeholder/StaticMeshes/Cleric_Placeholder
```

**`/Game/Models/Cleric_Placeholder/Textures`**

```
/Game/Models/Cleric_Placeholder/Textures/material_0
```

**`/Game/Models/Cleric_Placeholder`**

```
/Game/Models/Cleric_Placeholder/basecleric_rig
/Game/Models/Cleric_Placeholder/basecleric_rig_PhysicsAsset
/Game/Models/Cleric_Placeholder/basecleric_rig_Skeleton
/Game/Models/Cleric_Placeholder/basecolorclericteste1
```

**`/Game/Models/DarkMage/Materials`**

```
/Game/Models/DarkMage/Materials/model_013
```

**`/Game/Models/DarkMage/StaticMeshes`**

```
/Game/Models/DarkMage/StaticMeshes/DarkMage
```

**`/Game/Models/DarkMage/Textures`**

```
/Game/Models/DarkMage/Textures/shaded
```

**`/Game/Models/FemaleEquip`**

```
/Game/Models/FemaleEquip/Material_002
/Game/Models/FemaleEquip/Material_004
/Game/Models/FemaleEquip/Material_006
/Game/Models/FemaleEquip/armorrigged
/Game/Models/FemaleEquip/armorrigged_PhysicsAsset
/Game/Models/FemaleEquip/bootsrigged
/Game/Models/FemaleEquip/bootsrigged_PhysicsAsset
/Game/Models/FemaleEquip/feetrigged
/Game/Models/FemaleEquip/feetrigged_PhysicsAsset
/Game/Models/FemaleEquip/glovesrigged
/Game/Models/FemaleEquip/glovesrigged_PhysicsAsset
/Game/Models/FemaleEquip/headrigged
/Game/Models/FemaleEquip/headrigged_PhysicsAsset
/Game/Models/FemaleEquip/legsrigged
/Game/Models/FemaleEquip/legsrigged_PhysicsAsset
/Game/Models/FemaleEquip/pantsrigged
/Game/Models/FemaleEquip/pantsrigged_PhysicsAsset
/Game/Models/FemaleEquip/testtexture
/Game/Models/FemaleEquip/torsorigged
/Game/Models/FemaleEquip/torsorigged_PhysicsAsset
/Game/Models/FemaleEquip/torsorigged_Skeleton
```

**`/Game/Models/Fm_01`**

```
/Game/Models/Fm_01/0__54_
/Game/Models/Fm_01/material_0
/Game/Models/Fm_01/material_01
```

**`/Game/Models/GoldPlateTemplar/Chest`**

```
/Game/Models/GoldPlateTemplar/Chest/GoldenPlateTemplarCHESTRIGGED
/Game/Models/GoldPlateTemplar/Chest/GoldenPlateTemplarCHESTRIGGED_PhysicsAsset
/Game/Models/GoldPlateTemplar/Chest/GoldenPlateTemplarCHESTRIGGED_Skeleton
/Game/Models/GoldPlateTemplar/Chest/Material_002
/Game/Models/GoldPlateTemplar/Chest/fullplatetp_basecolor
```

**`/Game/Models/GoldPlateTemplar/Gloves`**

```
/Game/Models/GoldPlateTemplar/Gloves/GoldenPlateTemplarGLOVESRIGGED
/Game/Models/GoldPlateTemplar/Gloves/GoldenPlateTemplarGLOVESRIGGED_PhysicsAsset
/Game/Models/GoldPlateTemplar/Gloves/GoldenPlateTemplarGLOVESRIGGED_Skeleton
/Game/Models/GoldPlateTemplar/Gloves/Material_002
/Game/Models/GoldPlateTemplar/Gloves/fullplatetp_basecolor
```

**`/Game/Models/GoldPlateTemplar`**

```
/Game/Models/GoldPlateTemplar/GoldenPlateTemplar
```

**`/Game/Models/GoldPlateTemplar/boots`**

```
/Game/Models/GoldPlateTemplar/boots/GoldenPlateTemplarBOOTSRIGGED
/Game/Models/GoldPlateTemplar/boots/GoldenPlateTemplarBOOTSRIGGED_PhysicsAsset
/Game/Models/GoldPlateTemplar/boots/GoldenPlateTemplarBOOTSRIGGED_Skeleton
/Game/Models/GoldPlateTemplar/boots/Material_002
/Game/Models/GoldPlateTemplar/boots/fullplatetp_basecolor
```

**`/Game/Models/GoldPlateTemplar/head`**

```
/Game/Models/GoldPlateTemplar/head/GoldenPlateTemplarHEADRIGGED
/Game/Models/GoldPlateTemplar/head/GoldenPlateTemplarHEADRIGGED_PhysicsAsset
/Game/Models/GoldPlateTemplar/head/GoldenPlateTemplarHEADRIGGED_Skeleton
/Game/Models/GoldPlateTemplar/head/Material_002
/Game/Models/GoldPlateTemplar/head/fullplatetp_basecolor
```

**`/Game/Models/GoldPlateTemplar/pants`**

```
/Game/Models/GoldPlateTemplar/pants/GoldenPlateTemplarPANTSRIGGED
/Game/Models/GoldPlateTemplar/pants/GoldenPlateTemplarPANTSRIGGED_PhysicsAsset
/Game/Models/GoldPlateTemplar/pants/GoldenPlateTemplarPANTSRIGGED_Skeleton
/Game/Models/GoldPlateTemplar/pants/Material_002
/Game/Models/GoldPlateTemplar/pants/fullplatetp_basecolor
```

**`/Game/Models/Templar_Placeholder`**

```
/Game/Models/Templar_Placeholder/Material_007
/Game/Models/Templar_Placeholder/Templar_Placeholder
```

**`/Game/Models/char01rig/NewFolder`**

```
/Game/Models/char01rig/NewFolder/Material_003
/Game/Models/char01rig/NewFolder/armor01testerig
/Game/Models/char01rig/NewFolder/armor01testerig_PhysicsAsset
/Game/Models/char01rig/NewFolder/armor01testerig_Skeleton
```

**`/Game/Models/char01rig/armor001teste`**

```
/Game/Models/char01rig/armor001teste/Material_003
/Game/Models/char01rig/armor001teste/armor01testerig
/Game/Models/char01rig/armor001teste/armor01testerig_PhysicsAsset
/Game/Models/char01rig/armor001teste/armor01testerig_Skeleton
```

**`/Game/Models/char01rig/char001`**

```
/Game/Models/char01rig/char001/Material_004
/Game/Models/char01rig/char001/char01rig
/Game/Models/char01rig/char001/char01rig_PhysicsAsset
/Game/Models/char01rig/char001/char01rig_Skeleton
/Game/Models/char01rig/char001/testtexture
```

**`/Game/Models/tP-testando`**

```
/Game/Models/tP-testando/Material_001
/Game/Models/tP-testando/basecolor
/Game/Models/tP-testando/tp_TESTANDORIG
/Game/Models/tP-testando/tp_TESTANDORIG_PhysicsAsset
/Game/Models/tP-testando/tp_TESTANDORIG_Skeleton
```

**`/Game/Models/testebase`**

```
/Game/Models/testebase/Material_004
/Game/Models/testebase/char
/Game/Models/testebase/char_PhysicsAsset
/Game/Models/testebase/char_Skeleton
/Game/Models/testebase/testtexture
```
