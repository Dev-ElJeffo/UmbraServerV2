# Endpoints PHP já auditados

## 2026-11-08 — PR #24 (origem: branches do Cursor, auditoria parcial)

Só os endpoints apontados pelo Cursor; o restante de `api/**` **ainda não foi auditado**.

| Endpoint | Achado | Situação |
|---|---|---|
| `api/combat/apply_vitals.php` | IDOR no `player_id` (source) | Corrigido (403) |
| `api/combat/dot_apply.php` | IDOR no `source_player_id` | Corrigido |
| `api/combat/dot_remove.php` | IDOR (alvo/source) | Corrigido (dono do alvo **ou** do source) |
| `api/combat/respawn.php` | IDOR no `player_id` | Corrigido |
| `api/skills/set_skillbar.php` | IDOR no `player_id` | Corrigido |
| `api/admin/*` (ban, items, accounts, status) | Sem auth (alegado pelo Cursor) | Já protegido por `requireAdminAuth` |

**Em aberto (design):** `apply_vitals.php` aplica o `delta_health`/`delta_mana` calculado pelo cliente (combate legado V1).

## 2026-12-09 — auditoria geral de `api/**` (rodada 1, só levantamento)

Corrigido nesta rodada: `api/social/get_friend_list.php` (vazava `$e->getMessage()`; mostrava online de quem bloqueou o jogador; lia todos os `player_sessions`). Ganhou `channel_no`/`map_id`.

**Em aberto (próximas rodadas):**

| # | Sev. | Endpoint | Achado |
|---|---|---|---|
| A1 | Crítica | `api/combat/apply_vitals.php` | Qualquer jogador altera HP/mana de **qualquer** `target_player_id` (matar/curar à distância). Só confere o dono do source. UE usa só para dano em si mesmo (lava): restringir alvo = source e deltas ≤ 0 |
| A2 | Crítica | `api/admin/gallery/*` (upload, delete, update, add, manage_site_image, scan) | "Auth" é só o `username` de um admin no body, sem senha/token. Upload valida MIME/extensão (sem webshell), mas qualquer um sobe/apaga imagens do site |
| A3 | Crítica | `api/character/create_character_debug.php` | Sem auth: cria personagem em qualquer `account_id` e ecoa input/erros. Remover |
| A4 | Alta | `api/character/update_position.php` | Posição e `current_zone` vindas do cliente: teleporte (e troca de mapa) gravado no banco, carregado pela zone no próximo vínculo. Usado pelo UE (`SavePlayerPosition`). Recusar quando a zone tem presença (a zone é a autoridade) ou desativar |
| A5 | Alta | `api/test.php`, `api/character/debug_test.php`, `api/admin/test_api.php` | Endpoints de teste públicos que ecoam erro do banco. Remover |
| A6 | Média | ~55 endpoints (auction, shop, crafting, social/trade, social/guild, admin/*) | `'error' => $e->getMessage()` / `'message' => '...' . $e->getMessage()` na resposta 500 |
| A7 | Média | `api/social/create_guild.php` | `creation_cost_gold` vem do body (cliente cria guilda de graça com 0). Sem checagem de presença (`umbra_lock_players`) |
| A8 | Média | `helpers/jwt_helper.php` / `api/common/jwt_helper.php` | Token de jogador não confere `session_version` nem `banned`: banido ou sessão substituída segue usando a API até expirar (1 h) |
| A9 | Média | `api/npc/spawn_npc.php`, `npc/update_npc_template.php`, `combat/log_damage.php` | Escrita admin com `verifyAdminFromJWT` (flag `isadmin` da conta de jogo), fora do `requireAdminAuth` (escopo `umbra_manager`) e sem `auditAdminWrite` |
| A10 | Baixa | 252 arquivos | `Access-Control-Allow-Origin: *` (token vai no body/Bearer, não em cookie: risco baixo; fechar para o domínio do site em produção) |
| A11 | Baixa | `api/skills/export_skills_*.php` | Sem auth (expõe a tabela de skills inteira) |

Sem achado: SQL concatenado com input (as colunas interpoladas são fixas); economia (inventário, storage, ouro, leilão, loja, vendor, correio, refino, craft) com transação + `FOR UPDATE` + `umbra_lock_players`; correio amarra `recipient_player_id`; login com rate limit e `password_verify` de tempo constante.

### 2026-12-09 — rodada 2 (correções)

| # | Situação |
|---|---|
| A1 `combat/apply_vitals.php` | **Corrigido**: personagem = o do JWT; `target_player_id`/`player_id` do body só podem repetir ele (403); delta positivo recusado (403). Cura/combate entre jogadores ficam na zone |
| A2 `admin/gallery/*` | **Falso positivo**: `verifyGalleryAdmin()` chama `authenticateAdminRequest()` (JWT `umbra_manager`, papel super/content). A varredura só procurava `requireAdminAuth`. Obs.: o `admin/gallery_editor.html` manda só `username`, então hoje ele falha (problema funcional, não de segurança) |
| A3 `character/create_character_debug.php` | **Removido** (repo e WAMP) |
| A4 `character/update_position.php` | **Desativado**: responde `success: true, saved: false` sem gravar. A zone é a dona da posição (autosave + saída/troca de canal) |
| A5 `api/test.php`, `character/debug_test.php` | **Removidos** (repo e WAMP). `admin/test_api.php` fica: só devolve "API funcionando", sem dado |

**Novo achado (para a próxima rodada):**
- A12 (Média): vários endpoints recebem `pos_x/pos_y/pos_z` do cliente (`AppendLocalPlayerPositionToJson` no UE) para checar distância de NPC (vendor, quest, etc.). Posição do cliente como autoridade: comprar/vender/entregar quest de longe. Conferir cada um e trocar pela posição salva pela zone (ou mover a ação para opcode da zone).
- Lição da varredura: checar também `verifyGalleryAdmin`, `authenticateAdminRequest` e `verifyAdminFromJWT` antes de marcar "sem auth".

### 2026-12-09 — rodada 3 (correções)

| # | Situação |
|---|---|
| A12 vendor/quest (posição do cliente) | **Corrigido em parte**. Causa: a zone não tinha autosave periódico (a função existia, só rodava por comando admin), então a tolerância era 630 m. Agora: autosave da zone a cada 10 s (`zone.position_autosave_sec`), pela fila de gravação do combate, com trava `current_server_id = este servidor`; tolerância do `npc_vendor_helper.php` 630 m → 216 m; checagem de zona do helper corrigida (`(int)"Zone_1"` dava 0). Resto: a ação ainda confia na posição do cliente dentro de 216 m (correção total = ação pela zone) |
| A6 vazamento de exceção | **Corrigido** em 86 arquivos (script): resposta 500 / `catch` genérico sem `getMessage()` (chaves `error`/`details` removidas; `'Texto: ' . getMessage()` → `'Texto'`; `message` → `'Erro interno'`). Mantidos de propósito: 24 `catch (InvalidArgumentException)` (validação, 400) e `TradeAbortException` |
| A7 `social/create_guild.php` | **Corrigido**: custo fixo no servidor (`UMBRA_GUILD_CREATION_COST_GOLD = 100000`, o body é ignorado) + `umbra_lock_players` |
| A8 revogação de token | **Corrigido**: `helpers/session_check_helper.php`, chamado pelos dois `validateJWTRequest` (helpers/ e api/common/): conta banida ou `session_version` diferente = 401. Token do Manager (`scope=umbra_manager`) pula a checagem de sessão; sem a coluna, pula |
| A9 `npc/spawn_npc.php`, `npc/update_npc_template.php`, `combat/log_damage.php` | **Corrigido**: `requireAdminAuth` (escopo do Manager; super/content, log_damage super/ops) + `auditAdminWrite`. Nenhum cliente usa essas rotas |

**Em aberto:** A10 (CORS `*`), A11 (`skills/export_skills_*.php` sem auth), resto do A12.

### 2026-12-09 — rodada 4 (correções)

| # | Situação |
|---|---|
| A10 CORS `*` | **Corrigido**: `helpers/cors_helper.php` (`umbra_send_cors()`) no lugar do `Allow-Origin: *` em 252 arquivos. Origens permitidas: env `UMBRA_CORS_ORIGINS` (lista separada por vírgula) ou `cors_origins` no `secrets.local.php`, ecoando a `Origin` com `Vary: Origin`. Sem lista: `*` só com `environment = development` (env `UMBRA_ENV` ou `config/server.json`). Sem ambiente encontrado = produção = sem header. UE e Manager não passam por CORS |
| A11 `skills/export_skills_*.php` | **Corrigido**: livres só em development (download no navegador para a DataTable); fora disso `requireAdminAuth` (super/content). Nenhum cliente chama |
| A12 resto | **Reduzido**: autosave da zone a cada 3 s (mínimo 2), só de quem andou mais de 50 uu (`lastSavedPos_`; o `forceSavePositions` grava todos). Tolerância do vendedor 216 m → 90 m (`NPC_VENDOR_CLIENT_POS_MAX_DRIFT = 9000`). Residual aceito: ~90 m de alcance extra no vendedor; a correção total é a compra pela zone |

**Novos achados (rodada 4)**, removidos na rodada 5 com OK do usuário:
- A13 (Crítica) PHP soltos na raiz da API, sem auth: `setup_admin.php` (`ALTER TABLE` + `isadmin=1` na conta id 1; em banco novo quem registrar primeiro vira admin), `fix_inventory_endpoints.php` (reescreve arquivos PHP a cada acesso), `tcp_auth.php` (loop infinito com `set_time_limit(0)` na porta 9000 = DoS), `diagnostico_completo.php`, `debug_storage_detailed.php`, `test_storage_simple.php`, `test_api_direct.php` (debug, vazam exceção). A migration do `isadmin` já existe em `scripts_main/add_admin_column.sql`.
- A14 (Alta) só no WAMP, fora do repo: `api/inventory/refine_item.php` e `get_refinement_config.php` (cópias de abril; o UE usa `api/refinement/`). O `refine_item` antigo não tem `FOR UPDATE` e segue as regras velhas. Também `test_character_info.php` (só no WAMP).

### 2026-12-09 — rodada 5 (correções)

| # | Situação |
|---|---|
| A13, A14 | **Removidos**: os 7 PHP da raiz (repo e WAMP) e, só no WAMP, `test_character_info.php`, `api/inventory/refine_item.php` e `api/inventory/get_refinement_config.php` |
| A15 (Alta) exposição pelo Apache | **Corrigido**: listagem de diretório ligada (`config/` e `scripts/` listados) e download direto de `scripts/*.sql` (schema), `composer.lock`, `vendor/`, backups JSON da galeria. Novo `www/umbra_api/.htaccess` (`Options -Indexes`, nega `*.sql/md/lock/example/bak/log/...`, `composer.*`, pastas `config/helpers/includes/vendor` e `backups/`), `config/.htaccess` (`Require all denied`, reforço) e `assets/.htaccess` (sem PHP na pasta de uploads). Testado no WAMP: 403 nos bloqueios; site, `scripts/*.js`, `gallery.json` e API normais. Produção (Debian) exige `AllowOverride All`: documentado em `GUIA_PROXMOX_DEPLOY.md` (com `UMBRA_ENV`/`UMBRA_CORS_ORIGINS` e `curl` de conferência) |
| A16 (Média) path traversal na galeria | **Corrigido**: `manage_site_image.php` (delete) e `delete_entry.php` montavam o caminho do `unlink()` com `filename`/`subcategory` do body (`../../../config/database.php`), e `add_entry.php` aceitava `../`. Agora `isSafeImageFilename()` (nome simples + extensão de imagem) nas três rotas, regex na subcategoria e `deleteSiteImageFile()` com `realpath` dentro de `assets/images`. Exigia token admin (super/content) |

**Conferido sem achado:** `register.php` tem limite por IP (`rate_limit_helper`); JWT do PHP sem chave padrão (falha se vazio); zone recusa subir em produção sem `auth.jwt_secret` de 32+ caracteres; upload da galeria valida MIME (`finfo`) + extensão e sanitiza o nome.

**Em aberto (design, aceito por ora):** ~90 m de alcance extra no vendedor (a correção total é a compra pela zone). Páginas HTML de teste estáticas na raiz e em `admin/` (`test_*.html`, `debug_storage*.html`) não executam nada no servidor, mas podem sair antes do deploy.

### 2026-12-09 — rodada 6 (servidor do jogo: WS da zone e admin TCP)

Fora do PHP, registrado aqui para manter o histórico das rodadas num lugar só.

| # | Sev. | Onde | Situação |
|---|---|---|---|
| Z1 | Crítica | `PlayerVitalsNotify` (86) | **Corrigido**: o `maxHealth`/`maxMana` do pacote entrava no cache do combate (`patchCachedMaxVitals`): regen/poção/respawn enchiam até o valor do cliente (god mode). Sem vínculo, valia o `playerId` do pacote (vida máx. de outro jogador = 1). Agora: só o personagem vinculado (`verifiedPlayerForClient`), máximo do pacote ignorado (o reload de stats do banco é a fonte), party/AOI recebem o máximo da zone, reload com throttle de 1 s (ia ao MySQL a cada pacote) |
| Z1 | Crítica | `SkillCastNotify` (96), `BasicAttackNotify` | **Corrigido**: sem vínculo, o `sourcePlayerId` do pacote valia (atacar/lançar skill como outro jogador). Agora descarta |
| Z2 | Média | buff (`BuffAppliedNotify`), consumível (`ConsumableEffectNotify`), loja pessoal (fechar), respawn, whisper, `PartyStatsRefresh`, convite de party/troca/amizade (`socialSenderUnlocked`), `TradeStartedNotify` | **Corrigido**: mesmo padrão (ID do pacote sem vínculo = ação/aviso em nome de outro). `TradeStartedNotify` só de quem é parte da troca. Quatro desses liam `clientIdToPlayerId_` sem `mu_` (corrida de dados) |
| Z3 | Média | `GuildInviteReceived`, `GuildStateRefresh`, `GuildMemberUpdated/Kicked`, loja pessoal (abrir/fechar) | **Corrigido**: viravam broadcast para a zone inteira a cada pacote (amplificação a 300 msg/s; o 2º e 3º aceitavam sem vínculo; o refresh ainda limpava o cache da guilda). Agora vínculo + 1 aviso a cada 250 ms por conexão (`allowClientBroadcastUnlocked`); convite de guilda usa o remetente da conexão; repasse cru cortado em 9 bytes |
| Z4 | Alta | MoveUpdate | **Corrigido**: (a) NaN/Inf/coordenada fora do mundo passavam em todas as comparações; (b) speed hack: a checagem de velocidade usa o `tsMs` do cliente e é pulada quando ele salta > 500 ms ou volta (`tsMs+501` a 30 Hz = `maxTeleportDist` por pacote). Agora orçamento de distância horizontal pelo relógio do servidor (`moveBudget_`, rajada 1,5 s, folga 1,2), com correção autoritativa (123) após 30 recusas; zera em snap/teleporte do servidor. Ponto alvo de skill NaN também descartado |
| Z5 | Baixa | admin TCP (`AdminServer`) | **Corrigido**: nonce do handshake escolhido pelo cliente sem memória de uso = replay de um handshake capturado. Agora nonce de 16–128 chars, recusado se repetido (24 h). Bind padrão já é `127.0.0.1` |

**Conferido sem achado:** limites do WebSocket (frame 64 KB, 300 msg/s, 8 conexões/IP, timeouts); só o 109 antes da auth; dono do MoveUpdate via `belongsOkByCid_`; loot, quest, consumível, companheiro, instância, duelo, canais e stance já resolvem o player pela conexão; chat via `handleChatMessageUnlocked` exige vínculo; zone recusa produção sem `jwt_secret` forte.

**Em aberto:** `ConsumableEffectNotify` ainda aceita `targetPlayerId` do cliente (só texto flutuante, cosmético). `onPlayerEquipmentOrStatsChanged` faz MySQL no tick (agora com throttle; o ideal é ir para a fila).

### 2026-12-09 — rodada 7 (Auth/Gateway TCP + WBPs pendentes)

| # | Sev. | Onde | Situação |
|---|---|---|---|
| G1 | Alta | `AuthServer` (porta 8080) | **Corrigido**: escutava em 0.0.0.0 sem autenticação e aceitava `register`/`login` direto (contornava validação e limite do PHP). Limite de tentativas só por conta e **sem janela** (`loginAttemptWindowSeconds` não era usado): 5 senhas erradas travavam qualquer conta para sempre. Monolito subia com `default_secret_change_me` sem config. Agora: `auth.bind_host` (padrão `127.0.0.1`; o Gateway conecta em localhost), `register`/`login` por TCP desligados (`auth.tcp_account_actions`, padrão false; nenhum cliente usa), janela de 300 s com limpeza do mapa, e `environment=production` recusa subir com segredo < 32 chars ou com marcador de exemplo/padrão (`isStrongJwtSecret`) |
| G2 | Média | `SocketServer` (Gateway 9000, Auth, Admin) | **Corrigido**: uma thread por conexão e o limite global só contava depois que a thread registrava o cliente: um IP abria milhares de conexões/threads. Agora limite por IP contado no accept (padrão 16, `setMaxConnectionsPerIp`), devolvido em qualquer saída da thread (RAII); falha ao criar thread recusa a conexão em vez de derrubar o loop de accept |

**Conferido sem achado:** o Gateway só repassa `validate_token`/`authenticate` (token) ao Auth, mais `get_server_info` e `ping`; o World não abre socket; o `AuthClient` resolve `localhost` para 127.0.0.1 (compatível com o bind novo).

**Atenção (P0-C):** os segredos JWT de `config/server.json` e `config/server.proxmox.json` não passam na regra de produção (fracos). Hoje não bloqueia (environment = development/proxmox), mas precisam ser trocados antes de `production`.

**Teste:** `ThreadCpuTimeTest.BusyLoopConsumesCpuSleepDoesNot` falha com a máquina carregada (editor + 2 zones): mede CPU de thread ocupada (62–93 ms contra 100). Sem relação com o código; os testes do `SocketServer`/WebSocket passam.

**WBPs feitos via MCP:** `BTN_CharacterList` (`WBP_GameMenu`, antes de "Sair da conta"), `TXT_ChannelLabel` (`WBP_Minimap`, no `HB_Title`, Collapsed), `Text_FriendChannel` (`WBP_FriendSlot`, entre nome e status) e `TXT_LeaveCountdown` (`WBP_PlayerHUD`, centro a 35% da altura, Collapsed, sombra). Os 4 compilados e salvos sem erro.

### 2026-12-09 — rodada 8 (zone: loot, quest, consumível, companheiro)

| # | Sev. | Onde | Situação |
|---|---|---|---|
| L1 | Crítica | `LootService` (113/114 + auto-loot do pet) | **Corrigido**: cada caminho copiava o corpo, entregava fora do lock e regravava a cópia no fim. O pet (thread própria) e o LMB/TakeAll (tick) pegavam o mesmo slot ao mesmo tempo = **item/ouro em dobro**; a regravação ainda podia "ressuscitar" slots. Agora `takeSlot` reserva o slot no mapa vivo sob `mu_` antes de entregar (devolve se a bolsa estiver cheia) e `refreshCorpseState` relê o estado vivo; só quem fecha grava `closed` |
| L2 | Média | `LootService::tick` | **Corrigido**: corpos fechados nunca saíam de `corpses_` (memória crescia a cada kill). Agora são removidos 60 s depois do vencimento |
| L3 | Baixa | 113/114 | **Corrigido**: coleta vai ao MySQL no tick, sem limite por conexão. Agora 80 ms |
| Q1 | Média | `QuestStateChanged`/`QuestInteract` (131/132) | **Corrigido**: sem limite, um client enchia a fila do worker (4096, descarta o excedente: progresso de todos se perdia), e cada 131 recarregava o cache do banco na hora. Agora 150 ms por conexão e recarga preguiçosa |
| Q2 | Média | `use_item_at` sem consumo (132) | **Corrigido**: cada pacote avançava 1 ("usar N vezes" fechava na hora por spam). Agora 1 s entre usos do mesmo objetivo |
| Q3 | Média | `use_item_at` com consumo | **Corrigido**: DELETE/UPDATE sem conferir linhas afetadas: corrida com venda/troca pelo PHP dava progresso sem consumir. Agora `executePreparedUpdate` com 1 linha exigida (e item não equipado nem no leilão) |
| C1 | Média | `ConsumableService::useItem` (127) | **Corrigido**: mesmo problema do Q3 (efeito de poção sem gastar o item). Mesmo padrão de correção |
| C2 | Baixa | `ConsumableEffectNotify` (99) | **Corrigido** (pendência da rodada 6): alvo só o próprio ou membro da party; 250 ms por conexão |
| C3 | Baixa | 127/129 | **Corrigido**: fila global de 512 do `ConsumableService` sem limite por conexão (um client bloqueava as poções dos outros). Agora 100 ms |
| P1 | Baixa | `CompanionRequest` (124) | **Corrigido**: invocar/recolher vai ao MySQL no tick sem limite. Agora 500 ms por conexão |

**Conferido sem achado:** loot só para o `killerPlayerId` e corpo aberto; quest e área usam a posição do servidor; consumível com cooldown por subtipo no worker, posse por `player_id`, morto não usa; companheiro confere posse, validade e nível no banco, settings com `player_id` no WHERE; o vínculo `clientIdToPlayerId_` só é gravado depois do portão de posse com auth de sessão (MoveUpdate exige `belongsOkByCid_`).

**Em aberto:** coleta sem checar distância ao corpo (só o matador coleta; baixo); companheiro com `expires_at` vencido continua ativo até recolher/relogar; loot/companheiro ainda fazem MySQL no tick (com limite; o ideal é ir para worker).

### 2026-12-09 — rodada 9 (pendências da 8 + duelo, instância, dungeon, boss)

| # | Sev. | Onde | Situação |
|---|---|---|---|
| L3 | Média | Loot 113/114 | **Corrigido** (pendência): a coleta (MySQL) saiu do tick e vai para o worker do loot (o mesmo do pet, fila única = sem corrida entre os dois; pedidos do jogador passam na frente). Fila limitada em 4096 |
| L4 | Baixa | Loot 113/114 | **Corrigido** (pendência): coleta exige o jogador a até `max(raio de partilha, 3000)` uu do corpo (XY) |
| P2 | Baixa | `CompanionService` | **Corrigido** (pendência): worker próprio para o 124 (invocar/recolher iam ao MySQL no tick); validade (`expires_at`) guardada na invocação e varrida a cada 5 s: pet/elemental vencido é recolhido (e o pet para de coletar na hora). `ZoneServer::stop` para o worker antes do `ConsumableService` (hooks do elemental) |
| Z6 | Baixa | 86 / `PartyStatsRefresh` | **Corrigido** (pendência da rodada 6): `onPlayerEquipmentOrStatsChanged` e o 87 de correção saíram do tick para o combat worker (`enqueueStatsReload`, máx. 1/s por conexão) |
| D1 | Média | Duelo, `duel_restore_on_end` | **Corrigido**: o fim do duelo enchia HP e mana. Desafiar um amigo e desistir na contagem = cura e mana completas de graça (fora de combate ou no meio de um chefe). Agora volta só até o HP/MP do aceite (foto do cache do combate) |
| D2 | Baixa | `DuelRequest` (50) | **Corrigido**: desafiar/cancelar em laço = spam de popup no alvo. Agora 1 pedido a cada 2 s por conexão |
| I1 | Baixa | `InstanceEnterRequest`/`InstanceLeaveRequest` (134/136) | **Corrigido**: abrir sala consulta nível e lockout no MySQL, no tick, sem limite. Agora 250 ms por conexão |
| Doc | — | `GUIA_PROXMOX_DEPLOY.md` | Bloqueio das páginas HTML de teste (`test_*.html`, `debug_*.html`) no `apache2.conf` de produção (pendência da rodada 5; no WAMP continuam). Corrigido o `\n` dos `curl -w` (tinha virado quebra de linha real) |

**Conferido sem achado:** duelo valida camada (só mundo aberto), distância, ocupado e morto no pedido e de novo no aceite; só quem recebeu o desafio aceita; histórico (`duel_results`) só com inteiros. Instância: portal da mesma camada e no raio, nível mínimo, grupo obrigatório, cópia do grupo cheia/concluída, dificuldade só de quem abriu e sala nova. Dungeon: conclusão contada pelo servidor (morte de NPC por papel), recompensa e lockout no worker serial (sem corrida), itens no correio se a bolsa estiver cheia. Boss: não recebe nada do cliente. `apply_vitals.php` já só aceita dano no próprio personagem.

**Em aberto (design):** lockout de dungeon é por personagem (alts recebem de novo; a trava de loot de chefe, C08, é por conta). Quem entra na cópia do grupo pouco antes do fim recebe a recompensa inteira. Vitória combinada em duelo infla o `duel_results` (importa quando existir ranking de arena). Vendedor com ~90 m de folga (correção total = compra pela zone).

### 2026-12-09 — rodada 10 (autoridade do combate, chat, decoders)

| # | Sev. | Onde | Situação |
|---|---|---|---|
| K1 | **Crítica** | `CombatCoreEngine::processSkillCast` (96) | **Corrigido**: não conferia se a skill foi aprendida. `loadSkillRank` devolvia rank 1 sem linha em `player_skills`, então qualquer cliente lançava qualquer `skillId` (de outra classe, de NPC, de chefe, de GM). Agora rank 0 = não aprendida, recusa com 105 ("Habilidade não aprendida"); cache negativo de 3 s (quem acabou de aprender pelo PHP não espera os 30 s). Banco dev: 101 slots de barra com skill, 0 sem `player_skills` |
| K2 | Média | Ataque básico | **Corrigido**: `cooldown_ms = 0` no cadastro da classe liberava ataque ilimitado (um pacote por frame). Piso de 250 ms no servidor |
| H1 | Média | Chat (66–73) e whisper | **Corrigido**: caracteres de controle passavam; com `\n` dava para forjar uma linha inteira no chat dos outros ("[Global] GM: ..."). Agora viram espaço (`sanitizeChatText`) |
| H2 | Média | Whisper (21) | **Corrigido**: fora de todas as regras do chat (sem limite de tamanho, UTF-8 nem frequência) e o texto inteiro ia para o log em info. Agora mesma validação do chat (`validateChatTextUnlocked`), sem whisper para si mesmo, log só com tamanho em debug |

**Conferido sem achado:** cooldown, mana, CC (stun/silence), cast em curso e alcance das skills no servidor; ponto de skill em área limitado pelo alcance; cooldowns viajam na troca de canal (C07, `player_runtime_state`); ataque básico com alcance, stun e cooldown no servidor; chat do UE em `UTextBlock` simples (sem RichText = sem injeção de tag). **Fuzz** dos 41 decoders de entrada da zone (`MovementProtocol.hpp`) com "cerca elétrica" (cada alocação colada numa página `PAGE_NOACCESS`): todos os tamanhos de 0 a 80 bytes e 100 mil frames aleatórios com campos de tamanho gigantes, sem nenhuma leitura fora do buffer (o ASan do MSVC não subiu: sem memória virtual com o editor aberto).

**Em aberto (feature, não bug):** não existe mute/silenciar de GM no chat nem bloqueio de whisper de quem o jogador bloqueou (a lista de bloqueio só vale no PHP social). Para moderação online, vale uma feature própria (Manager → admin TCP → zone).

### 2026-12-09 — rodada 11 (ban, identidade, respawn, visual de equipamento)

| # | Sev. | Onde | Situação |
|---|---|---|---|
| B1 | **Alta** | Ban (`ban_account.php`, 109 da zone, Manager) | **Corrigido**: o ban só gravava `banned = 1`. O jogador seguia na zone até desconectar e reconectava com o token antigo (o 109 só conferia `session_version`, não `banned`) por até 1 h. Agora: o ban incrementa `session_version` (token morto no PHP e na zone), o 109 recusa conta banida ("Conta banida."), comando admin novo `kick_account account_id=` e o Manager, ao banir, manda o kick para todas as zones autenticadas |
| N1 | Média | `PlayerInfoUpdate` (4) | **Corrigido**: nome, título, guilda, classe e aparência vinham do pacote e iam para a zone inteira (e o nome entra no chat/whisper): dava para virar "GM" ou usar o nome de outro jogador. Agora vêm do banco (`players` + `titles` + `guilds`, `MovementSessionAuth::loadPublicIdentity`); sem banco fica o do cliente. 1 por segundo por conexão (cada um vira broadcast) |
| N2 | Média | `PlayerEquipmentVisualUpdate` (117) | **Corrigido**: o `meshPath` do pacote vai para `StaticLoadObject` nos clientes por perto. Qualquer caminho passava: equipamento que não tem, ou um asset pesado (um mapa) que trava quem está perto. Agora só malhas presentes no `visual_meshes_json` (ou `skeletal_mesh_path` legado) dos itens equipados de verdade, refino limitado ao maior equipado, 200 ms por conexão |
| R1 | Média | Respawn (`ZoneCombatService::processRespawn`) | **Corrigido**: o `zone_id` vinha do cliente: renascer em qualquer spawn point de qualquer mapa (coordenadas de outro mapa aplicadas neste). Agora só os pontos do mapa da zone; se o mapa não tiver nenhum, só o `is_default` (com aviso no log), nunca a chave do cliente |

**Conferido sem achado:** `login.php` (limite por IP, usuário+IP e usuário; `password_verify` com hash fictício para tempo igual; ban e `session_version` no login); JWT do PHP só HS256, `exp` conferido, revogação por ban/sessão (A8) em toda requisição.

**Atenção (dado):** no banco dev o mapa 0 (canais 1 e 2) não tem linha em `spawn_points`; o único ponto é `zone_id = 1` (`Lvl_Tutorial_`, `is_default`). Continua funcionando pelo fallback, mas convém cadastrar o ponto do mapa 0 no Manager.

### 2026-12-09 — rodada 12 (distância de NPC, fila do combate, broadcasts)

| # | Sev. | Onde | Situação |
|---|---|---|---|
| A12 | Média | `helpers/npc_vendor_helper.php` (vendedor, quest accept/turn_in/offers) | **Corrigido**: a checagem de distância ao NPC usava a posição enviada pelo cliente (com tolerância de drift): dava para comprar/vender/entregar quest de longe. Agora o PHP pergunta a posição ao vivo à zone onde o personagem está (`helpers/zone_admin_client.php`, comando admin novo `player_position`, HMAC do canal admin, timeout 0,6 s, zone viva = `online`/`draining` com heartbeat < 15 s). Sem zone viva ou sem resposta: cai no caminho antigo |
| Q1 | **Alta** | Fila do combate (`kCombatQueueCap = 512`, descarta o mais antigo) | **Corrigido**: a fila é global. Um cliente com SkillCast (96), BasicAttack ou ForeignVitals (88) em rajada (o WS aceita 300 msg/s) enchia a fila e derrubava skills e ataques dos outros jogadores. Limite por conexão: 96 a cada 60 ms, ataque básico 100 ms, 88 250 ms (WorldOps continuam nunca descartados) |
| Q2 | Média | `PartyAcceptNotify`, `PartyMemberLeftNotify`, `PersonalShopListingSoldNotify`, `CombatStanceState` | **Corrigido**: viravam broadcast para a zone inteira sem limite (party aceitava conexão sem personagem vinculado e, com cache vazio, caía no broadcast). Agora party exige vínculo, os três primeiros passam por `allowClientBroadcastUnlocked` (250 ms) e a postura por 100 ms por conexão |

**Atenção (segredo):** durante esta rodada o valor de desenvolvimento de `admin.shared_secret` foi exibido por engano na conversa. Trocar junto com os segredos JWT antes de produção (o PHP lê o mesmo segredo, via `secrets.php`/`server.json` ou `UMBRA_ADMIN_SECRET`).

**Ajuste (A12, depois da rodada 12):** `umbra_zone_player_presence` (no lugar de `umbra_zone_live_player_position`) devolve `live`, `absent` ou `unknown`. `absent` (canais rodando e personagem sem presença, ou a zone viva diz que ele não está lá) recusa a ação de NPC com "Entre no mundo para falar com o NPC."; só `unknown` (sem canais, zone sem heartbeat ou sem resposta) usa a regra antiga.

### 2026-12-09 — rodada 13 (troca de canal, 109, pedidos sociais, buff remoto)

| # | Sev. | Onde | Situação |
|---|---|---|---|
| T1 | **Alta** | `SessionAuthNotify` (109) | **Corrigido**: aceito de novo numa conexão já autenticada. Cada 109 com token válido fazia 3 consultas MySQL no tick (300/s = zone travada para todos) e trocava a conta da conexão no meio da sessão (o personagem vinculado ficava; a checagem em lote de `session_version` passava a olhar a outra conta). Agora só vale com a conexão em `Pending` (o UE manda um por conexão) |
| S1 | Média | `PartyInvite` (10), `TradeRequest` (20), `TradeStartedNotify` (25), `FriendRequest` (30), respostas (12/22/32) | **Corrigido**: sem limite, cada pacote abria um popup no alvo (300/s) e gravava uma linha de log em info. Agora 1 a cada 500 ms por conexão, log depois do limite; respostas só em debug. Party 26/28: log movido para depois do limite |
| S2 | Média | `RespawnRequest` (90) | **Corrigido**: o cooldown de 5 s só era gravado quando o respawn dava certo; pedido recusado (vivo) ia ao MySQL no tick a cada pacote. Agora 1 tentativa por segundo por conexão |
| S3 | Média | `BuffAppliedNotify` (84) | **Corrigido**: o `iconPath` do pacote ia para `LoadObject<UTexture2D>` na party e em quem está perto (com o caminho de um mapa, o pacote inteiro carregava neles, mesma classe do N2) e o nome era texto livre; sem limite e com chaves ilimitadas (cada uma vira entrada na UI de quem recebe). Agora ícone e nome zerados (o cliente legítimo já manda vazios), chave só `[A-Za-z0-9_.:-]`, 100 ms por conexão e no máximo 16 chaves ativas por jogador |

**Conferido sem achado (troca de canal, Fase 1):** ticket de 30 s, uso único, guardado só como SHA-256, amarrado a conta, personagem, `session_version` e servidor de destino, e consumido numa transação com a passagem `released → destino` (C18); origem confere destino no diretório (mesmo mapa, vivo, online, mesmo build), combate, morte, instância, duelo, CC, conjuração, loja e troca antes de liberar; barreira de gravação do combate antes do ticket; anti combat-log segura a presença até a marca vencer; limite de 60 s entre trocas e 10 por hora; lotação rígida conferida de novo na chegada; 141/143/145 com limite por conexão; `detachPlayerForTransfer` congela a conexão e o hook de saída limpa companheiro, consumível, quest, instância e duelo. WS: 8 conexões por IP e a mesma conta derruba a conexão anterior.

### 2026-12-09 — rodada 14 (loja pessoal, camadas, regras do elemental)

| # | Sev. | Onde | Situação |
|---|---|---|---|
| P1 | **Alta** | `PersonalShopOpenNotify` (60) + `helpers/personal_shop_helper.php` | **Corrigido**: o nome da loja vinha sem limite (até 64 KB) e ia para a zone inteira, ficava guardado e era reenviado a cada um que entrava; 4 por segundo enchiam a fila de saída (1 MB) dos outros e derrubavam as conexões deles. Agora: controle vira espaço, UTF-8 válido, até 256 bytes (o PHP corta em 64 caracteres). No PHP, `sanitizePersonalShopName` também troca caracteres de controle por espaço (antes, quebra de linha passava para o nameplate) e UTF-8 inválido vira vazio |
| X1 | Média | `PartyShare.hpp` (EXP de NPC e crédito de quest na party) | **Corrigido**: a divisão só olhava a distância 2D. Um membro dentro de uma cópia de instância, nas mesmas coordenadas, levava EXP e crédito de quest de mortes no mundo aberto (e o contrário). Agora só a mesma camada (`instanceId`) |
| X2 | Média | AOI da zone (snapshot 10 Hz, movimento, chat local, buff, poção, vitals) | **Corrigido**: o grid é só por posição; só a primeira posição filtrava a camada. Quem estava numa instância recebia movimento, chat local e vitals do mundo aberto nas mesmas coordenadas (e o contrário). Agora todos os usos passam por `nearbyClientsSameLayerUnlocked` |

**Conferido sem achado:** regras do elemental (129): template tem que ser elemental, posse e validade no banco, número de regras pelo template, cada item conferido contra o consumível; nome/ícone do buff e chave do efeito de poção já limitados no decoder (64/128 bytes).

**Decidido depois (rodada 15):** membro morto da party não recebe mais parte da EXP nem crédito de quest (`PartyShare.hpp`, `isDead`).

### 2026-12-09 — rodada 15 (valores numéricos do cliente no PHP de economia)

| # | Sev. | Endpoint | Situação |
|---|---|---|---|
| E1 | **Crítica** | `inventory/remove_item.php` (usado pelo UE) | **Corrigido**: `quantity` sem validação. Com `-1000`, "atual - (-1000)" gravava atual + 1000: **duplicação de item** em qualquer pilha; fração era arredondada pelo MySQL. Agora inteiro estrito >= 1 (ausente = remover tudo) |
| E2 | **Crítica** | `inventory/split_item.php` | **Corrigido**: `split_amount` fracionário passava nas comparações e o MySQL arredondava as duas pilhas (10 dividido com 2.5 gravava 8 + 3 = 11, conferido no banco): duplicação. Agora inteiro estrito (ausente ou <= 0 = metade) |
| E3 | Média | `gold/deposit_gold.php`, `gold/withdraw_gold.php` | **Corrigido**: o teste "> 0" vinha antes do `(int)`. Float JSON gigante (ex.: 1.8446744073709550E19) passava e o cast dava a volta para negativo (-2048): depósito negativo = saque e vice-versa. Não virou ouro infinito só porque as colunas são `BIGINT UNSIGNED` (o MySQL recusa o resultado negativo). Agora inteiro estrito >= 1 |

Helper novo: `helpers/input_int_helper.php` (`umbra_strict_int`: int, string só de dígitos ou float inteiro até 1e15; o resto é null).

**Conferido sem achado:** `create_auction_listing`, `buy_from_vendor`, `sell_to_vendor`, `add_trade_item`, `set_trade_gold`, anexos de correio (`mailNormalizeAttachments`), anúncios da loja pessoal e `move_item` convertem antes de validar e limitam pelo que o jogador tem; `grant_experience` e `add_item` exigem admin do Manager.

**Baixa (não corrigido):** `skills/set_skillbar.php` compara `slot_index` sem converter (fração só arredonda o slot da própria barra).

### 2026-12-09 — rodada 16 (autoridade do cliente em endpoints legados, ambiente)

| # | Sev. | Endpoint | Situação |
|---|---|---|---|
| D1 | **Crítica** | `combat/dot_apply.php` | **Desativado (410)**: qualquer jogador gravava em `active_dots` um DoT em **qualquer** alvo, com dano por tick e duração do cliente (só conferia o dono da origem). A zone recarrega `active_dots` quando o jogador entra (login/troca de canal): o alvo morria a cada entrada, por semanas; HoT ilimitado em si mesmo. Nenhum cliente usa; DoT/HoT de jogador são da zone |
| D2 | Média | `combat/dot_remove.php` | **Desativado (410)**: apagava DoTs do próprio personagem (limpar debuff que valeria na próxima entrada). Não usado |
| D3 | Média | `combat/respawn.php` | **Desativado (410)**: `zone_id`/`spawn_key` do cliente gravavam posição e mapa de outro mapa (caso R1 da rodada 11 pelo PHP). Não usado; respawn é o opcode 90 da zone |
| H3 | **Alta** | `character/update_pvp_honor.php` | **Desativado (410)**: +1 PvP e +50 de honra por chamada, com qualquer `killed_player_id`, sem prova de morte. Só um `BlueprintCallable` antigo (`UpdatePvPHonor`) aponta para ele; hoje PvP só existe no duelo (zone). Honra volta com o PvP por facção feito na zone |
| Z1 | Média | `zone/upsert_exp_zone.php` | **Corrigido**: a liberação "requisição local fora de produção" dependia de `UMBRA_ENVIRONMENT`, que nenhum deploy define: ficava ligada em produção (e atrás de proxy toda requisição é local). Agora exige `umbra_environment() === 'development'` (UMBRA_ENV ou `environment` do server.json; sem nada = production) |

Varredura: todos os endpoints de jogador que escrevem no banco e que o UE não usa (sobrou `mail/mark_read.php`, amarrado ao destinatário, e `storage/sync_storage.php`, só arruma a tabela de apoio do próprio personagem).

**Conferido sem achado:** `distribute_stat_points` (converte antes, recusa negativo; pedidos paralelos gravam a mesma leitura, sem ganho); `skills/use_skill.php` só grava cooldown e contador (não aplica dano nem gasta recurso).

**Nota:** o teste com curl do `upsert_exp_zone` em dev criou uma zona de EXP "x" (mapa 0, desativada); removida em seguida.

### 2026-12-09 — rodada 17 (textos de jogador vistos pelos outros, nomes reservados)

| # | Sev. | Endpoint | Situação |
|---|---|---|---|
| T1 | Média | `character/create_character.php` | **Corrigido**: nada impedia nomes que se passam por equipe ("GM_Suporte", "Admin", "Sistema"), usados para pedir senha por whisper. Agora `umbra_is_reserved_name` (palavras gm/admin/mod/staff/dev/sistema/suporte/oficial/umbra... e prefixos administra/moderador/suporte/sistema/gamemaster...) |
| T2 | Média | `social/create_guild.php` | **Corrigido**: nome e descrição aceitavam qualquer caractere (quebra de linha, invisíveis, inversão de direção U+202E, UTF-8 inválido); o nome vai para o nameplate dos outros. Descrição sem limite (coluna TEXT). Agora `umbra_clean_display_text` (nome 50, descrição 500 multilinha), tag `[A-Z0-9]{2,5}` e nome/tag reservados recusados |
| T3 | Baixa | `helpers/mail_helper.php` (`mailInsertMessage`, todo correio) | **Corrigido**: assunto e corpo só eram cortados no tamanho. Agora mesma limpeza (assunto numa linha; corpo com no máximo 2 quebras seguidas) |

Helper novo: `helpers/display_text_helper.php`. Banco dev conferido: nenhuma guilda, tag ou personagem existente fica fora das regras novas.

**Conferido sem achado:** `register.php` (usuário `[A-Za-z0-9_]{3,20}`, e-mail validado, senha 6–72 bytes, limite por IP); nome de personagem já restrito a `[A-Za-z0-9_]{3,20}`; nomes de personagem, guilda, tag, usuário e e-mail com índice único e comparação sem diferenciar maiúsculas.

### 2026-12-09 — rodada 18 (porta do Manager: login admin, papéis)

| # | Sev. | Onde | Situação |
|---|---|---|---|
| M1 | **Alta** | `admin/verify_admin_login.php` | **Corrigido**: usa as mesmas credenciais da conta de jogo (`isadmin = 1`), mas sem o limite de tentativas do `login.php`: senha de admin testável à vontade. E usuário inexistente respondia sem bcrypt (descobrir nomes de admin pelo tempo). Agora o mesmo `umbra_auth_rate_limit_wait('login', ...)` (falhas contam junto com o login do jogo), registro de tentativa, hash fictício e recusa de usuário/senha que não sejam texto |
| M2 | Baixa | `admin/verify_admin_login.php` | **Corrigido**: papel nulo/inválido virava `super` na resposta do login, enquanto o servidor (`verifyAdminFromJWT`, que relê o banco a cada requisição) tratava como `content`. Agora `content` nos dois |
| M3 | Média | `admin/set_player_inventory_tabs.php` | **Corrigido**: fora do mapa de papéis = `content` podia conceder abas extras de inventário a jogadores. Agora `super` (como `add_item`) |
| M4 | Baixa | `helpers/jwt_helper.php` (`verifyAdminFromJWT`) | **Corrigido**: mensagem da exceção ia para o cliente |

**Conferido sem achado:** o token do Manager (`scope = umbra_manager`) só é emitido pelo `verify_admin_login.php`; `verifyAdminFromJWT` relê `banned`, `isadmin` e `admin_role` no banco a cada requisição (rebaixar ou banir um admin vale na hora, sem esperar as 12 h do token); `update_game_server` exige super/ops e não altera host nem porta; `admin/test_api.php` só responde "API funcionando". Banco dev: 1 admin, papel `super`.

**Nota:** o teste do login criou 1 linha em `auth_attempts` (usuário fictício `zz_teste_rl`), apagada em seguida.

### 2026-12-09 — rodada 19 (quests: itens de aceite, aceite e entrega em paralelo)

Escopo: `helpers/quest_helper.php` (aceite, abandono, entrega, escolha de recompensa).

| # | Sev. | Achado | Correção |
|---|---|---|---|
| Q1 | Crítica | Aceitar → tirar da bolsa os itens de aceite (leilão, vendedor, correio) → abandonar (a devolução só removia o que estava na bolsa) → aceitar de novo = itens infinitos | Tabela `quest_accept_grant_log` (`scripts/create_quest_accept_grant_log.sql`, com preenchimento inicial das quests ativas). O aceite só dá os itens com `INSERT IGNORE` = 1 linha; o abandono só apaga o registro se devolveu tudo; a entrega apaga (repetíveis). Sem a tabela, abandonar exige devolver tudo |
| Q2 | Alta | Dois aceites em paralelo: sem trava e sem índice único em `player_quests` (repetíveis guardam histórico), duas linhas e itens dobrados | `umbra_lock_players` + nova checagem de active/ready dentro da transação |
| Q3 | Alta | Entrega/escolha em paralelo: status conferido fora da transação e o UPDATE final sem `status='ready'` = recompensa dobrada | Trava + reivindicação primeiro (`UPDATE ... WHERE status='ready'`, exige 1 linha), depois remove itens e aplica recompensas |
| Q4 | Média | `catch` devolvia `$e->getMessage()` (erro do banco) ao cliente | Só `RuntimeException` que não seja `PDOException`; senão mensagem genérica (aceite, abandono, entrega, escolha) |

### 2026-12-09 — rodada 20 (troca entre jogadores, craft, refino)

| # | Sev. | Endpoint | Achado | Correção |
|---|---|---|---|---|
| T1 | Crítica | `social/add_trade_item`, `remove_trade_item`, `set_trade_gold` | Mudar a oferta não desmarcava o "pronto": o parceiro confirmava, quem oferecia tirava o ouro ou o item e confirmava, e a troca fechava | Toda mudança na oferta zera o pronto dos dois (`umbraTradeResetReady`); sessão travada com `FOR UPDATE` depois dos dois personagens (`umbraTradeLockSession`, mesma ordem do `set_trade_ready`, sem deadlock) |
| T2 | Alta | `social/set_trade_ready` (`executeTrade`) | A pilha mudava de dono com a quantidade e os atributos do momento da conclusão: dividir, usar no craft, refinar ou tirar encantos depois do pronto do parceiro passava. A quantidade parcial pedida pelo cliente também era ignorada (a pilha inteira ia) | `add_trade_item` oferece sempre a pilha inteira e grava `item_snapshot` (SHA-256: modelo, quantidade, refino, encantos, propriedades; `scripts/add_trade_items_snapshot.sql`). Na conclusão, quantidade ou retrato diferente cancela com 409 |
| R1 | Média | `refinement/refine_item` | Material anunciado no leilão era consumido (o anúncio ficava apontando para item apagado); material equipado ou travado também; item anunciado podia ser refinado; item = material | Recusados; ids convertidos para inteiro; `mt_rand` → `random_int` |
| C1 | Baixa | `crafting/craft` + `craftRemoveItemsByTemplate` | Ingrediente travado (`is_locked`) era consumido, inclusive na busca por modelo | Travado fica fora da contagem e do consumo; slot vinculado travado é recusado |
| C2 | Baixa | `crafting/craft`, `crafting/learn_recipe` | Posse do personagem só era conferida se o token tivesse `account_id` | Sem `account_id` = 401 |

**Conferido sem achado:** o craft roda numa transação com `umbra_lock_players`; ingrediente vinculado a outro slot, ou o mesmo item em dois slots, falha no consumo e desfaz tudo; o débito de ouro é condicional; `craft_count` fica entre 1 e 99; o resultado só entra se houver espaço. `accept_trade_request` e `cancel_trade` buscam o `account_id` no banco quando falta no token, então não têm o problema do C2.

**Nota:** a migration rodou no banco dev (0 trocas ativas no momento).

### 2026-12-09 — rodada 21 (correio de jogador, loja pessoal, vendedor NPC, leilão)

| # | Sev. | Endpoint | Achado | Correção |
|---|---|---|---|---|
| M1 | Crítica | `mail/send_mail` (`mailDebitSenderInventory`, caminho por modelo) | `bonus_stats_json`/`enchantments_json` do cliente ficavam no anexo quando o item de origem não tinha (item comum enviado com atributos forjados); várias pilhas viravam um anexo com os encantos da última | **Anexos entre jogadores desativados** (o UE não envia anexos; `SendMail` só manda destinatário, assunto e texto). Correio do sistema/Manager mantém anexos |
| M2 | Média | `mail/send_mail` | Sem checagem de `tradeable` (item preso ao personagem saía pelo correio); caminho por modelo ignorava a trava; item sem encanto ganhava sorteio novo na entrega (reroll grátis a cada envio) | Idem M1. Para religar: só por `inventory_id`, com `tradeable`, trava e sem sorteio na entrega |
| S1 | Alta | `shop/purchase_listing` | O item anunciado fica na bolsa do vendedor; dividir, usar no craft ou tirar encantos depois de anunciar passava e o comprador recebia menos do que viu | `item_snapshot` gravado na abertura (`scripts/add_personal_shop_listings_snapshot.sql`), conferido na compra (409 se mudou); compra recusa item em leilão |
| S2 | Média | `shop/open_personal_shop` | Sem checagem de `tradeable` (troca, leilão e vendedor barravam) | Recusado |
| V1 | Alta | `npc_vendor/sell_to_vendor` | Preço de venda (`value × sell_rate`) podia passar do preço de compra no vendedor: comprar e revender = ouro infinito. No banco dev: 3 itens ativos nessa situação e 1 vendido por 0 | Venda limitada ao menor preço de compra ativo do item (`npcVendorMinBuyPrice`); vendido por 0 = sem valor de venda |

**Conferido sem achado:** leilão (o item sai da bolsa para slot negativo com `auction_listing_id`, criação barra item na loja pessoal, travado e não negociável; compra e cancelamento com `FOR UPDATE`); `buy_from_vendor` (estoque, limite por transação e ouro com trava); preço do anúncio da loja não muda (reabrir cria loja e anúncios novos).

**Nota:** migration rodada no banco dev (1 loja aberta sem retrato: a compra só confere anúncios com retrato).

### 2026-12-09 — rodada 22 (armazém compartilhado, encantos, skills, juntar pilhas)

| # | Sev. | Endpoint | Achado | Correção |
|---|---|---|---|---|
| ST1 | Alta | `storage/move_from_storage` | Bastava existir a linha em `player_storage` (amarrada à conta). Linha antiga, de item que já saiu do armazém, puxava para este personagem um item da bolsa, equipado (zerando `is_equipped`) ou anunciado de outro personagem da conta | Exige o item de fato no armazém (slot 1000–1099), não equipado e fora do leilão; item de outro personagem: trava os dois e confere de novo com `FOR UPDATE` |
| ST2 | Média | `storage/move_to_storage` (troca de posição) | Origem podia ser item anunciado (slot negativo) e o item trocado ia para esse slot; o item que vinha do armazém para a bolsa ficava com o dono antigo, numa posição conferida na bolsa de outro, e a linha de `player_storage` ficava com a posição da bolsa (gerando a linha antiga do ST1) | Origem só da bolsa ou do armazém e fora do leilão; destino conferido em `player_inventory`; o item que vai para a bolsa passa a ser deste personagem antes de ocupar a posição e sai de `player_storage` |
| ST3 | Média | `storage/store_all` | Os slots ocupados só contavam os deste personagem: "guardar tudo" punha itens em cima dos de outro personagem da conta (um escondia o outro) | Slots ocupados de toda a conta |
| ST4 | Baixa | `inventory/move_item` (armazém → bolsa) | Item de outro personagem da conta ia para a bolsa do dono antigo | Passa a ser deste personagem (UPDATE condicional ao dono e ao slot; trava os dois) |

**Conferido sem achado:** `enchant_apply`/`enchant_remove` (transação + trava, cristal/extrator só da bolsa e fora do leilão, conferência do subtipo); `learn_skill`/`upgrade_skill`/`reset_skill_points` (trava, pontos com `FOR UPDATE`, classe, nível, pré-requisito, ouro do reset conferido); `stack_item` (mesmo dono, fora do leilão, mesmo modelo, limite da pilha); `companion/get_player_companions` (só leitura do próprio personagem).

**Nota:** banco dev sem linhas antigas em `player_storage` nem slots do armazém repetidos na conta.

### 2026-12-09 — rodada 23 (guilda: cargos, missões, XP; exclusão de personagem; presença)

| # | Sev. | Endpoint | Achado | Correção |
|---|---|---|---|---|
| D1 | Média | `character/delete_character` | Apagava personagem carregado numa zone viva (a zone seguia jogando e gravando um personagem inexistente) ou em troca de canal; sem transação | Transação com a linha travada; recusa em troca de canal (`umbra_assert_not_transferring`) e com zone viva (`current_server_id` + heartbeat de 15 s) |
| D2 | Média | `character/delete_character` | Dono/mestre de guilda apagado deixava a guilda com `owner_player_id`/`guild_leader_id` NULL (chave estrangeira `SET NULL`): ninguém transferia nem dissolvia | Recusa até transferir a liderança ou dissolver; `member_count` ajustado quando era só membro |
| D3 | Média | `character/delete_character` | Itens que o personagem guardou no armazém compartilhado iam junto na cascata (a conta perdia) | Passam para outro personagem da conta (o de menor id), com as linhas de `player_storage` |
| G1 | Média | `social/kick_guild_member`, `set_guild_member_rank` | Oficial (cargo 3) expulsava, rebaixava ou promovia ao próprio cargo outro oficial | `guild_outranks`: oficial só age em cargo menor e só promove até abaixo do seu; dono e mestre agem sobre todos |

**Conferido sem achado:** `add_guild_xp` (só admin, com auditoria); `claim_guild_mission_reward` (`gmClaim`: guilda atual, missão concluída, contribuição mínima, `reward_claimed` com `FOR UPDATE`); `gmCreditEvent` só para craft/refino vindos do PHP; `transfer_guild_master` só pelo dono e para membro; `leave_guild` (dono não sai, mestre passa ao próximo); `report_online`/`report_offline` (só o próprio personagem, só a lista de amigos).

**Nota:** banco dev sem guilda sem dono/mestre e sem oficiais além de dono/mestre. `delete_character` usa o `api/common/jwt_helper.php` (com checagem de sessão), não o `helpers/jwt_helper.php`.

### 2026-12-09 — rodada 24 (inventário: usar, equipar, organizar; grupo; amigos; denúncia)

| # | Sev. | Endpoint | Achado | Correção |
|---|---|---|---|---|
| PT1 | Média | `social/accept_party_invite` | Sem trava: aceites em paralelo passavam do limite de 6; o convite valia mesmo depois de quem convidou sair do grupo; convite sem grupo criava outro grupo com quem convidou de líder mesmo ele já estando em um (dois grupos; `party_members` não tem índice único por jogador, e a zone usa `LIMIT 1`) | Trava os dois personagens e o grupo; convite de grupo que quem convidou deixou = 409; convite sem grupo usa o grupo atual de quem convidou |
| T3 | Média | `social/set_trade_ready` | Item equipado depois de entrar na troca mudava de dono (a zone seguia somando os atributos dele para quem ofereceu) | Conclusão recusada com item equipado |
| U1 | Baixa | `inventory/use_item` (selo de companheiro) | Quantidade lida antes da trava e gravada como valor fixo: dividir a pilha em paralelo devolvia um selo | Relê com `FOR UPDATE` e desconta `quantity - 1` |
| R1 | Baixa | `social/report_player` | Sem limite de tamanho (até 64 KB) nem de frequência; `reason` não-string dava erro 500 | `umbra_clean_display_text` (1000 caracteres); 10 por hora e 1 por dia contra o mesmo jogador (429) |

**Conferido sem achado:** `add_item` e `grant_experience` (só admin `super`); `equip_item` (trava, dono, fora do leilão e do armazém, nível e classe); `remove_items` (trava, `FOR UPDATE`, travado/equipado/leilão recusados); `set_item_lock` (só o dono, bolsa); `sort_inventory` (não mexe em item travado, na loja aberta nem na troca ativa); `accept_friend_request` (só o destinatário, `pending` condicional).

**Nota:** banco dev sem jogador em dois grupos nem grupo com mais de 6.

### 2026-12-09 — rodada 25 (seleção de personagem, leituras de dados, canais, páginas de teste)

| # | Sev. | Endpoint | Achado | Correção |
|---|---|---|---|---|
| I1 | Média | `character/get_public_info` (inspeção de outro jogador) | Devolvia o pacote do próprio personagem: `account_id` (liga os personagens da mesma conta), `pos_x/y/z` e `current_zone` ao vivo (rastrear qualquer jogador; pesa com o PvP por facção), `created_at` e `last_played_at` | Campos retirados quando o alvo não é o próprio personagem (o UE não lê esses campos no `ParseCharacterInfoFromCharacterObject`) |
| W1 | Baixa | páginas `test_*`, `debug_*`, `sync_storage.html` (raiz, `admin/`, `api/**`) | Ferramentas de teste servidas pelo Apache (iriam para produção) | `.htaccess` nega `test_*`, `debug_*` e `sync_storage.html` em qualquer pasta (403). Arquivos seguem no repo |

**Conferido sem achado:** `select_character` (dono pela conta do token; o `api/common/jwt_helper.php` confere ban e `session_version`; o token novo mantém a versão da sessão); leituras com `player_id` do corpo (`get_character_info`, `get_active_buffs`, `get_player_companions`) conferem a conta; `get_storage`/`get_gold` pela conta do token; `list_channels` (personagem da conta, só `public_url`, sem host/porta internos); `list_world_channels` (só número e carga); `get_friend_list` (canal só dos amigos); `test_inventory.php` escapa o token; `update_position.php` segue desativado (rodada 2).

**Nota:** `admin/TESTE_CLASSES_DEBUG.html` existe só no WAMP (fora do repo) e segue servido (o nome não casa com o filtro); pode ser apagado.

### 2026-12-09 — rodada 26 (zone C++: movimento, alcance, saída de canal, desconexão em combate)

| # | Sev. | Área | Achado | Situação |
|---|---|---|---|---|
| Z1 | Alta | `MovementServer` (limpeza da desconexão) + `ChannelTransferService::handleRelease` | Fechar o cliente no meio da luta tira o personagem do mundo na hora (`players_`/AOI apagados): os NPCs perdem o alvo e ele escapa da morte. A proteção atual só segura a presença (impede logar em outro canal até o fim de `kCombatTagMs`) | **Corrigido na rodada 27:** o corpo fica no mundo (NPCs seguem atacando, pode morrer, quem está perto vê o dano) até o tag de combate vencer, a morte ou o teto de 60 s; só então roda a fase 2 (presença, grupo, `PlayerDisconnected`). Reconectar antes reassume o personagem; desligar a zone libera todos os corpos. Tudo em `MovementServer.hpp` (`lingering_`, `tickLingeringBodies`) |
| Z2 | Baixa | `MoveUpdate` (`moveBudget_` só horizontal) | Movimento vertical sem orçamento (voar/afundar) | **Aceito:** alvo único (PvE e PvP) usa alcance XY; só a coleta de área é 3D, então voar não dá vantagem real de alcance. Rever junto com o anti-cheat de movimento |

**Conferido sem achado:** `LeaveCheck` 145/146 (só aviso; a trava real fica no servidor); opcode 108; teleporte limitado por `maxTeleportDist_`; duelo conta desconexão como derrota (`DuelService`); recv do WS só enfileira.

**Nota:** não há perda de EXP nem de durabilidade na morte hoje; o ganho de quem foge é evitar a morte e o respawn.

### 2026-12-09 — rodada 27 (zone C++: correção do Z1)

Implementado o "corpo que fica" (ver Z1 na rodada 26). `handleClientDisconnect` não apaga mais o personagem que cai com o tag de combate ativo: tira só o client (AOI, mapa client↔player) e guarda a fase 2 em `lingering_`. `tickLingeringBodies` (no `tickSessionAuth`) libera o corpo no fim do combate, na morte ou em 60 s (`kCombatLogoutMaxLingerMs`). `setClientPlayerMapUnlocked` reassume o personagem na reconexão. Os vitals do corpo vão para quem está a até 8000 uu, na mesma camada. Combate e `ChannelTransferService` não mudaram (já trabalham por `playerId`; a presença continua presa até o corpo sair).

**Efeitos colaterais conhecidos:** um duelo em andamento só termina quando o corpo sai do mundo (por morte ou desconexão; nos dois casos, derrota de quem caiu); os companheiros continuam no mundo enquanto o corpo estiver lá.

### 2026-12-09 — rodada 28 (zone C++: loot, EXP, quest)

| # | Sev. | Área | Achado | Correção |
|---|---|---|---|---|
| L1 | Alta | `LootService::grantItemToPlayer` (LMB, pegar tudo, pet) | Entrega parcial: cada pilha e slot era gravado na hora. Com a bolsa enchendo no meio, parte já tinha entrado, a reserva voltava ao corpo e pegar de novo entregava a quantidade inteira (duplicação) | Planeja antes e grava tudo numa `executePreparedTransaction`: trava a linha do personagem (serializa com o PHP), pilha com `quantity + ? <= max`, slot novo com `INSERT ... WHERE NOT EXISTS`; qualquer passo falho desfaz tudo. O encantamento entra no próprio INSERT |
| L2 | Alta | `getLastInsertId()` global em `LootService` (corpo), `DungeonService::mailItems`, `SkillService` (buff) | O id é o do último insert de QUALQUER thread do pool: os anexos da recompensa de dungeon podiam ir para o correio de outro jogador; o encantamento do loot, para o item de outro; o corpo, trocar de id | Overload `executePreparedInsert(..., outInsertId)` nos quatro pontos (não sobrou uso do global em `src/`) |
| X1 | Média | `ExperienceService::grantExperience` | Lia e gravava a EXP com valor absoluto: kill (worker de combate), zona de EXP (tick) e PHP ao mesmo tempo perdiam a EXP de um deles | UPDATE condicional (`AND level = ? AND experience = ?`) com até 4 tentativas |

**Conferido sem achado:** morte de NPC dispara recompensa uma vez só (`NpcManager::applyDamage` sob `mu_`, `isDead`); divisão de EXP e crédito de quest no grupo (mesma camada, vivo, raio, posição válida); slot do corpo reservado no mapa vivo (rodada 8); só o matador pega e só perto do corpo; trava de loot de chefe por conta; quest: `use_item_at` com consumo condicional e 1 s entre usos (rodada 8), `promoteReadyQuest` só com todos os objetivos completos, área checada pela posição da zone.

**Nota:** pontos de skill são recalculados pelo nível (`newLevel * 3`), então a corrida de EXP nunca duplicou pontos, só perdia EXP.

### 2026-12-09 — rodada 29 (zone C++: consumíveis, companheiros, respawn)

| # | Sev. | Área | Achado | Correção |
|---|---|---|---|---|
| R2 | Média (latente) | `ZoneCombatService::processRespawn` | A `spawn_key` do cliente escolhia qualquer ponto de respawn do mapa: com mais de um ponto cadastrado, morrer virava teleporte (arena do chefe, área fechada). Hoje o dev tem um ponto só e o UE manda chave fixa | Vale o ponto do mapa mais próximo de onde morreu (posição gravada pela zone); a chave só desempata. Morte em instância segue renascendo na entrada da cópia |
| C1 | Baixa | `CompanionService::summon` | Pedido processado na fila depois de o dono sair: o companheiro ficava ativo e `setPlayerCompanionState` criava um registro fantasma em (0,0,0) em `players_` | Ignora a invocação se o dono não está conectado |

**Conferido sem achado:** consumíveis só pela zone (`use_item.php` devolve 409 para tudo que não é selo); consumo condicional com contagem de linhas (rodada 8); cooldown por subtipo carregado do DB (vale entre canais); vivo pelo estado do combate; fila com teto e limite por conexão (100 ms); regras do elemental validadas contra posse, `maxRules` e item compatível; companheiro: posse, validade e nível pelo DB; coleta do pet passa pelo `takeSlot` (só o matador, slot reservado) e agora pela entrega atômica da rodada 28; respawn: vínculo do client, 1 pedido/s, cooldown de 5 s, morto pela memória ou pelo DB.

**Nota:** o `ThreadCpuTimeTest.BusyLoopConsumesCpuSleepDoesNot` (`tests/test_network.cpp:654`) falha de forma intermitente nesta máquina (62–78 ms de CPU em 200 ms de loop); não depende do código da zone.

### 2026-12-09 — rodada 30 (zone C++: chat, convites, missões de guilda)

| # | Sev. | Área | Achado | Correção |
|---|---|---|---|---|
| S2 | Média | `MovementServer` chat de grupo e de guilda | Chat de grupo fazia SELECT no MySQL (`resolvePartyMembers_`) sob `mu_` a cada mensagem; o de guilda, a cada cache vencido (30 s). A zone inteira parava esperando o banco: lag provocável por qualquer jogador em grupo | Grupo usa o cache próprio (`getPartyMembersCached`, reabastecido fora do lock a cada ~1 s). Guilda reabastece o cache fora do `mu_` antes de tratar a mensagem |
| G1 | Média | `GuildMissionService::credit` | A contribuição era gravada mesmo sem o progresso subir: com a missão já concluída em outra zone (cache local atrasado) dava para contribuir depois do fim e cumprir a contribuição mínima do resgate | Contribuição só com o UPDATE de progresso afetando 1 linha (`progress < required_total`) |

**Conferido sem achado:** chat e sussurro com o remetente pelo vínculo do client (rodada 6), sanitização de controle (rodada 10), UTF-8, tamanho, limite por minuto, sem sussurro para si; convites de grupo/troca/amizade com 1 pedido a cada 500 ms e nome pelo vínculo (aceite valida no PHP, rodada 24); `TradeStartedNotify` só por um dos dois da troca; respostas sociais só logam; conclusão de missão de guilda com EXP uma vez só (`xp_awarded`); resgate no PHP (`gmClaim`) já auditado.

**Nota:** não há silenciamento (mute) de chat por GM; fica como item de moderação para antes do lançamento.

### 2026-12-09 — rodada 31 (admin TCP: handshake, bind, comandos)

| # | Sev. | Área | Achado | Correção |
|---|---|---|---|---|
| A1 | Média | `AdminBootstrap.hpp` (todos os serviços) | O canal admin é TCP em texto puro: só o handshake é autenticado, os comandos depois dele não (inclui `shutdown`, `reload_config`, `kick_*`, `teleport`). Bastava `admin.bind_host` fora do loopback para expor a sessão a sequestro na rede | Fora do loopback só com `admin.allow_remote: true` (aviso no log); sem isso, volta para 127.0.0.1 com log crítico. Manager remoto: túnel SSH/VPN |
| A2 | Média | segredo admin | Um handshake capturado (nonce + HMAC) permite testar senhas offline; o `config/server.proxmox.json` tem segredo de 22 caracteres, versionado no git | `environment = production` com segredo < 32 caracteres desliga o canal admin; nos outros ambientes, aviso no log. **Rotacionar** o segredo do Proxmox (já está no histórico do git) |

**Conferido sem achado:** HMAC-SHA256 com comparação em tempo constante (`CRYPTO_memcmp`); nonce de 16 a 128 caracteres com memória de nonces usados (rodada 6); frame até 1 MB; comando só depois do handshake; limite de comandos por minuto por conexão; nenhum comando roda SQL, arquivo ou shell vindo dos argumentos; argumentos com tipo errado viram erro (exceção do nlohmann tratada); PHP (`zone_admin_client.php`) só fala com o `internal_host`/`admin_port` que a própria zone registrou.

**Aceito (baixo):** a memória de nonces some ao reiniciar (replay de handshake capturado em loopback exige acesso à máquina, que já dá acesso ao `server.json`); conexões sem handshake não têm prazo, e o limite é de 16 por IP (um processo local pode ocupar as vagas do Manager e do PHP; o PHP cai no modo `unknown`).

### 2026-12-09 — rodada 32 (login, JWT no C++ e no PHP)

| # | Sev. | Área | Achado | Correção |
|---|---|---|---|---|
| J2 | Baixa | `helpers/session_check_helper.php` | Token do Manager (`scope = umbra_manager`, 12 h) pulava toda a checagem de revogação nos endpoints de jogador, inclusive o ban: admin banido seguia usando a API de jogo da própria conta (armazém, apagar personagem) até o token vencer | O ban vale para o token do Manager; só a checagem de `session_version` segue pulada para ele |
| J1 | Baixa | `JWTManager::validateToken` (zone, auth) | Assinatura comparada com `!=` (para no 1º byte diferente) | `CRYPTO_memcmp` com tamanho conferido |

**Conferido sem achado:** a assinatura é sempre recalculada com HS256 e o segredo (o `alg` do cabeçalho é ignorado: `alg: none` não passa); `exp` conferido; o token do Manager não tem `player_id` e a zone o recusa no parse; o painel admin exige `scope = umbra_manager` (`require_admin_auth.php`) e relê ban e papel no banco; tokens de jogador (`login.php`, `select_character.php`) levam `session_version`. Login, Gateway/Auth TCP e o 109 já auditados nas rodadas 7, 11 e 13.

### 2026-12-09 — rodada 33 (zone: avisos que o cliente repassa)

| # | Sev. | Área | Achado | Correção |
|---|---|---|---|---|
| Z2 | Média | `MovementServer` opcodes 80–83 vindos do cliente | Só servidor → cliente (o UE e o Manager não enviam), mas a zone repassava: convite de guilda forjado (id e guilda quaisquer) e `GuildStateRefresh`/`MemberUpdated`/`MemberKicked` em broadcast para a zone inteira, 4 por segundo por conexão. Todo cliente sem guilda recarrega pelo PHP: amplificação (1 pacote = 1 requisição HTTP por jogador online) | Vindos do cliente, são descartados (log em debug). Cache de membros do chat de guilda: 30 s → 10 s (o 81 não o limpa mais) |
| Z1 | Média | `PartyAcceptNotify` (13), `PartyMemberLeftNotify` (14), `PartyStatsRefresh` | Com o cache de grupo vazio (quem acabou de entrar, sempre), o aviso virava broadcast; no UE, todo cliente sem grupo chama `LoadPartyState(0)` (HTTP). Mesma amplificação | Nunca broadcast para aviso de cliente (`sendPartyNoticeUnlocked(..., false)`); cache vazio → membros lidos do banco fora do `mu_` (`partyMembersForNotice`); 13/14 limitados a 1 por segundo por conexão |

**Conferido sem achado (já cobertos):** vitals, ataque básico, skill, stance e visual de equipamento pelo personagem da conexão (rodadas 6, 8, 12); buff remoto e efeito de consumível só para o próprio ou o grupo (rodada 8); loja pessoal com nome limitado (rodada 14) e venda só pelo comprador vinculado; `TradeStartedNotify` só por um dos dois.
