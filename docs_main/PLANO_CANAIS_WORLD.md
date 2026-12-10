# PLANO — Canais, múltiplas zonas e serviço World (com análise de exploits)

Plano para rodar o mesmo mapa em vários **canais** (cada um com limite de jogadores) e várias zonas, com troca de canal segura. A análise de exploits cobre o que já existe hoje e o que os canais introduzem.

- **Ordem aprovada:**
  1. **P0-B** (segurança da API, agora com exploits críticos achados nesta análise);
  2. **Fase 1** (canais básicos);
  3. Fase 2 (serviço World);
  4. Fase 3 (viagem entre mapas e várias máquinas).
- **Complementa:** `docs_main/PLANO_PRE_ALPHA_ONLINE.md` (hospedagem, TLS, WebSocket).
- **Status:** P0-B feito. **Fase 1 implementada** (servidor, PHP, UE, Manager, deploy); guia em `docs_main/GUIA_CANAIS_UE561.md`. Fases 2 e 3 pendentes.

---

## 1) Conceitos

| Termo | O que é | Exemplo |
|---|---|---|
| **Mapa** | O level do mundo (`map_id`) | 1 = Arraxis |
| **Canal** | Uma cópia viva do mapa, num **processo `zone_server` próprio** | Arraxis canal 1, canal 2 |
| **Servidor** (`server_id`) | O par mapa × canal; a unidade que sobe, cai e tem limite | `server_id = 101` (mapa 1, canal 1) |
| **Camada** | Instância/dungeon **dentro** de um canal (`instanceId`, já existe) | Cópia 3 da dungeon X no canal 1 |

**Decisão:** canal = processo separado. Separa CPU e falhas e permite ir para outra máquina depois. Instâncias e dungeons continuam como camadas dentro do canal.

**Limites por canal:**

| Limite | Padrão sugerido | Efeito |
|---|---|---|
| `soft_cap` | 60 | Acima disso, a escolha automática manda para outro canal |
| `hard_cap` | 80 | Ninguém entra. Também barra na própria zone (`max_players_per_zone`) |

Entre o suave e o rígido, só entra quem escolher de propósito (lista de canais, ou "ir para o canal do grupo/guilda/amigo").

---

## 2) Arquitetura por fase

### Fase 1 — canais sem processo World (coordenação pelo MySQL)

```
Cliente ──HTTPS──► PHP: login, lista de canais (lê game_servers)
   │
   └──WSS──► Caddy /z/<server_id> ──► zone_server <map> <canal>
                                         │  heartbeat 5 s → game_servers
                                         │  presença      → players.current_server_id / transfer_state
                                         │  tickets       → transfer_tickets (uso único)
                                         └─ MySQL
```

- **Entrega:** separação de carga, troca de canal segura e lista de canais com lotação.
- **Limitação aceita na Fase 1:** sussurro, chat de guilda/grupo e presença de amigos **só funcionam dentro do mesmo canal**.
  - Enquanto a Fase 2 não sai, abrir **um canal por mapa** por padrão.
  - O segundo canal abre só quando o primeiro passar do limite suave.

### Fase 2 — serviço World (barramento interno)

```
zone A ─┐                         ┌─ zone B
zone C ─┼── TCP interno (HMAC) ───┤  World: registro, saúde, presença, roteamento
        │   127.0.0.1 / rede       │  de chat/convites, abertura de canal sob demanda
        └──────── privada ─────────┘
```

- **O cliente nunca fala com o World.** Ele fala com a zone, que repassa ao World.
- **Mudanças:**
  - o World passa a emitir os tickets e a empurrar o "kick" quando a conta entra em outro lugar;
  - o polling da Fase 1 sai;
  - entram roteamento de chat/convite e presença global.
- **Base:** aproveita só o esqueleto do processo `World` atual (config, logger, admin). O contrato é novo.

### Fase 3 — viagem entre mapas e várias máquinas

- Portal → ticket para outro `map_id`.
- Canais distribuídos em mais de uma VPS, com rede privada entre elas e o World como diretório.

---

## 3) Dados (Fase 1)

Migrations idempotentes em `www/umbra_api/scripts/`.

| Tabela / coluna | Campos principais | Uso |
|---|---|---|
| `game_servers` (nova) | `server_id` PK, `map_id`, `channel_no`, `public_url` (wss), `internal_host`, `ws_port`, `admin_port`, `state` (`starting`/`online`/`draining`/`offline`), `ccu`, `soft_cap`, `hard_cap`, `build_version`, `last_heartbeat` | Diretório. A zone faz upsert a cada 5 s. O PHP e as zones leem |
| `players.current_server_id` (nova coluna, NULL) | — | Onde o personagem **está carregado**. Só a zone escreve |
| `players.transfer_state` (nova coluna) | `none` / `saving` / `released` | Máquina de estados da troca |
| `players.transfer_to_server_id`, `transfer_started_at` | — | Destino e prazo da troca |
| `transfer_tickets` (nova) | `ticket_hash` PK (SHA-256), `account_id`, `player_id`, `session_version`, `from_server_id`, `to_server_id`, `expires_at`, `consumed_at`, `created_ip` | Ticket de uso único |
| `player_runtime_state` (nova) | `player_id` PK, `hp`, `mana`, `pos/rot`, `instance` (sempre 0 na troca), `buffs_json`, `debuffs_json` (com tempo restante), `cooldowns_json`, `combat_until`, `saved_at`, `saved_by_server_id` | Estado em memória que **não pode resetar** na troca |
| `loot_lockouts` (nova) | `account_id`, `npc_template_id`, `period_key`, `kills` | Trava de farm de chefe por conta (anti channel-hopping) |
| `security_events` (nova) | `id`, `account_id`, `player_id`, `server_id`, `kind`, `detail`, `ip`, `created_at` | Log anti-cheat: tentativa de reuso de ticket, troca negada, rate limit, velocidade |

**Usuários do MySQL por papel (menor privilégio):**
- `umbra_zone` não lê `accounts.password_hash`;
- `umbra_api` não escreve `game_servers`.

---

## 4) Portas, processos e rotas

| Item | Regra nova |
|---|---|
| Linha de comando | `zone_server --map <map_id> --channel <n>`. O `server_id` vem da tabela `game_servers` (o Manager cadastra) |
| Porta de jogo | `zone.base_port + server_index` |
| Porta admin | `admin.zone_base_port + server_index`, numa faixa **separada** das portas admin de auth/world/gateway (corrige o conflito 9104 atual) |
| systemd | `umbra-zone@<map>-<canal>.service` |
| Caddy | `wss://<domínio>/z/<server_id>` → `127.0.0.1:<porta>` (bloco gerado por script a partir de `game_servers`) |
| Cliente | Usa a `public_url` que o servidor devolve. **Nunca** monta a URL sozinho em produção |

---

## 5) Protocolo novo (zone WS)

O último opcode em uso é o **140** (`BossState`), e o `CLAUDE.md` §4 está desatualizado (diz 118). Conferir o enum antes de alocar.

| Opcode | Direção | Conteúdo |
|---|---|---|
| 141 `ChannelListRequest` | C→S | — |
| 142 `ChannelList` | S→C | `u16 count` + por canal: `u32 server_id`, `u16 channel_no`, `u8 load` (0 vazio, 1 normal, 2 cheio acima do suave, 3 lotado), `u8 flags` (grupo/guilda/amigo presente). **Sem CCU exato** (não dá informação a farmers) |
| 143 `ChannelSwitchRequest` | C→S | `u32 target_server_id`, `u8 reason` (0 lista, 1 grupo, 2 guilda, 3 amigo) |
| 144 `ChannelSwitchResult` | S→C | `u8 status` (0 ok, 1 em combate, 2 cooldown, 3 lotado, 4 instância/duelo/troca/loja, 5 destino offline, 6 erro), `u16 cooldown_s`, `str url`, `str ticket` (só com ok) |
| 109 `SessionAuth` (existente) | C→S | Campo **trailing** `str transfer_ticket` (vazio = login normal). Decoder tolera frame antigo |

Todas as strings vão como `u16` de tamanho + UTF-8, com limite: URL ≤ 256, ticket = 64 caracteres hex.

---

## 6) Fluxos

### 6.1 Entrada normal (login)

1. O PHP devolve os personagens e a **lista de canais** do mapa salvo (lotação em faixas).
2. A escolha automática pega o canal menos cheio abaixo do suave. A escolha manual pode ir até o rígido.
3. O cliente conecta na `public_url` e manda o opcode 109 sem ticket.
4. A zone B autentica (JWT + `session_version` + dono do personagem) e confere a presença:
   - `current_server_id` vazio → carrega.
   - `current_server_id` = outro servidor **vivo** (heartbeat < 15 s) → espera até 10 s pela liberação (o servidor antigo expulsa a conta, ver 6.3). Se não liberar, recusa com "Seu personagem ainda está saindo de outro canal".
   - `current_server_id` = servidor **morto** (heartbeat velho) → assume, usando o último estado salvo.
5. Grava `current_server_id = B` **antes** de colocar o personagem no mundo.

### 6.2 Troca de canal (o caminho crítico)

```
Cliente        Zone A (origem)                         MySQL                       Zone B (destino)
  |--143------->| valida regras (§7) e destino           |                               |
  |             | transfer_state=saving; tira do mundo    |                               |
  |             | (some para os outros, para de agir)     |                               |
  |             | BARREIRA: aguarda a fila de gravação    |                               |
  |             | do jogador esvaziar ─────────────────► grava tudo                         |
  |             | grava runtime_state (prepared) ──────► ok                                 |
  |             | gera ticket (32 bytes aleatórios),      |                               |
  |             | salva só o hash, state=released ─────► ok                                 |
  |<--144 ok----| url + ticket; fecha a sessão           |                               |
  |--------------------------------- conecta + 109 com ticket ----------------------------->|
  |             |                                         |<── consome ticket (atômico) ──|
  |             |                                         |    confere released→B        |
  |             |                                         |<── current_server_id=B ───────|
  |<------------------------------------ entra no mundo com o estado salvo ----------------|
```

- **Barreira:**
  - Hoje há um único escritor e a fila é FIFO. A barreira é um marcador enfileirado depois das escritas do jogador; quando ele executa, tudo o que veio antes foi gravado.
  - **Pré-requisito:** a fila não pode mais descartar escritas (ver E09).
- **Consumo atômico:** `UPDATE transfer_tickets SET consumed_at = NOW() WHERE ticket_hash = ? AND player_id = ? AND to_server_id = ? AND consumed_at IS NULL AND expires_at > NOW()`, aceito só com `rowCount == 1`. Na mesma transação: `players.transfer_state = 'released' AND transfer_to_server_id = B`.
- **Prazos:**
  - ticket expira em 30 s;
  - `saving` preso por mais de 60 s → a zone A (ou a varredura do PHP) volta para `none` e o jogador reloga normal;
  - nada de estado parcial: o que vale é o último snapshot gravado.
- **Tudo fora do recv:**
  - o 143 só **enfileira**;
  - validação, banco e ticket rodam no worker (regra da zone);
  - no destino, o consumo do ticket roda onde já roda a auth do 109.

### 6.3 Saída, queda e expulsão

| Caso | Comportamento |
|---|---|
| Logout ou desconexão normal | A zone tira o personagem, passa pela barreira, grava o `runtime_state` e **só então** limpa `current_server_id`. Isso fecha o "relog rápido em outro canal" |
| Desconexão **em combate** | O personagem fica no mundo por 10 s (pode morrer), depois sai como acima. Anti combat-log |
| Login em outro lugar (`session_version` subiu) | Fase 1: cada zone confere, a cada 3 s e em lote, o `session_version` das contas conectadas e expulsa as que mudaram. Fase 2: o World empurra o kick na hora |
| Zone A cai (crash) | Heartbeat para. Depois de 15 s, as zones e o PHP tratam A como morta: os personagens dela entram em qualquer canal com o último estado salvo. **Salvamento periódico** a cada 60 s + em eventos de economia (já é imediato via fila) limita o rollback |
| Zone A sendo desligada (`draining`) | Para de aceitar entradas, avisa os jogadores e transfere todos para outro canal do mapa |

---

## 7) Regras da troca de canal

A troca é **negada** quando o jogador está:
- em combate, ou houve dano dado/recebido nos últimos **10 s**;
- morto, com CC ativo, conjurando ou canalizando;
- dentro de instância ou dungeon (sair primeiro);
- em duelo ou com pedido de duelo pendente;
- com troca aberta, loja pessoal aberta, janela de loot aberta, refino/craft em andamento ou correio com anexo sendo resgatado.

Limites de frequência:
- **cooldown de 60 s** entre trocas;
- **máximo de 10 trocas por hora** por conta (passou disso, cooldown de 10 min);
- no destino: acima do suave só com motivo (grupo/guilda/amigo); acima do rígido, nunca.

---

## 8) Catálogo de exploits

Severidade:
- **Crítico:** cria item, ouro ou EXP do nada, ou toma conta alheia;
- **Alto:** dupe ou rollback, fuga de regras centrais;
- **Médio:** vantagem injusta;
- **Baixo:** incômodo ou vazamento de informação.

Origem:
- **E** = **existe hoje** (confirmado no código);
- **C** = introduzido pelos canais.

### 8.1 Existentes hoje (P0-B)

> **Status:** E01–E07, E09, E10 e E14 (parcial) corrigidos. Ver a tabela P0-B em `docs_main/PLANO_PRE_ALPHA_ONLINE.md`. Pendentes de baixo risco: E11 (confirmar), E12 (vira presença da zone na Fase 1), E13 (CORS nos demais endpoints).

| ID | Exploit | Sev. | Evidência | Proteção |
|---|---|---|---|---|
| **E01** | **Qualquer jogador cria qualquer item**: `api/inventory/add_item.php` só exige um JWT de jogador e aceita `item_template_id` e `quantity` do corpo | **Crítico** | O cliente chama em `Core/UmbraGameInstance.cpp:4101` | Tornar **só admin** (`requireAdminAuth`) e tirar a chamada do cliente. Item só nasce no servidor (loot, quest, vendor, craft, correio do admin) |
| **E02** | **Qualquer jogador dá EXP a si mesmo**: `api/character/grant_experience.php` confere a posse do personagem, mas não exige admin; `amount` vem do corpo | **Crítico** | Código do endpoint | Só admin + teto por chamada + auditoria. EXP de jogo vem só da zone |
| **E03** | **Qualquer jogador cria ou altera zonas de EXP**: `api/zone/upsert_exp_zone.php` (raio, `exp_per_tick`, intervalo) com JWT de jogador | **Crítico** | Chamado por `Actors/UmbraExpZone.cpp` (ferramenta de editor) | Só admin. A ferramenta do editor usa token admin. Bloquear em produção |
| E04 | **Vender para NPC de longe**: o vendor confere distância com a posição **enviada pelo cliente** (`npcVendorExtractClientPos`) | Médio | `api/npc_vendor/*` | Usar a posição do servidor (Fase 1: `runtime_state`/presença gravada pela zone), com tolerância |
| E05 | **Força bruta e enumeração no login**: sem limite de tentativas; "Username não encontrado" × "Senha incorreta"; exceção vai para o cliente; token fallback `base64(usuario:hora)` | Alto | `api/login.php` | Limite por IP e por conta (`auth_attempts`), mensagem única, erro genérico, sem fallback |
| E06 | Criação de contas em massa | Médio | `api/register.php` | Limite por IP, validação, senha mínima. Depois: verificação de e-mail ou convite (pré-alpha fechado = **código de convite**) |
| E07 | **Corrida (double spend)** em endpoints com transação mas sem `SELECT ... FOR UPDATE`: `social/accept_trade_request.php`, `storage/move_from_storage.php`, `inventory/split_item.php` (e outros a auditar). Duas requisições simultâneas podem usar o mesmo item ou ouro duas vezes | Alto | Contagem de `FOR UPDATE` = 0 | Travar as linhas lidas (`FOR UPDATE`) ou `UPDATE ... WHERE quantidade >= x` conferindo `rowCount`. Teste de concorrência com 20 requisições paralelas |
| E08 | Endpoints de debug públicos (`test.php`, `admin/test_api.php`, `character/create_character_debug.php`, `character/debug_test.php`) | Médio | — | Remover do deploy + bloqueio no Caddy (feito no modelo) |
| E09 | **Rollback/dupe por fila cheia**: a fila de gravação da zone (`kDbWriteQueueCap = 4096`) **descarta a escrita mais antiga** quando enche (lag do MySQL). Loot, ouro e EXP somem; em conjunto com trade ou correio, vira dupe | Alto | `CombatCoreEngine.cpp` (`enqueueDbWrite`) | Nunca descartar escrita de economia: fila separada sem descarte (ou backpressure que pausa loot/recompensa), métrica e alerta. Escrita que falha → nova tentativa + `security_events` |
| E10 | **SQL montado como texto** na fila da zone (`enqueueDbWrite(std::string sql)`): qualquer campo vindo do jogador (nome, texto) concatenado vira injeção | Médio (a auditar) | `CombatCoreEngine`, serviços da zone | Auditoria de cada `enqueueDbWrite` com texto; migrar para comando com parâmetros (`executePrepared`) |
| E11 | Uso de consumível por dois caminhos (PHP `use_item.php` e zone `ConsumableService`): risco de furar cooldown ou efeito | Médio (a confirmar) | `GameInstance.cpp:4649/5156` | Um só dono: a zone. O PHP recusa consumíveis de combate |
| E12 | Presença informada pelo cliente (`report_online.php`/`report_offline.php`) | Baixo | — | Presença passa a ser escrita só pela zone (`current_server_id`) |
| E13 | CORS `*` | Baixo | Vários endpoints | Remover (o cliente nativo não usa) |
| E14 | Segredos versionados / senha reaproveitada | Alto | Ver plano pré-alpha §4 | P0-C |

### 8.2 Introduzidos pelos canais (Fase 1 já nasce protegida)

> **Status (Fase 1):** C01–C07, C09–C16, C18–C21 (trade/loja) e C22 (faixas de lotação, sem CCU) implementados; C08 com trava por conta (sem "chefe só no canal 1"); C17 com URL `wss://` do mesmo host no cliente; C03 coberto pela presença presa (10 s em combate) em vez de cooldown de relog. Ficam para a Fase 2: C21 (EXP de grupo e distância no PHP), C23, C24 (limite por IP de contas simultâneas).

| ID | Exploit | Sev. | Proteção |
|---|---|---|---|
| **C01** | **Dupe por estado velho**: B carrega o personagem antes de A gravar o último loot, troca ou gasto | **Crítico** | Barreira de gravação (6.2) + `transfer_state`; B só aceita com `released → B`; fila sem descarte (E09) |
| **C02** | **Duas cópias vivas** (A ainda tem o personagem quando B carrega): itens largados, trocados ou vendidos em paralelo | **Crítico** | `current_server_id` como trava: B recusa se o personagem pertence a um servidor vivo; A só limpa depois da barreira; checagem em lote de `session_version` (6.3) |
| **C03** | **Relog rápido** (desconectar de A e entrar logo em B pelo login normal) para pular a barreira ou o cooldown | Alto | Mesma trava: na desconexão, A só libera depois de gravar; B espera até 10 s ou recusa. O cooldown de troca vale também para relog em **outro** canal (`players.last_channel_switch_at`) |
| C04 | **Reuso ou roubo de ticket** | Alto | Uso único (consumo atômico), 30 s, ligado a conta + personagem + destino + `session_version`; só o hash fica no banco; trafega só em WSS; tentativa repetida → `security_events` |
| C05 | **Forjar ticket** | Alto | 32 bytes de `RAND_bytes` (OpenSSL), não derivado de dados do jogador; sem o hash no banco, não existe |
| **C06** | **Fugir de combate ou morte** trocando de canal | Alto | Regras do §7 (combate nos últimos 10 s, morto, CC, conjurando). Desconexão em combate deixa o corpo no mundo por 10 s |
| **C07** | **Resetar cooldowns, buffs, debuffs, DoTs, CC, HP e mana** com a troca (hoje ficam em memória) | Alto | `player_runtime_state` com **tempo restante** de cada efeito, gravado pela barreira e restaurado em B. HP/mana exatos, nunca "cheio". A troca não pode servir de cura |
| **C08** | **Channel hopping de chefe/raro**: matar o chefe em cada canal (cada canal tem o seu) | Médio/Alto (economia) | `loot_lockouts` por **conta** e período para chefes marcados no Manager. Opção "chefe só no canal 1". Cooldown de troca. Respawn de raros com variação |
| C09 | **Loot hopping**: matar, trocar e voltar mantendo direito ao loot, ou loot em dois canais | Médio | A troca é negada com janela de loot aberta; o direito de loot é do canal e some na saída. Loot não reivindicado não viaja |
| C10 | **Reset de instância/dungeon** ao sair pela troca | Médio | A troca é negada dentro da instância; as travas de instância (se houver) são por conta no banco, não por canal |
| C11 | **Fugir de duelo, troca, loja ou correio** no meio da operação | Médio | §7: a troca é negada com qualquer uma aberta. O PHP recusa operações de economia com `transfer_state ≠ none` (helper `assertPlayerNotTransferring`) |
| **C12** | **Teleporte pela troca** (escolher onde aparecer) | Alto | A posição de chegada é a do snapshot gravado por A, **nunca** a do cliente. Se for inválida em B, vai para o spawn seguro do mapa |
| C13 | **Speedhack na chegada** (o validador de movimento começa "sem posição anterior") | Médio | B inicia o validador com a posição do snapshot e o timestamp da chegada |
| C14 | **Spam de troca** (DoS em zone ou banco) | Médio | Cooldown de 60 s + 10/hora + limite de mensagens/s do WS (já feito) + `security_events` |
| C15 | **Segurar vagas** (reservar e não entrar) para lotar canal | Baixo | A reserva é o próprio ticket (30 s). 1 ticket ativo por conta. B confere o `hard_cap` na entrada de novo |
| C16 | **Furar o limite** com "ir para amigo" | Baixo | Entre o suave e o rígido, só com motivo validado no servidor (grupo/guilda/amizade aceita, sem bloqueio). Acima do rígido, nunca |
| C17 | **Servidor falso no diretório** (alguém registra uma zone ou altera a `public_url`) | Alto | Só o usuário MySQL `umbra_zone` escreve `game_servers`, e só da própria máquina. O Manager edita `soft_cap`/`hard_cap`/`state` pelo admin auditado. O cliente aceita só URL `wss://` do domínio oficial (lista no ini) |
| C18 | **Zone comprometida** emitindo tickets ou alterando outros jogadores | Médio | Menor privilégio no MySQL; ticket aceito só se `from_server_id` era o `current_server_id` do personagem; auditoria |
| C19 | **Crash no meio da troca** → personagem preso ou em dois estados | Médio | Prazos (6.2): `saving` > 60 s volta para `none`; o último snapshot completo vence; nunca há estado parcial porque o snapshot é gravado numa transação |
| C20 | **Build diferente entre canais** (regra ou item diferente) | Médio | `build_version` em `game_servers`; troca e entrada só para o mesmo build; o cliente com versão mínima (pré-alpha P1-2) |
| C21 | **Trade, loja ou EXP de grupo entre canais diferentes** (negociar sem estar perto) | Médio | O PHP confere `current_server_id` igual + distância pela posição do servidor. `PartyShare` divide EXP só no mesmo servidor e raio |
| C22 | **Stalking** (descobrir em que canal alguém está) | Baixo | O canal aparece só para amigos, grupo e guilda, respeitando o bloqueio. Opção "aparecer offline" (Fase 2) |
| C23 | **Chat entre canais (Fase 2): remetente falso, flood, bypass de bloqueio** | Médio | O remetente vem da sessão na zone, nunca do pacote; limite por conta **global** no World; bloqueio conferido no World; limite de tamanho |
| C24 | **Multi-conta/bots** espalhados por canais | Médio | Limite de conexões por IP (feito), `security_events` com IP, limite suave de contas simultâneas por IP, revisão manual no pré-alpha |
| C25 | **Arbitragem entre canais** (vendor ou loot diferente por canal) | Baixo | Mesmas tabelas para todos os canais (vêm do banco). Nada de config por canal que mexa em preço ou drop |

---

## 9) Proteções transversais

1. **Uma fonte de verdade por coisa:**
   - posição, combate e consumo → zone;
   - itens e ouro → banco (com transação e trava);
   - o cliente só **pede**.
2. **Máquina de estados do personagem:** `none → saving → released → none`, gravada no banco. O PHP recusa economia fora de `none`.
3. **Barreira de gravação por jogador** + fila de economia que nunca descarta.
4. **Idempotência:** ticket, resgate de correio, recompensa de quest e de missão de guilda marcam "consumido" de forma atômica (`UPDATE ... WHERE consumed IS NULL` + `rowCount`).
5. **Auditoria:** `security_events` para negações, reuso de ticket, rate limit, velocidade e falha de gravação. Painel no Manager (Fase 1).
6. **Testes de exploit automatizados:** cada ID do §8 vira um caso no bot de carga ou um teste C++/PHP (§11).

---

## 10) Lista de arquivos (prevista)

### P0-B (próximo lote)

| Camada | Arquivos |
|---|---|
| PHP | `api/inventory/add_item.php`, `api/character/grant_experience.php`, `api/zone/upsert_exp_zone.php` (só admin); `api/login.php`, `api/register.php`; `helpers/rate_limit_helper.php` (novo); `api/npc_vendor/*` + helper (posição do servidor); endpoints com corrida (E07) apontados pelo `/auditar-php` |
| SQL | `scripts/create_auth_attempts.sql` (novo) |
| UE | `Core/UmbraGameInstance.cpp` (tirar a chamada de `add_item.php` e conferir quem usa); `Actors/UmbraExpZone.cpp` (token admin) |
| Zone | `CombatCoreEngine.{hpp,cpp}` (fila de economia sem descarte, E09) |
| Docs | `docs_main/PLANO_PRE_ALPHA_ONLINE.md` (status) |

### Fase 1 (canais)

| Camada | Arquivos |
|---|---|
| SQL | `create_game_servers.sql`, `add_players_presence_fields.sql`, `create_transfer_tickets.sql`, `create_player_runtime_state.sql`, `create_loot_lockouts.sql`, `create_security_events.sql` |
| Zone | `main_zone.cpp` (`--map/--channel`), **novos** `ChannelDirectory.{hpp,cpp}` (heartbeat, leitura do diretório) e `ChannelTransferService.{hpp,cpp}` (regras, barreira, ticket); `MovementProtocol.hpp` (141–144 + trailing no 109); `MovementServer.hpp` (enfileirar 141/143); `MovementSessionAuth.hpp` (consumo do ticket, trava de presença, checagem em lote de `session_version`); `CombatCoreEngine` (snapshot e restauração do runtime state, combate nos últimos 10 s, barreira); `CharacterStateLoader`; `LootService` (lockouts); `admin/AdminBootstrap.hpp` (faixa de portas) |
| PHP | `api/zone/list_channels.php` (novo); `helpers/presence_helper.php` (novo, `assertPlayerNotTransferring` + mesmo servidor/distância) aplicado em trade, loja, correio, leilão, depósito e vendor; `api/login.php` (lista de canais) |
| Manager | Aba **Servidores/Canais** (`game_servers`: estado, CCU, limites, drenar); **Segurança** (`security_events`); flag de chefe com lockout/"só canal 1" no NPC |
| UE | GameInstance (lista de canais, pedido de troca, reconexão com ticket e tela de carregamento); `UmbraChannelSelectWidget` (novo, base C++); `NetMovementClient.cpp` (forward 142/144) |
| Deploy | `deploy/linux/umbra-zone@.service` (instância `<map>-<canal>`), gerador do bloco Caddy por `game_servers` |
| Guia | `docs_main/GUIA_CANAIS_UE561.md` |

---

## 11) QA de exploits (cada item precisa falhar de forma segura)

| Teste | Esperado |
|---|---|
| E01–E03: chamar `add_item`, `grant_experience`, `upsert_exp_zone` com token de jogador | 403 |
| E05: 10 senhas erradas seguidas | Bloqueio temporário, mesma mensagem para usuário inexistente |
| E07: 20 requisições paralelas de `split_item` / `move_from_storage` / aceitar troca | Quantidade total conservada |
| E09: MySQL travado por 30 s com loot acontecendo | Nada descartado; ao voltar, tudo gravado |
| C01/C02: matar mob, lotar a fila e pedir troca na hora | Item presente em B; nunca duplicado |
| C03: desconectar e logar em B em < 1 s | B espera ou recusa; nunca duas cópias |
| C04: reusar o mesmo ticket (segunda conexão) | Recusado + `security_events` |
| C06: pedir troca com dano há 5 s / morto / conjurando | Status 1 (em combate) |
| C07: buff de 5 min e cooldown de 60 s → trocar | Mesmos tempos restantes em B; HP/mana iguais |
| C08: matar chefe com lockout em dois canais | Loot só na primeira kill do período |
| C12: cliente modificado manda posição na chegada | Ignorada; aparece na posição salva |
| C14: 20 pedidos de troca em 10 s | Cooldown; o resto é negado e logado |
| C19: `kill -9` em A no meio da troca | Em até 60 s o jogador entra em qualquer canal com o último snapshot, sem duplicar |
| Geral: PIE com 2 players em canais diferentes | Um não vê o outro; troca leva os dois para o mesmo canal |

---

## 12) Decisões pendentes (suas)

1. Valores: limite suave/rígido (60/80?), cooldown de troca (60 s?), janela de combate (10 s?).
2. Chefes: lockout por conta (quantas kills por dia/semana?) ou "chefe só no canal 1"?
3. Pré-alpha fechado com **código de convite** no cadastro (recomendado)?
4. Na Fase 1, aceitar chat de guilda/grupo e sussurro só dentro do canal (abrindo 1 canal por mapa até a Fase 2)?

**Fim do plano.**
