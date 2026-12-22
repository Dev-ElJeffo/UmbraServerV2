# GUIA — Cérebro dos mobs (E5 da dungeon) (UE 5.6.1)

Esta etapa dá aos mobs um "cérebro" com tabela de ameaça, aggro só com linha de visão, pack que entra junto na luta, skill de área escolhida pela situação e mira prevista no círculo do chão. Depois do primeiro QA vieram mais quatro ajustes: o recuo em rajadas (sem subir em parede), um relógio próprio para as skills, a vida pelo tamanho do grupo e os **perfis de IA** no Manager, que deixam todos os intervalos e margens editáveis. Tudo roda na zone: **não há protocolo novo nem mudança no cliente UE**, então não precisa mexer em Blueprint nem compilar o editor.

## Objetivo

- **Ameaça:**
  - o mob ataca quem gerou mais ameaça (dano = ameaça; a cura em quem está lutando também gera, para quem curou);
  - para tomar o alvo, outro jogador precisa passar de **110%** da ameaça do alvo atual, se estiver no corpo a corpo do mob, ou de **130%**, se estiver longe;
  - a provocação (efeito `TAUNT`) põe o jogador no topo e troca o alvo na hora.
- **Aggro com linha de visão:**
  - o mob só puxa pela proximidade quem ele **vê** pela navmesh e está no **mesmo andar** (diferença de altura até 4 m);
  - acabou o pull através da parede entre salas vizinhas.
- **Pack:** mobs com o mesmo **grupo** (na mesma camada) entram juntos na luta quando um deles é puxado, mesmo sem ver o jogador.
- **Sem visão, sem ataque:** se perder a visão do alvo (coluna, quina), o mob não ataca. Ele anda pela malha até voltar a ver.
- **Skill por situação:**
  - skill de área (círculo, linha, cone) vale **2×** com 2 jogadores dentro e **2,5×** com 3 ou mais;
  - com só 1 jogador dentro, vale **0,3×**; com ninguém dentro, a skill nem é usada.
- **Mira prevista:**
  - o círculo no chão mira onde o alvo vai estar no fim do cast;
  - o avanço é limitado a 75% do raio, então quem muda de direção ainda escapa.
- **Recuo em rajadas (mobs à distância):**
  - o mob recua por uma rajada curta (1,5 s), para por um intervalo (4 s) e só então pode recuar de novo;
  - só recua se houver espaço atrás dele (raio pela navmesh), então não encosta nem sobe em parede;
  - não recua se já está a mais de 50% do leash longe do spawn, então não perde o aggro andando para trás;
  - **chefes nunca recuam**: param e atacam.
- **Ritmo:**
  - a skill tem um relógio próprio (**Intervalo entre skills**, 3 s no comum e 2 s no chefe);
  - o ataque básico segue o **Intervalo de ataque** do template, então o mob bate no básico entre uma skill e outra.
- **Sem atravessar parede:** quando o mob não acha caminho, ele só desliza pela navmesh. A linha reta antiga, que passava pela parede, só ficou na volta para o spawn.
- **Vida pelo tamanho do grupo:** o molde da instância tem uma curva (ex.: `1.0,1.7,2.3,2.8,3.2`). A cópia aberta por um grupo de 3 tem a vida dos inimigos ×2,3, somada ao ×Vida da dificuldade. As metas do bestiário agora são para **1 jogador**.
- **Perfis de IA:** todos os números acima (intervalos, margens de ameaça, raio do pack, recuo, pesos de área, mira) ficam num perfil editável no Manager. Cada template aponta para um perfil.
- **Opcodes:** nenhum muda. O cast continua sendo anunciado pelos opcodes de sempre, com a forma travada.
- **O que fica igual:** templates sem o "Cérebro novo" ligado (todo o mundo aberto hoje) seguem com a IA antiga, sem nenhuma diferença.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `npc_templates.ai_brain` | Manager → **NPCs** → **Templates** → seção **IA e interação** → **"Cérebro novo (ameaça, visão, pack)"** | 0 = IA antiga; 1 = cérebro novo |
| `npc_templates.ai_profile_id` | Manager → **NPCs** → **Templates** → **IA e interação** → **"Perfil de IA"** | 0 = padrão pelo papel (chefe ou comum); senão, o ID do perfil |
| `npc_ai_profiles` (tabela) | Manager → **NPCs** → aba **Perfis de IA** | Intervalo entre skills, margens de ameaça, cura→ameaça, aggro, pack, recuo, pesos de área e mira |
| `instance_templates.party_hp_scale` | Manager → **Instâncias** → seção de dungeon → **"Vida por grupo"** | Multiplicador da vida por tamanho do grupo, separado por vírgula. Vazio = sem escala |
| `npc_instances.pack_group` | Manager → **NPCs** → **Instâncias no mundo** → painel de vínculo → **"Grupo (pack)"** | Mobs com o mesmo texto (na mesma camada) formam um pack. Vazio = sem pack. Aceita letras, números e `_`, até 32 caracteres |

Os 11 templates do Ossuário de Vael Thorn (501–511) já vêm com `ai_brain = 1` e com o perfil certo. Os 30 spawns já vêm com o grupo da planta (`nave_sul`, `circulo`, `catacumbas_norte`...).

Perfis criados pelo `create_npc_ai_profiles.sql`:

| ID | Nome | Skill a cada | Recua | Rajada / intervalo | Usado por |
|----|------|--------------|-------|--------------------|-----------|
| 1 | Corpo a corpo | 3 s | sim (só se tiver distância de parada) | 1,5 s / 4 s | Sentinela, Carniçal, Cão de Ossos |
| 2 | À distância | 3 s | sim | 1,5 s / 4 s | Arqueiro, Acólito |
| 3 | Elite | 2,5 s | sim | 1,2 s / 5 s | Cavaleiro, Tecelã, Carcaça |
| 4 | Chefe | 2 s | não | — | Mordrek, Grimfang, Vael Thorn |

Os outros campos ficam no padrão: ameaça 110%/130%, cura 50%, aggro com visão e até 4 m de altura, pack de 30 m, recuo até 50% do leash, área 30%/200%/250%, mira prevista até 75% do raio.

Bestiário depois do ajuste de vida e ritmo (`vael_thorn_roster.py`, metas para 1 jogador médio nível 50):

| Criatura | Tempo para matar | Intervalo do básico |
|----------|------------------|---------------------|
| Sentinela / Arqueiro / Acólito | 9 s / 7 s / 7 s | 1,6 s / 1,8 s / 1,8 s |
| Carniçal / Cão de Ossos | 6 s / 6 s | 1,3 s / 1,5 s |
| Cavaleiro / Tecelã / Carcaça | 22 s / 18 s / 22 s | 1,8 s |
| Mordrek / Grimfang | 60 s / 55 s | 1,7 s / 1,5 s |
| Vael Thorn | 100 s | 1,8 s |

Com a curva padrão do molde (`1.0,1.7,2.3,2.8,3.2`), um grupo de 5 mata em cerca de 64% do tempo de um jogador sozinho (3,2 ÷ 5). No Vael Thorn, são uns 64 s.

SQL (rodar na ordem):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_npc_templates_ai_brain.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_npc_instances_pack_group.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_npc_ai_profiles.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_instance_templates_party_hp_scale.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_npc_skills_projectile.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\seed_dungeon_vael_thorn.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\seed_dungeon_vael_thorn_spawns.sql
```

Os dois seeds são gerados pelos scripts e **não devem ser editados à mão**:

```bat
python tools\dungeon\vael_thorn_roster.py
python tools\dungeon\dungeon_layout.py tools\dungeon\vael_thorn_layout.json --sql www\umbra_api\scripts\seed_dungeon_vael_thorn_spawns.sql
```

O `pack_group` sai do campo `group` de cada spawn na planta (`tools/dungeon/vael_thorn_layout.json`).

---

## 0) Pré-requisitos

1. SQL acima aplicado.
2. PHP sincronizado com o WAMP: `scripts_main\sync_umbra_api_to_wamp.bat`.
3. `zone_server` recompilado e **reiniciado**. As colunas novas são detectadas uma vez, quando a zone sobe.
4. Manager recompilado (`dotnet build tools/UmbraManagerWpf/UmbraManager.sln`), para ver o checkbox, o ComboBox **Perfil de IA**, a aba **Perfis de IA** e o campo **Vida por grupo**.
5. **Navmesh** do level carregada (`.navgeo`). Sem malha, o teste de visão não roda e o aggro volta a ser só por raio, como antes.

Não há asset nem Blueprint novo.

---

## 1) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Regras puras | `src/zone/MobBrainRules.hpp` | Tabela de ameaça, troca de alvo, provocação, fatia da cura, peso da skill por situação, mira prevista, perfil (`MobAiProfile` + `clampProfile`), rajada de recuo, limite do leash e curva de vida por grupo |
| IA dos mobs | `src/zone/NpcAiSystem.cpp` | Com `aiBrain = 1`: aggro com LOS e mesmo andar, chamada do pack, poda e troca de alvo pela ameaça, sem ataque sem visão, skill por situação, centro previsto do círculo, relógio próprio das skills e recuo em rajadas. Para todos os mobs: só recua com espaço atrás (`kiteHasRoom`) e, sem caminho, só desliza pela malha (`stepNoPath`) |
| Carga | `src/zone/NpcManager.cpp` | Lê `ai_brain`, `ai_profile_id`, `npc_ai_profiles` e `pack_group` por query própria (o SELECT posicional não mudou); `applyAiProfile` põe o perfil em cada mob; `reloadAiProfiles` troca os perfis sem respawn |
| Instâncias | `src/zone/InstanceManager.cpp` | Lê `party_hp_scale`; a cópia multiplica a vida dos inimigos pelo tamanho do grupo que entrou |
| Admin | `src/admin/ServiceAdminRegister.cpp` | Comando `reload_npc_ai` (resposta `{profiles, ok, zone_id}`) |
| Combate | `src/zone/CombatCoreEngine.cpp` | O dano no mob vira ameaça; `TAUNT` põe o jogador no topo; a cura efetiva em jogador gera ameaça; `processNpcSkillCast` aceita o centro previsto do círculo |
| Testes | `tests/test_mob_brain.cpp` | 16 testes das regras puras (`MobBrainTests` no ctest) |

> **Não** adicione lógica no Event Graph: não há nada para fazer no cliente.

### 1.1 Campos do perfil de IA

A seção `npc_ai` do `server.json` **não é mais lida**: tudo passou para os perfis. Os campos e faixas são os mesmos no Manager, no PHP e na zone (`clampProfile`):

| Campo no Manager | Coluna | Faixa | Padrão | Efeito |
|------------------|--------|-------|--------|--------|
| Intervalo entre skills | `skill_gcd_ms` | 300–60000 ms | 3000 (chefe 2000) | Tempo mínimo entre duas skills. Nas fases do chefe, multiplica pelo **x Interv.** da fase |
| Corpo a corpo (%) | `threat_melee_pct` | 100–500 | 110 | Ameaça que outro jogador perto do mob precisa para tomar o alvo |
| À distância (%) | `threat_ranged_pct` | 100–500 | 130 | O mesmo, para quem está longe |
| Cura vira ameaça (%) | `heal_threat_pct` | 0–500 | 50 | Parte da cura efetiva que vira ameaça, dividida entre os mobs |
| Aggro só com linha de visão | `aggro_los` | 0/1 | 1 | 0 = aggro de proximidade sem teste de visão |
| Altura máxima do aggro | `aggro_max_dz` | 50–5000 cm | 400 | Acima disso, o jogador está em outro andar |
| Raio do pack | `pack_link_radius` | 0–20000 cm | 3000 | Até onde o pack vem junto. 0 = o grupo todo |
| Recua em rajadas | `kite_mode` | 0/1 | 1 (chefe 0) | 0 = nunca recua |
| Rajada | `kite_burst_ms` | 100–20000 ms | 1500 | Duração máxima de um recuo |
| Intervalo | `kite_cooldown_ms` | 0–60000 ms | 4000 | Tempo parado entre dois recuos |
| Até % do leash | `kite_max_leash_pct` | 5–100 | 50 | Não recua se já está mais longe do spawn que isso |
| Peso c/ 1 / 2 / 3+ | `area_mult_1..3` | 0–1000 % | 30 / 200 / 250 | Peso da skill de área pelo número de jogadores dentro |
| Círculo mira onde o alvo vai estar | `lead_ground_aim` | 0/1 | 1 | 0 = mira onde o alvo está agora |
| Avanço máximo da mira | `lead_cap_pct` | 0–200 % | 75 | Limite da mira prevista, em % do raio |

O **ataque básico** não está no perfil: ele usa o **Intervalo de ataque** (`attack_cooldown_ms`) do próprio template.

### 1.2 Limites desta versão

- **NPC não cura nem dá buff em aliado.** Os casts de NPC só acertam jogadores, então a regra "curar aliado abaixo de 60%" ficou de fora; nenhuma skill do bestiário precisa dela.
- **Sem strafe do ranged.** O ranged mantém distância só pelo recuo em rajadas. O strafe lateral brigaria com as vagas em volta do alvo (`GUIA_NAVMESH_UE561.md` §11) e ficou para depois.
- **Investida, salto e projétil de NPC** chegaram na E6a (§5). Os padrões de chefe (vários avisos ao mesmo tempo, anel, roteiro por chefe) ficam para a E6b.
- **Mob grande perto da parede:** a navmesh é recortada para a cápsula do jogador. Um mob com raio de colisão grande ainda pode encostar o corpo na parede, mas não anda mais através dela.
- **A vida por grupo é fixada na abertura da cópia.** Quem entra depois não muda a vida dos inimigos que já estão lá.
- **A linha de visão é a da navmesh.** Qualquer buraco na malha (coluna, sarcófago recortado) conta como parede. Um mob pode perder a visão atrás de um objeto baixo que o jogador enxergaria por cima.

---

## 2) Manager — passo a passo

**Ligar o cérebro num template:**
1. Abra o **UmbraManager**, vá em **NPCs** → **Templates** e selecione o template.
2. Na seção **IA e interação**, marque **"Cérebro novo (ameaça, visão, pack)"**.
3. Clique em **Salvar**. O Manager envia `reload_npc_instances`, e o mundo aberto pega o valor na hora.
4. Mob de **dungeon** (molde): mande também o **reload_instances**. Só as **cópias novas** pegam a mudança; as que já estão abertas ficam como estavam.

**Escolher o perfil de IA de um template:**
1. Em **NPCs** → **Templates**, selecione o template (o cérebro novo precisa estar ligado).
2. Em **IA e interação**, escolha o **Perfil de IA** na lista. **Padrão pelo papel** usa o perfil de chefe para chefes e o comum para o resto.
3. Clique em **Salvar**. O Manager envia `reload_npc_instances`, `reload_loot` e `reload_npc_ai`.

**Editar um perfil de IA:**
1. Em **NPCs**, abra a aba **Perfis de IA** e clique em **Atualizar**.
2. Selecione o perfil na grade (ou **+ Perfil** / **Duplicar** para criar outro).
3. Ajuste os campos à direita (as dicas de cada campo mostram a faixa) e clique em **Salvar perfil**.
4. O Manager envia `reload_npc_ai`. **Vale na hora**, inclusive para mobs vivos e cópias de dungeon já abertas, sem respawn.
5. **Excluir** devolve os templates que usavam o perfil para **Padrão pelo papel**.

**Vida por grupo de uma instância:**
1. Em **Instâncias**, selecione o molde (com **É dungeon** marcado).
2. Preencha **Vida por grupo**: um multiplicador por jogador, separado por vírgula (ex.: `1.0,1.7,2.3,2.8,3.2`). Deixe vazio para não escalar.
3. Clique em **Salvar**. O Manager envia `reload_instances`. Só as **próximas cópias** pegam a curva.

**Montar um pack:**
1. Em **NPCs** → **Instâncias no mundo**, selecione um mob.
2. Preencha **"Grupo (pack)"** (ex.: `ponte_norte`) e clique em **Salvar vínculo**.
3. Repita com os outros mobs do pack, usando **o mesmo texto**.
4. O Manager envia `reload_instances` e `reload_npc_instances`. A coluna **Pack** da grade mostra o grupo de cada um.

---

## 3) QA (PIE)

PIE com **Number of Players ≥ 2**, os dois jogadores dentro do Ossuário de Vael Thorn (mesma cópia, em grupo).

| Cenário | Esperado |
|---------|----------|
| Jogador A para na porta da Nave dos Ossos, sem ver o pack `nave_norte` | Só o pack que ele vê (`nave_sul`) reage; o de trás da coluna/parede fica parado |
| A bate num arqueiro de `nave_sul` | Os 3 mobs de `nave_sul` entram na luta juntos |
| A bate no mob; B bate logo depois com dano um pouco maior que o de A | O mob continua em A até B passar de 110% (B no corpo a corpo) ou 130% (B longe) da ameaça de A |
| B cura A várias vezes durante a luta | B ganha ameaça; se curar muito, o mob vai atrás de B |
| Habilidade com `TAUNT` em um mob que está batendo em B | O mob troca para quem provocou na hora |
| A se esconde atrás de uma coluna de um arqueiro | O arqueiro para de atirar e anda até voltar a ver A |
| A e B juntos na frente do Cavaleiro | O **Golpe Giratório** (cone) sai bem mais vezes do que com um só jogador na frente |
| A correndo em linha reta na frente da Tecelã | O **Espinhos de Osso** cai um pouco à frente de A, não no ponto onde ele estava |
| A encosta no Arqueiro e anda para trás dele | O Arqueiro recua por uns 1,5 s, para e atira; não recua de novo antes de uns 4 s |
| A prende um Arqueiro contra a parede | Ele não recua para a parede: fica e ataca. Não sobe na parede |
| A puxa o Arqueiro e vai recuando para longe do spawn | Ele para de recuar a meio caminho do leash e não perde o aggro |
| A luta com Mordrek, Grimfang ou Vael Thorn | O chefe nunca anda para trás; bate no básico e solta skill a cada uns 2 s |
| Qualquer mob do Ossuário em luta | O básico sai entre as skills (não fica só uma coisa a cada 3 s) |
| A sozinho contra Mordrek (equipado como ElJeffo) | A luta dura perto de 1 minuto |
| A e B (grupo de 2) entram numa cópia nova | Log da zone na abertura mostra o grupo de 2 e a vida ×1,7; o chefe aguenta mais |
| Manager: perfil 2 com **Intervalo entre skills** = 1000 → Salvar | Sem reiniciar, Arqueiros e Acólitos passam a soltar skill quase a cada segundo |
| Manager: desligar **Recua em rajadas** no perfil 2 | Arqueiros param de recuar na hora |
| Mob de mundo aberto (sem o checkbox) | Comportamento igual ao de antes, exceto que não recua mais para a parede nem atravessa parede sem caminho |
| Os dois jogadores morrem ou saem de alcance | O mob volta ao spawn e a ameaça zera (a próxima luta começa do zero) |

Logs: nenhum log novo no caminho normal. Para acompanhar os casts de área, use o nível debug: `"[CombatCoreEngine] NpcSkillShot npc=... skill=... modo=... alvos=..."`.

## 4) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Mob da dungeon age como antes (pula de alvo a cada golpe) | Coluna `ai_brain` criada com a zone já de pé, ou molde sem reload | Reinicie a zone; depois rode `reload_instances` e abra uma cópia nova |
| Pack não vem junto | `pack_group` vazio, grupos com texto diferente, ou mob mais longe que o **Raio do pack** de quem chamou | Confira a coluna **Pack** no Manager; aumente o **Raio do pack** no perfil (0 = o grupo todo) |
| Mob puxa através da parede | Level sem navmesh carregada na zone (sem malha não há teste de visão) | Exporte o `.navgeo` do level (`GUIA_NAVMESH_UE561.md`) e reinicie a zone |
| Mob não puxa um jogador que está bem na frente | Diferença de altura acima de 4 m (escada, dais) ou um buraco da navmesh entre os dois | Aumente a **Altura máxima do aggro** no perfil ou corrija a malha no level |
| Ranged fica andando em volta de uma coluna sem atirar | A navmesh tem um recorte ali que bloqueia a visão | Confira a malha no ponto; o mob volta a atirar assim que vê o alvo pela malha |
| Checkbox ou campo novo não aparece no Manager | Manager antigo | `dotnet build tools/UmbraManagerWpf/UmbraManager.sln` |
| Ranged ainda recua demais ou de menos | Rajada e intervalo do perfil | Ajuste **Rajada**, **Intervalo** e **Até % do leash** no perfil (aba **Perfis de IA**) |
| Mob ataca devagar | **Intervalo de ataque** do template alto, ou **Intervalo entre skills** alto no perfil | O básico é do template; a skill é do perfil. Ajuste os dois |
| Mudança no perfil não vale | Zone sem o comando novo (a resposta diz "Sem confirmação: ...reload_npc_ai") ou template com **Padrão pelo papel** | Recompile e reinicie a zone; confira o **Perfil de IA** do template |
| Aba **Perfis de IA** diz "Tabela npc_ai_profiles ausente" | SQL não aplicado | Rode `create_npc_ai_profiles.sql` e reinicie a zone |
| Chefe tem a mesma vida com 1 e com 3 jogadores | **Vida por grupo** vazia, SQL `add_instance_templates_party_hp_scale.sql` não aplicado ou cópia aberta antes do reload | Preencha o campo, rode o SQL, mande `reload_instances` e abra uma cópia nova |
| Salvar não grava o checkbox ou o grupo | SQL das colunas não aplicado (o PHP ignora o campo sem a coluna) ou PHP fora do WAMP | Rode os dois `add_*.sql` e `scripts_main\sync_umbra_api_to_wamp.bat` |

## 5) E6a: investida, salto e projétil de mob

Skills de NPC agora aceitam três modos novos de mira, com aviso no chão durante o cast como os outros. Não há opcode novo: o deslize usa o **147** e o projétil usa o **148**, que o cliente já tratava.

| Modo (aba **Mob Skills** → **Telegraph**) | O que acontece | Desvio |
|---------------------------------------------|----------------|--------|
| **Investida (o mob avança pela linha)** (4) | Acerta quem está no retângulo do caminho e depois o mob corre até o fim da linha. Para na parede pela navmesh | Sair da linha durante o cast |
| **Projétil** (6) | Sai do mob na direção travada e acerta o primeiro jogador no caminho (ou todos, com **Projétil atravessa**). Para na parede | Andar de lado: a mira prevê o movimento só até 2,25 m |
| **Salto (círculo no pouso)** (7) | O mob salta (arco no ar) até o ponto mirado e o círculo do pouso acerta. O pouso fica dentro do **Alcance máximo** e para na parede | Sair do círculo marcado |

**Campos novos na aba Mob Skills** (precisam do SQL `add_npc_skills_projectile.sql`):

| Campo | Coluna | Uso |
|-------|--------|-----|
| **velocidade (uu/s)** | `npc_skills.travel_speed` | Investida, salto e projétil. 0 = 1500 (projétil 1800) |
| **Projétil atravessa** | `npc_skills.aim_flags` (bit 1) | Ligado: acerta todos no caminho (até 10) |
| **VFX do projétil** | `npc_skills.projectile_vfx_path` | Niagara que voa do mob (`/Game/...NS_X.NS_X`). Vazio = projétil invisível (só o aviso) |

A distância da investida e do projétil é o **comprimento**. A largura do caminho é a **largura**. O salto usa o **Alcance máximo** como distância máxima e o **Raio da área** como círculo do pouso.

**O que o C++ já faz:**

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Cast do mob | `src/zone/CombatCoreEngine.cpp` (`processNpcSkillCast`, `resolveNpcSkillCast`) | Trava a mira dos modos 4/6/7 no início do cast; resolve investida (hits e depois o deslize), salto (deslize e depois o círculo) e projétil |
| Deslocamento | `CombatCoreEngine::displaceNpcSelf` | Para na parede pela navmesh, move o mob, manda o 147 e trava a IA enquanto ele desliza (`displacedUntil`) |
| Projétil | `CombatCoreEngine::spawnNpcProjectile` + `tickProjectiles` | Alcance cortado na parede, acerta só jogadores, some se o mob morrer |
| Mira | `src/zone/NpcAiSystem.cpp`, `MobBrainRules.hpp` (`projectileAim`) | Salto mira onde o alvo vai estar no fim do cast; projétil, onde ele vai estar quando o projétil chegar. Investida e salto contam como skill de área no sorteio (valem mais com 2+ jogadores no caminho) |
| Cliente | `Actors/UmbraNpcCharacter.cpp` | Investida: o mob corre (locomoção) pelo caminho. Salto: arco em Z, igual ao do player. Nenhum dos dois toca a animação de empurrão |

**Bestiário do Ossuário depois da E6a:**

| Skill | Mob | Antes | Agora |
|-------|-----|-------|-------|
| Bote | Cão de Ossos | linha | investida de 4,5 m |
| Investida da Ordem | Cavaleiro | linha | investida de 7 m que empurra 4 m |
| Arremetida | Carcaça | linha | investida larga de 9 m |
| Bote Selvagem | Grimfang | linha | investida de 7 m |
| Flecha Fétida | Arqueiro | alvo único | projétil (VFX provisório do frasco ácido do Alchemist) |
| Lança de Osso | Vael Thorn | linha | projétil que atravessa (VFX provisório da faca do Assassin) |
| Salto do Carcereiro (nova, id 525) | Mordrek | — | salto até 9 m; o pouso atordoa 1 s |

**No Editor (opcional):** a animação da skill (**Anim do cast** na aba Mob Skills) toca durante o aviso. Na investida, depois do aviso, o mob usa a corrida da locomoção. Se quiser uma animação de investida própria, faça uma montage que cubra o aviso e o avanço.

**QA (PIE, 1 ou 2 players):**

| Cenário | Esperado |
|---------|----------|
| Cão de Ossos usa o **Bote** | Aviso em linha; o cão corre pela linha e para na parede se houver uma |
| Ficar na linha do **Bote** / sair dela durante o aviso | Toma o dano / não toma |
| Cavaleiro com uma parede atrás de você | A investida para na parede, sem atravessar |
| Arqueiro atira a **Flecha Fétida** enquanto você anda de lado | A flecha sai um pouco à sua frente; virar de direção faz ela errar |
| Atrás de uma coluna | O arqueiro não atira (sem visão); se atirar antes, a flecha para na coluna |
| Mordrek usa o **Salto do Carcereiro** | Círculo no chão; ele salta em arco até o círculo e quem ficou dentro é atordoado |
| Vael Thorn usa a **Lança de Osso** com A e B na mesma linha | A lança atravessa e acerta os dois |
| Player 2 olhando | O mesmo deslize e o mesmo arco nos dois clientes |

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Skill nova continua como linha | Seed antigo, ou zone sem `reload_skills` | Rode `add_npc_skills_projectile.sql` e o seed; reinicie a zone |
| Modo 4/6/7 volta para "Alvo único" ao salvar no Manager | PHP antigo no WAMP | `scripts_main\sync_umbra_api_to_wamp.bat` |
| Projétil invisível | **VFX do projétil** vazio, ou o SQL `add_npc_skills_projectile.sql` não aplicado | Preencha o VFX; rode o SQL e reinicie a zone |
| Mob "teleporta" no fim da investida | Cliente sem a mudança do `UmbraNpcCharacter` | Compile o editor |
| Mob grande entra um pouco na parede no fim da investida | A navmesh é recortada para a cápsula do jogador | Diminua o **comprimento** ou aceite; o mob não atravessa |

---

## 6) Referência de código

- **Servidor:**
  - `src/zone/MobBrainRules.hpp`
  - `src/zone/NpcAiSystem.cpp` (`tick`, `pickBrainSkillId`, `navLineOfSight`)
  - `src/zone/NpcAiSystem.cpp` (`stepNoPath`, `kiteHasRoom`)
  - `src/zone/NpcManager.cpp` (`setAggroTarget`, `addHealThreat`, `refreshAiBrainMap`, `applyAiProfile`, `reloadAiProfiles`, `loadPackGroups`)
  - `src/zone/InstanceManager.cpp` (`party_hp_scale`, `enterInstanceLocked`)
  - `src/admin/ServiceAdminRegister.cpp` (`reload_npc_ai`)
  - `src/zone/CombatCoreEngine.cpp` (`handleNpcDamageResult`, `applyPlayerDamage`, `processNpcSkillCast`)
- **Testes:** `tests/test_mob_brain.cpp`
- **PHP/SQL:**
  - `www/umbra_api/scripts/add_npc_templates_ai_brain.sql`, `add_npc_instances_pack_group.sql`, `create_npc_ai_profiles.sql`, `add_instance_templates_party_hp_scale.sql` e `add_npc_skills_projectile.sql` (E6a)
  - skills de mob: `api/admin/npc_skill_admin_helpers.php` (modos 4/6/7 e campos de viagem)
  - perfis: `api/admin/list_npc_ai_profiles.php`, `save_npc_ai_profile.php` (save/delete) e `npc_ai_admin_helpers.php`
  - moldes de instância: `list_instance_templates.php`, `update_instance_template.php`
  - templates: `api/admin/create_npc_template.php`, `update_npc_template.php`, `list_npc_templates.php`
  - instâncias: `spawn_npc.php`, `update_npc_instance.php`, `list_npc_instances.php`
  - helpers: `instance_admin_helpers.php`
- **Geradores:** `tools/dungeon/vael_thorn_roster.py` (`ai_brain`, `ai_profile_id`, metas de vida e ritmo, `PARTY_HP_SCALE`) e `tools/dungeon/dungeon_layout.py` (`pack_group`)
- **Manager:**
  - models: `Models/NpcTemplateRow.cs`, `Models/NpcInstanceRow.cs`, `Models/NpcAiProfileRow.cs`, `Models/InstanceTemplateRow.cs`
  - view models: `ViewModels/MainViewModel.NpcSpawn.cs`, `ViewModels/MainViewModel.Instances.cs`, `ViewModels/MainViewModel.NpcAiProfiles.cs`
  - `Services/PhpAdminClient.cs`, `Services/GmCommandCatalogService.cs`, `Views/Npcs/NpcEditorView.xaml` e `Views/InstancesEditorView.xaml`
  - E6a: `ViewModels/MainViewModel.NpcSkills.cs` e `Views/MobSkillsEditorView.xaml`
- **Cliente UE (E6a):** `Actors/UmbraNpcCharacter.{h,cpp}` (`BeginVisualDisplacement`, arco do salto)
- **Servidor (E6a):** `src/services/SkillService.cpp` (viagem das skills de mob)

**Fim do guia.**
