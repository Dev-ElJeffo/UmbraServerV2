# PLANO — Ossuário de Vael Thorn (dungeon nível 50) e refino do pipeline de dungeons

A ideia é fazer uma dungeon completa para servir de molde ao pipeline: criaturas, rigs, banco, level, navmesh e IA. As próximas dungeons seguem o mesmo caminho, só trocando a planta e o bestiário.

## Estado

| Etapa | Conteúdo | Estado |
|-------|----------|--------|
| **E1** | Bestiário e calibragem (`tools/dungeon/vael_thorn_roster.py` → `seed_dungeon_vael_thorn.sql`): 11 criaturas, 24 skills, fases de chefe, loot, dificuldades normal/heroica | Feito, aplicado no banco de dev |
| **E2** | Fichas de aparência para gerar os modelos (`docs_main/DUNGEON_VAEL_THORN_CRIATURAS.md`) | Feito |
| **E3** | Rig base humanoide (Manequim) e quadrúpede (`SK_UmbraQuadruped`) em `tools/blender/umbra_enemy_rig.py`; guia `GUIA_RIG_INIMIGOS_UE561.md` | Feito (self-test ok; método `fit` e `props` testados só com modelo real) |
| **E4** | Planta (`tools/dungeon/vael_thorn_layout.json`), blocagem no UE (`tools/ue/build_dungeon_blockout.py`), spawns e entrada (`seed_dungeon_vael_thorn_spawns.sql`), `.navgeo`; guia `GUIA_DUNGEON_VAEL_THORN_UE561.md` | Feito, level `/Game/Maps/Instances/Lvl_Dng_VaelThorn` |
| **E5** | Mobs herdam o "cérebro" dos bots da arena: escolha de skill por situação, kite de ranged, foco e troca de alvo, uso de navmesh no chase | Pendente (novo OK) |
| **E6** | Chefes: fases com mecânica (adds, áreas, enrage), investida/salto/projétil para NPC (aim 4/6/7), surgimento de adds com animação | Pendente (novo OK) |
| **E7** | Trocar as malhas provisórias pelos modelos, kit de animações quadrúpedes, arte do level sobre a blocagem, QA de balanceamento com grupo | **Modelos feitos** (11 riggados, importados em `/Game/Enemies` e ligados no banco com armas na mão); falta o kit de animações quadrúpedes (hoje os 3 ficam parados), a arte do level e o QA |

## Decisões

- **Nomes em pt-BR** no jogo. As chaves técnicas ficam em inglês (`sentinel`, `bone_hound`...).
- **Calibragem do Normal:** o trash e as elites podem ser feitos solo por um jogador nível 50 equipado, mas sem facilidade; os chefes são pensados para grupo de 3. A referência é a média de 60 bots equipados (HP 9669, ATK 1870, DEF física 2981, DEF mágica 2599). O tempo para matar (TTK) e o dano por golpe saem em % do HP do jogador, já com as fórmulas de defesa, acerto e crítico da zone.
- **Heroico:** nível 50, vida ×2,5, dano ×1,8 e recompensa ×2.
- **Esqueletos:** humanoides usam o Manequim (reaproveitam animação e retarget das classes). Os quadrúpedes usam um esqueleto próprio, um só para todos.
- **Planta em grade** (célula de 4 m), num JSON só. A mesma planta gera o level (no editor) e o SQL dos spawns, para não haver duas fontes de coordenada.
- **IDs fixos:** templates 501–511 e skills de NPC 501+. O molde de instância é achado pelo `code` = `VAEL_THORN`. Os spawns do molde são apagados e recriados a cada geração.

## Layout (E4)

Cripta em cruz, ~124 × 124 m. A entrada fica ao sul e o caminho principal vai para o norte.

| Sala | Grade | Conteúdo |
|------|-------|----------|
| Entrada e escadaria | sul | patamar a 0 m, escada de 8 degraus até a nave (−3 m) |
| Nave dos Ossos | centro-sul | 6 colunas; 2 packs (sentinela, arqueiros, acólito, carniçal) |
| Salão do Círculo | cruzamento | círculo ritual, anel de 8 colunas; elites (Carcaça, Cavaleiro, Tecelã) e 2 cães |
| Catacumbas | ala oeste | sarcófagos; 2 packs de cães e carniçais; **Grimfang** (chefe) |
| Jaulas | ala leste | jaulas; 2 packs; **Mordrek** (chefe) |
| Altar | norte | dais a −1,5 m com escada de 4 degraus, altar; **Vael Thorn** (chefe final) |

## Riscos e pontos em aberto

- **Aggro através da parede:** a IA de NPC ainda não testa linha de visão. Packs a menos de ~16 m em salas vizinhas podem ser puxados juntos. Isso será tratado na E5 (aggro com LOS pela navmesh).
- **Skills de deslocamento de NPC** (investida, salto, projétil) ainda não existem. As skills do bestiário usam só aim 0/1/2/3/5 até a E6.
- **Quadrúpedes sem animação:** cão, carcaça e Grimfang usam o esqueleto próprio e ainda não têm clipes (`A_Quad_*`). No jogo eles deslizam na pose de repouso até o kit ser feito.
- **Sockets genéricos de mão** (`HandGrip_R/L`) estão calibrados para as armas antigas dos guardas; as armas dos mobs compensam isso pelo `*_hand_rel_*` (ver `GUIA_RIG_INIMIGOS_UE561.md` §2.3).
- **Instância sem luz própria de céu:** fica escura no editor, e isso é esperado. No jogo, a luz do mundo aberto entra junto, e as Point Lights do level dão o clima.
