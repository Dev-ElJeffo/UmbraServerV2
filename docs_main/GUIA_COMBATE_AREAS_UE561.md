# GUIA — Bases de combate: áreas no chão, buffs de grupo e alcance (UE 5.6.1)

Rodada 1 das bases de combate. A área no chão (telegraph) passa a mostrar também os buffs e as curas em área. A cor agora diz o que a área significa para quem vê. As skills de aliado funcionam sem um aliado selecionado, os buffs de grupo alcançam o time da arena e o alcance ficou mais tolerante contra jogadores em movimento. **Tudo é C++ e SQL**: nada muda em WBP ou BP.

## Objetivo

- **Telegraph de suporte:** skills de alvo **Área aliada** (6) e **Grupo** (5) com raio mostram um círculo no caster, em verde.
- **Telegraph instantâneo:** skills de área sem tempo de conjuração (Pisotear, Desafio, Bombas etc.) piscam por 0,4 s, também para os outros jogadores.
- **Cores coerentes:** a cor depende do tipo da área (ofensiva ou suporte) e da relação com quem lança (tabela da §2).
- **Área aliada (6):**
  - não é mais recusada com um inimigo selecionado;
  - é sempre centrada no caster;
  - antes o alvo era medido contra `range_max = 0`.
- **Aliado com alvo único (3):** sem aliado no alvo (nada, NPC ou jogador inimigo), a skill é usada em você, com o aviso "Sem aliado no alvo: usada em você". O personagem não vira mais para o inimigo.
- **Buffs de grupo na arena:** dentro da partida, Grupo (5) e Área aliada (6) usam o **time da arena**; antes usavam só o grupo do banco. Fora da arena, continua valendo o grupo, agora com cache de 2 s em vez de uma consulta por cast.
- **Grupo (5) com raio:** com `area_radius > 0`, só quem está no raio recebe. Isso afeta Aura do Guardião, Protocolo de Sobrevivência e Chama do Voto. Com `area_radius = 0`, o grupo todo recebe, como antes.
- **Alcance contra jogador:**
  - a zone passa a somar a cápsula do alvo e uma folga de movimento (+100 uu), como já fazia contra NPC (antes era só ×1,1);
  - o auto-ataque do cliente acompanha;
  - os alcances base subiram via SQL (§1).
- **Opcodes:** **97** ganhou 1 byte trailing (`telegraphKind`, ver §3). Nenhum opcode novo; o último em uso continua sendo o **157**.

## 1) SQL / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `skills.range_max` | Manager → **Skills** → "Alcance máx." | O SQL abaixo aumenta o alcance; dá para ajustar skill por skill no Manager depois |
| `skills.area_radius` | Manager → **Skills** → "Raio da área" | Raio do buff de grupo (5/6) e do círculo verde |

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\update_skills_range_round1.sql
```

O script é idempotente: só altera a skill que ainda tem o valor antigo.

| Grupo | Skills | Antes → Depois |
|-------|--------|----------------|
| Ataque básico melee | 91 Barbarian, 92 Templar | 275 → 320 |
| | 96 Martial | 265 → 310 |
| | 95 Assassin | 240 → 290 |
| Ataque básico à distância | 94 Alquimista | 700 → 800 |
| Skills melee com alvo | 1, 10 | 275 → 320 |
| | 31, 38, 42 | 265 → 310 |
| | 79, 81, 86, 90 | 240 → 290 |
| Suporte com alvo único | 54, 57, 62, 64, 68–72 | 900 → 1100 |

---

## 0) Pré-requisitos

1. Rodar o SQL acima.
2. Recompilar e reiniciar o `zone_server` (as skills recarregam ao subir).
3. Recompilar o módulo `UmbraEternumUE`.
4. Nada no Editor: os materiais de decal do skill shot (`GUIA_SKILL_SHOT_UE561.md`) são os mesmos.

---

## 2) Cores do telegraph

A cor diz o que a área significa **para quem está vendo**:

| Área | Quem lança | Cor | Propriedade (`UUmbraSkillTargetingComponent`) |
|------|-----------|-----|-----------------------------------------------|
| Ofensiva | NPC hostil ou jogador inimigo | **vermelho** (perigo) | `TelegraphDangerColor` |
| Ofensiva | você | **azul** (mesmo tom da mira) | `TelegraphOwnOffenseColor` |
| Ofensiva | aliado (time da arena ou grupo) | **ciano** translúcido (não te atinge) | `TelegraphAllyOffenseColor` |
| Suporte (buff/cura) | você | **verde** | `TelegraphOwnSupportColor` |
| Suporte | aliado | **verde** mais translúcido (entre para receber) | `TelegraphAllySupportColor` |
| Suporte | inimigo | **roxo** (o time adversário está se fortalecendo) | `TelegraphEnemySupportColor` |
| Qualquer | jogador neutro (fora de arena, duelo e grupo) | **cinza** | `TelegraphNeutralColor` |

- **Instantânea:** pisca por `TelegraphInstantFlashSec` (0,4 s).
- **Com conjuração:** a área enche até o fim do cast, como antes.

> As cores antigas (`TelegraphEnemyColor`, `TelegraphAllyColor`, `TelegraphFriendlyColor`, `TelegraphHostilePlayerColor`, `TelegraphOtherColor`) foram substituídas. Para ajustar um tom, mude o default em C++ (o componente é criado no `AUmbraEternumUEPlayerController`, sem BP próprio).

---

## 3) Protocolo

**97 `SkillCastBroadcast`**: depois do bloco de forma (`[aimMode:1][aim xyz:f32][yaw:f32][len:u16][width:u16][angle:u16][radius:u16]`) vem um byte trailing opcional:

| Campo | Tipo | Valores |
|-------|------|---------|
| `telegraphKind` | `u8` | 0 = ofensiva, 1 = suporte (buff/cura em área) |

- Frame sem o byte (cliente ou servidor antigo) = ofensiva.
- **Área de suporte:** `aimMode = 2` (círculo no caster), centro = posição do caster e `radius = area_radius` (500 se 0). O cliente não sincroniza a mira local a partir dela.
- **Ofensivas com forma:** passam a ter telegraph também quando `castMs = 0` (o cliente pisca).

---

## 4) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Margem contra jogador | `src/zone/CombatRange.hpp` | `effectiveMaxRangeVsPlayer` = alcance × 1,1 + 50 (cápsula) + 50 (movimento) |
| Checagem de alcance | `src/zone/CombatCoreEngine.cpp` (`validateSkillRange`, `validateBasicAttackRange`) | Jogador usa a margem nova; ponto no chão só a tolerância; `AREA_ALLY` dispensa a checagem |
| Aliados do caster | `CombatCoreEngine::resolveFriendlyGroup` + `ArenaService::teammatesOf` | Time da arena na partida; senão o grupo do banco com cache de 2 s. Também exclui aliados das áreas hostis |
| Raio do grupo | `CombatCoreEngine.cpp` (efeitos e cura de grupo) | `PARTY` com `area_radius > 0` mede o raio a partir do caster |
| Telegraph de suporte | `CombatCoreEngine.cpp` (`processSkillCast`) | Preenche a forma do 97 com o círculo no caster e `telegraphKind = 1` |
| Cor e pisca | `UmbraGameInstance.cpp` (`ShowSkillCastTelegraph`) | Escolhe a cor pela tabela da §2; instantânea usa `TelegraphInstantFlashSec` |
| Aliado sem alvo | `UmbraGameInstance.cpp` (`UseSkill`) | Skill `ALLY` sem aliado no alvo vai como self-cast (alvo 0), sem virar o personagem |
| Auto-ataque | `UmbraAutoAttackComponent.cpp` | Teto do golpe borda-a-borda também contra jogador |

> **Não** adicione lógica no Event Graph.

---

## 5) QA (PIE com ≥ 2 jogadores; para a arena, 2v2 ou com bots)

| # | Teste | Esperado |
|---|-------|----------|
| 1 | Templar com um mob longe selecionado usa **Chama do Voto** | Lança normalmente (antes: "fora de alcance"); círculo **verde** de 800 no caster |
| 2 | Outro jogador do grupo, perto, vê o cast | Círculo verde mais translúcido; o buff chega se ele estiver dentro |
| 3 | Mesmo cast com o colega a mais de 800 uu | O colega **não** recebe (antes, Aura e Protocolo pegavam o mapa todo) |
| 4 | Arena 2v2: Alquimista usa **Tônico de Campo** perto do colega de time | O colega é curado (antes só o caster) |
| 5 | Inimigo da arena usa buff em área | Você vê o círculo **roxo** |
| 6 | Inimigo usa **Pisotear** (instantânea) | Círculo **vermelho** pisca 0,4 s |
| 7 | Você usa uma skill de área ofensiva | Azul; a do colega de time aparece em ciano |
| 8 | **Elixir Ofensivo** com um mob selecionado | Aviso "Sem aliado no alvo: usada em você"; buff em você; o personagem não vira para o mob |
| 9 | Barbarian contra jogador correndo em volta (auto-ataque) | Golpes registram com mais frequência; menos "Alvo muito distante" no log da zone |
| 10 | Rodar o SQL duas vezes | A segunda não altera nada |

| Sintoma | Causa | Ação |
|---------|-------|------|
| Buff em área ainda recusado com alvo selecionado | Zone antiga rodando | Recompilar e reiniciar o `zone_server` |
| Sem círculo verde | Cliente antigo ou skill com alvo 3 (alvo único) | Recompilar o UE; só as skills 5/6 com raio mostram área |
| Alcance não mudou | SQL não rodou ou a skill já tinha outro valor | Conferir o `SELECT` no fim do script; ajustar no Manager |
| Colega da arena não recebe o buff | Ele saiu da partida ou está fora do raio | Conferir `area_radius` no Manager |
