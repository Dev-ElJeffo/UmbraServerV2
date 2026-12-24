# GUIA — Arremesso em arco do Alchemist: bombas e poções (A10, UE 5.6.1)

O Alchemist passa a **arremessar** as bombas e as poções de área. O frasco voa em parábola até o ponto mirado e a skill só resolve **quando ele pousa**: as bombas causam dano e CC no círculo do pouso, e as poções curam ou dão buff a quem estiver nesse círculo. O **C++ já faz tudo**: no Editor não há nada novo.

## Objetivo

- Novo modo de mira **8 = Arremesso em arco** (Manager → Skills → "Modo de mira").
- **Bombas** (Gás Paralisante 65, Bomba Incendiária 66, Bomba Disruptiva 73):
  - antes: o dano saía no ponto na hora do cast;
  - agora: o dano sai no pouso, depois do voo (1100 uu/s), e quem está na área tem tempo para sair.
- **Poções** (Tônico de Campo 63, Névoa Restauradora 67):
  - antes: a área ficava sempre no caster;
  - agora: a poção é arremessada (alcance 1000) e cura ou dá buff no círculo do pouso;
  - o próprio Alchemist só recebe se estiver dentro do círculo.
- **Telegraph:**
  - durante o cast, o círculo aparece no ponto do pouso: vermelho nas bombas, verde nas poções;
  - o efeito de impacto da skill (`hit_vfx_path`) nasce no pouso, com o tremor de impacto no chão.

### Protocolo

Nenhum opcode novo.

| Opcode | Mudança |
|--------|---------|
| **148** ProjectileEvent (spawn) | Trailing `[arcApexUu:u16][targetZ:f32]` depois do `vfxPath`. `arcApexUu` > 0 = voo em arco, com altura do pico e Z do pouso. Frame antigo (sem trailing) = projétil reto, como antes |
| **148** ProjectileEvent (fim) | Sem mudança. No arremesso, o ponto do fim é o pouso (motivo `Hit`) |
| **97** SkillCast | `aimMode` pode valer 8. Nas poções, `telegraphKind = 1` (verde) |

### O que o C++ já faz

**Zone:**
- confere o alcance, levando o ponto mirado para a borda se passar;
- lança o frasco no fim do cast;
- resolve a skill no pouso: dano em círculo nas bombas, cura em área centrada no pouso nas poções;
- os bots da arena miram o arremesso como um círculo no chão.

**Cliente:**
- a mira do modo 8 é a do círculo no chão: anel de alcance mais o círculo da área no cursor ou na cruz;
- desenha o voo em parábola;
- guarda o impacto do 97 e o toca no pouso;
- o modo 8 também vale nas poções de aliado (antes, só skill hostil abria a mira).

## Dados / Manager

**Manager → Skills** (o padrão foi aplicado pelo SQL):

| Campo | Label | 63 | 65 | 66 | 67 | 73 |
|-------|-------|----|----|----|----|----|
| `aim_mode` | "Modo de mira" → **Arremesso em arco (explode no pouso)** | 8 | 8 | 8 | 8 | 8 |
| `range_max` | Alcance | 1000 | 1100 | 1100 | 1000 | 1100 |
| `area_radius` | Raio da área | 500 | 400 | 300 | 600 | 350 |
| `travel_speed` | Velocidade do voo (uu/s; 0 = 1100) | 1100 | 1100 | 1100 | 1100 | 1100 |
| `projectile_vfx_path` | VFX do frasco no voo | `NS_Alch_Elixir_Bolt` | `NS_Alch_Acid_Proj` | `NS_Alch_Fire_Bolt` | `NS_Alch_Elixir_Bolt` | `NS_Alch_Acid_Bolt` |
| `hit_vfx_path` | Impacto no pouso | Tonic_Wave_Ground | Gas_Cloud_Ground | Fire_Burst_Ground | Mist_Heal_Ground | Disrupt_Burst_Ground |

- Os VFX ficam em `/Game/VFX/Alchemist/`.
- Nas poções, o `vfx_path` passou a ser `NS_Alch_Throw_Trail` (rastro na mão). O efeito de chão da 67 foi para o `hit_vfx_path`.
- A altura do arco é automática: 35% da distância, entre 120 e 600 uu.
- Depois de salvar no Manager, a skill recarrega sozinha (`reload_skills`).

### SQL

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_action_alchemist_lob.sql
```

O script é idempotente: só converte a skill que ainda estiver no modo antigo (0 ou 1). Já foi rodado no banco de dev.

## Editor (passo a passo)

Nada a montar. Só **compilar o editor** com os arquivos alterados:

| Arquivo | O que mudou |
|---------|-------------|
| `Actors/UmbraSkillProjectileActor.h/.cpp` | `SetLobArc`: voo em parábola |
| `Core/UmbraGameInstance.h/.cpp` | Lê o trailing do 148, guarda o impacto do 97 e o toca no pouso; aceita `aim_mode` até 8 e abre a mira das poções |
| `Components/UmbraSkillTargetingComponent.cpp` | O modo 8 é mirável, com anel de alcance e ponto preso na borda |
| `Actors/UmbraSkillIndicatorActor.cpp` | Só comentário (o 8 usa o círculo) |

## QA no PIE (2 players)

1. **Bomba:**
   - Alchemist (A) mira a Bomba Incendiária (66) num mob a ~800 uu;
   - o frasco sobe e desce em arco e o fogo nasce no pouso;
   - o dano sai só no pouso, não no aperto.
2. **Ponto além do alcance:** mirar mais longe que 1100; o círculo fica preso na borda e o frasco pousa ali.
3. **Fuga da área:** B fica no círculo do Gás Paralisante (65) e sai correndo assim que o frasco é lançado. Se sair antes do pouso, não leva o CC.
4. **Poção num aliado:**
   - A e B no mesmo grupo, B a ~700 uu e ferido;
   - A arremessa a Névoa Restauradora (67) em B; B é curado e o círculo fica verde;
   - A, fora do círculo, não se cura.
5. **Poção nos próprios pés:** A arremessa o Tônico (63) nos pés; ele mesmo recebe.
6. **Outro cliente:** B vê o frasco de A voando em arco e o impacto no mesmo ponto.
7. **Arena:** um bot Alchemist (se houver) arremessa as bombas no player.

## Solução de problemas

| Sintoma | Causa | Ação |
|---------|-------|------|
| A bomba explode na hora, sem voo | Zone antiga ou `aim_mode` ainda 1 | Reiniciar a zone; conferir o "Modo de mira" no Manager |
| O frasco voa reto, sem arco | Cliente sem compilar (ignora o trailing do 148) | Compilar o editor |
| Voo invisível | `projectile_vfx_path` vazio e `vfx_path` sem Niagara | Preencher o "VFX do frasco" no Manager |
| Sem efeito no pouso | `hit_vfx_path` vazio ou path errado | Conferir o path `/Game/VFX/Alchemist/...` |
| A poção não abre a mira | Cliente antigo (só skill hostil abria) | Compilar o editor |
| A poção cura o Alchemist longe do círculo | Zone antiga | Reiniciar a zone |
| O Manager mostra "Alvo (clássico)" na skill 8 | Manager antigo | Usar o build novo do Manager |

## Limites desta versão

- A colisão do frasco no caminho não existe: ele atravessa paredes e pousa no ponto (a navmesh não é usada aqui).
- Não há clipe próprio de arremesso. Vale o `cast_anim_path` da skill até o repasse de animações (plano §4.1).
