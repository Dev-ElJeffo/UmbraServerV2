# PLANO — Pré-alpha online (hospedagem, segurança, desempenho e launcher)

Plano para colocar o UmbraEternum na internet para um primeiro teste fechado com jogadores. Cobre o que hospedar, onde, quanto aguenta, o que corrigir antes e como distribuir atualizações.

- **Status:** em execução. Os itens marcados **✅** já estão no código; os marcados **⏳** estão pendentes.
- **Decisão:** a máquina Proxmox de casa **não** será usada (desempenho fraco). O alvo é **uma VPS em São Paulo**.

---

## 1) O que realmente precisa ir para o servidor

| Serviço | Porta interna | Vai para produção? | Motivo |
|---|---|---|---|
| **API PHP** (php-fpm) | socket local | **Sim** | Login, personagens, inventário, skills, loja, correio |
| **zone_server** | 8082 + id (só 127.0.0.1) | **Sim** | O jogo em si: movimento, combate, chat, NPC, EXP, loot |
| **MySQL 8** | 3306 (só 127.0.0.1) | **Sim** | Banco do PHP e da zone |
| **Caddy** | 80 / 443 | **Sim** (novo) | TLS automático: HTTPS para a API, WSS para a zone |
| Gateway (9000) / Auth (8080) | — | **Não** | O UE só envia para o Gateway e nunca lê a resposta. A sessão é validada na zone (opcode 109) |
| World (8081) / Chat (8083/8084) | — | **Não** | Sem uso pelo cliente; o chat roda na zone |

> ⏳ Antes de desligar o Gateway de vez: confirmar no PIE que login → seleção → entrar na zone funciona **com o Gateway parado**. Se o cliente travar esperando o TCP, desligar `bUseTCPConnection` no GameInstance.

### Arquitetura alvo

```
Jogador (UE) ──HTTPS──► Caddy :443 ──► php-fpm (umbra_api) ──► MySQL 127.0.0.1
          └──WSS────► Caddy :443 /zone1 ──► zone_server 127.0.0.1:8083 ──► MySQL
Você (Manager) ──HTTPS (IP liberado)──► /umbra_api/api/admin/*
              └──túnel SSH──► admin TCP 127.0.0.1:9103 (HMAC)
```

Só as portas **22, 80 e 443** ficam abertas (`deploy/linux/firewall_ufw.sh`).

---

## 2) Hospedagem

### Especificação recomendada (até ~50 jogadores simultâneos)

| Recurso | Mínimo | Recomendado | Por quê |
|---|---|---|---|
| vCPU | 2 | **4** | Zone (tick 60 Hz + worker de combate + 1 thread por conexão) + PHP + MySQL na mesma máquina |
| RAM | 4 GB | **8 GB** | MySQL (buffer pool 1–2 GB), php-fpm, zone |
| Disco | 40 GB SSD | 80 GB NVMe | Banco, logs, backups locais |
| Rede | 100 Mbps | **≥ 200 Mbps**, tráfego ≥ 2 TB/mês | O gargalo real é a banda de saída da zone (§3) |
| Local | — | **São Paulo** | 10–30 ms para jogadores do Brasil |
| SO | — | Ubuntu 24.04 LTS x86_64 | O servidor já compila no Linux com g++ (ver `AGENTS.md`) |

### Onde

| Opção | Faixa de preço | Observação |
|---|---|---|
| **VPS nacional (Locaweb, Hostinger, Magalu Cloud...)** | ~R$ 30–120/mês | Mais barata. Conferir CPU dedicada x compartilhada e o preço de **renovação** (planos promocionais dobram) |
| **Vultr / DigitalOcean / AWS Lightsail em São Paulo** | ~US$ 24–48/mês (2–4 vCPU) | Cobrança por hora: dá para subir só nos dias de teste e destruir depois (snapshot) |
| Oracle Always Free (ARM, região SP) | grátis | Capacidade difícil de conseguir, instâncias ociosas podem ser recuperadas, exige build ARM. Não usar como servidor principal |
| Hetzner | — | Sem datacenter no Brasil (~130 ms) |

**Recomendação:** VPS por hora em São Paulo (4 vCPU / 8 GB) **só nas janelas de teste**, com snapshot entre os testes. O custo fica proporcional às horas de uso, não ao mês inteiro. Conferir preços no dia da contratação.

---

## 3) Capacidade e metas de desempenho

> Números **estimados pela arquitetura**: ainda não há teste de carga. O item P1-1 (bot de carga) troca estas estimativas por medições.

**Modelo atual da zone:**
- 1 thread por conexão (`recv` bloqueante) + 1 thread de escrita que agrupa os envios;
- mutex global `mu_` no `MovementServer`;
- grade de AOI com células de 100 m: cada jogador vê ~300 m ao redor.

**Banda de saída no pior caso** (todos no mesmo lugar, movimento a 15 Hz):

| Jogadores juntos | Saída |
|---|---|
| 30 | ~8 Mbps |
| 50 | ~22 Mbps |
| 100 | ~90 Mbps (cresce com N²) |

**Metas para o pré-alpha:**

| Métrica | Meta |
|---|---|
| Jogadores por zona | **até 50 simultâneos** (espalhados aguenta 50–80; concentrados, 30–50) |
| Tick da zone | p99 < 16 ms (sem "tick lento" no log) |
| Latência API (login, inventário) | p95 < 200 ms |
| Teto configurado | `zone.max_players_per_zone = 150` e `zone.ws.max_connections = 200` (o `1000` da config dev não é realista) |

**Melhorias de desempenho (P2, depois do pré-alpha):**
1. **Taxa de movimento no servidor:** limitar o repasse de movimento a ~15 Hz por jogador e por vizinho distante (LOD por distância). É o maior ganho de banda.
2. **Rede com epoll/IOCP** no lugar de uma thread por conexão (só se o bot mostrar que as threads são o gargalo).
3. **Reduzir o lock global** `mu_` (separar o estado de AOI do estado de sessão).
4. **Quantizar posição/rotação** nos frames de movimento (25B/34B → menos bytes, exige protocolo novo com compatibilidade).

---

## 4) Segurança e autenticação — estado atual e alvo

| Peça | Hoje | Alvo para o pré-alpha | Status |
|---|---|---|---|
| **Transporte** | `http://` e `ws://` fixos: senha e JWT em texto puro | HTTPS + WSS pelo Caddy; cliente com URL configurável | ✅ cliente e modelos de Caddy · ⏳ subir na VPS |
| **Login PHP** | Sem limite de tentativas; mensagens diferentes para usuário inexistente e senha errada (enumeração); mensagem de exceção vai para o cliente; token "fallback" `base64(usuario:hora)` se o helper JWT faltar | Limite por IP e por conta; mensagem única; erro genérico; sem fallback | ✅ |
| **Cadastro** | Sem limite | Limite por IP + validação de usuário/senha | ✅ |
| **JWT** | HS256, 60 min, `session_version` (sessão única) ✓; sem renovação | Segredo forte via ambiente; renovação ou expiração maior com revogação por `session_version` | ✅ zone recusa subir em produção sem segredo forte · ⏳ renovação (P1-4) |
| **Zone — autenticação** | JWT + `session_version` + posse do personagem + 30 s para autenticar ✓ | Mantém | ✓ |
| **Zone — WebSocket** | Sem prazo no handshake, sem limite de conexões, payload até 1 MB, cabeçalhos sensíveis a maiúsculas (quebra atrás de proxy) | Prazo, limites global/por IP, 64 KB, mensagens/s, IP real via proxy | ✅ |
| **Zone — movimento** | Validação de velocidade/teleporte no servidor ✓ | Mantém; calibrar com o bot | ✓ |
| **Admin PHP** (Manager) | JWT + `isadmin` + papéis + auditoria ✓ | Mais: `/api/admin/*` só dos IPs liberados (Caddy) | ✅ modelo Caddy |
| **Admin TCP** (9102+) | HMAC + `bind_host 127.0.0.1` ✓ | Acesso só por túnel SSH | ✓ |
| **Endpoints de debug** | `test.php`, `admin/test_api.php`, `character/create_character_debug.php`, `character/debug_test.php` públicos | Bloqueados no Caddy e fora do pacote de deploy | ✅ bloqueio no Caddy · ⏳ remover do deploy |
| **Segredos** | `config/server.json` versionado com senha real; a mesma senha do root MySQL aparece em ~30 arquivos versionados (docs, scripts do Proxmox, testes) | Produção 100% por variáveis de ambiente; senhas novas, nunca reaproveitadas | ✅ leitura por ambiente na zone · ✅ guia do Proxmox limpo · ⏳ trocar a senha e limpar o resto |
| **MySQL** | Usuário `root` | Usuários próprios: `umbra_api` e `umbra_zone` com permissão só no `umbra_eternum`; `bind-address = 127.0.0.1` | ⏳ deploy |
| **CORS** | `Access-Control-Allow-Origin: *` em vários endpoints | Remover (o cliente UE não precisa de CORS) | ✅ login/cadastro · ⏳ demais |

> **Importante sobre a senha vazada:** ela continua no histórico do git, então apagar dos arquivos não basta. A correção é **trocar a senha** do MySQL local e **nunca** usá-la em servidor exposto. Os arquivos que ainda a contêm (docs antigos, `scripts_main/proxmox/*`, `scripts_main/test_*.cpp`, `www/umbra_api/README.md`, `config/server.json`) entram na limpeza P0-C.

---

## 5) Backlog priorizado

### P0-A — Rede e configuração (✅ feito nesta rodada)

| Item | Arquivos | O que mudou |
|---|---|---|
| WebSocket endurecido | `src/network/WebSocketServer.{hpp,cpp}` | Handshake com prazo total (slowloris) e cabeçalhos sem diferenciar maiúsculas; 400/405 para pedido inválido; limite global e por IP (recusa antes de criar thread); payload máx. configurável (64 KB); frame sem máscara, com RSV ou controle > 125 B fecha a conexão; mensagens/s por conexão (balde de fichas); timeout de inatividade (a zone manda PING a cada 2 s); IP real via proxy confiável; `bind_address` |
| Config da zone | `src/zone/ZoneServer.cpp`, `src/zone/MovementServer.hpp` | Lê `zone.bind_address` e `zone.ws.*`; com `environment = production`, recusa subir sem `auth.jwt_secret` de 32+ caracteres |
| Segredos por ambiente | `src/core/ConfigManager.cpp`, `src/zone/main_zone.cpp` | `UMBRA_DB_*`, `JWT_SECRET`/`UMBRA_JWT_SECRET`, `UMBRA_ADMIN_SECRET`, `UMBRA_ENVIRONMENT` vencem o arquivo (mesmos nomes do PHP); `UMBRA_CONFIG` escolhe o arquivo; a zone não sobe sem config |
| Cliente com HTTPS/WSS | `UmbraEternumUE/.../Core/UmbraGameInstance.{h,cpp}`, `UmbraEternumUE/Config/DefaultGame.ini` | `[Umbra.Server] ApiUrl/ZoneUrl` no ini, `-UmbraApi=`/`-UmbraZone=` na linha de comando (vence o ini); aviso no log se API/zone remota estiver sem TLS |
| Modelos de deploy | `deploy/linux/*`, `config/server.production.json.example` | Caddy (TLS, WSS, bloqueios, admin por IP), systemd por zona, arquivo de ambiente, firewall |
| Segredo no guia | `docs_main/GUIA_PROXMOX_DEPLOY.md` | Senhas trocadas por `TROQUE_ESTA_SENHA` |
| Testes | `tests/test_network.cpp` | 5 testes novos (limite por IP, prazo do handshake, cabeçalhos minúsculos + IP do proxy, pedido sem upgrade, frame grande/sem máscara) |

**Config nova (`zone.*`):**

| Chave | Padrão | Uso |
|---|---|---|
| `zone.bind_address` | `0.0.0.0` | Em produção `127.0.0.1` (só o Caddy alcança a zone) |
| `zone.ws.max_connections` | 512 | Conexões simultâneas, incluindo as que ainda estão no handshake |
| `zone.ws.max_connections_per_ip` | 8 | Por IP real |
| `zone.ws.max_payload_bytes` | 65536 | Frame recebido maior que isso fecha a conexão |
| `zone.ws.handshake_timeout_ms` | 5000 | Prazo total do pedido de upgrade |
| `zone.ws.idle_timeout_sec` | 60 | Sem receber nada (nem PONG) → desconecta. 0 = desligado |
| `zone.ws.max_msgs_per_sec` | 300 | Média por conexão (rajada 2x). Calibrar com o bot (P1-1) |
| `zone.ws.trusted_proxies` | `[]` | IPs dos proxies (Caddy local: `["127.0.0.1"]`) |
| `zone.ws.client_ip_header` | `""` | `X-Forwarded-For` (última entrada), `X-Real-IP` ou `CF-Connecting-IP` |

### P0-B — API PHP e gravação da zone (✅ feito; detalhes em `docs_main/PLANO_CANAIS_WORLD.md` §8.1)

| Item | Arquivos | O que mudou |
|---|---|---|
| E01 criar item | `api/inventory/add_item.php` | Só admin `super` do Manager, com `player_id` alvo no corpo e auditoria. O `AddItem` do cliente (Blueprint de debug, que nenhum asset usa) passa a receber 401/403 |
| E02 dar EXP | `api/character/grant_experience.php` | Só admin `super`, teto de 100.000.000 por chamada, auditoria |
| E03 zona de EXP | `api/zone/upsert_exp_zone.php` | Antes nem exigia token. Agora aceita admin do Manager, ou requisição local (`127.0.0.1`) fora de produção, para o botão "Sync To Database" do editor |
| E04 vendor de longe | `helpers/npc_vendor_helper.php` | A posição do cliente só é aceita até ~630 m da última posição gravada pela zone (velocidade máx. × 35 s). Correção completa na Fase 1 |
| E05 login | `api/login.php`, `helpers/rate_limit_helper.php`, `scripts/create_auth_attempts.sql` | Limites em 15 min: 20 falhas por IP, 8 por usuário+IP, 50 por usuário; resposta 429. Mensagem única "Usuário ou senha inválidos." com tempo igual (bcrypt fictício). Banimento só aparece depois da senha certa. Sem token fallback, sem vazar exceção, sem CORS |
| E06 cadastro | `api/register.php` | 5 contas por IP por hora; usuário `^[A-Za-z0-9_]{3,20}$` e senha de 6 a 72 caracteres (iguais ao `UmbraRegisterWidget`); e-mail válido e único; sem vazar exceção |
| E07 corridas (dupe) | `helpers/economy_lock_helper.php` + **38 endpoints**: inventário, armazém, ouro, vendor, correio, loja, leilão, craft, refino, troca e skills | `umbra_lock_players()` logo após o `beginTransaction`: as operações de economia do mesmo personagem passam uma de cada vez |
| E07 troca | `api/social/accept_trade_request.php`, `api/social/set_trade_ready.php` | Aceite com `FOR UPDATE` + update condicional (sem sessão dupla). Na conclusão: o item precisa **ainda ser** de quem ofereceu (antes, um item mandado por correio "voltava" na troca); ouro debitado só com saldo (`gold >= valor`); mensagens claras (409) sem vazar exceção |
| E09 fila da zone | `src/zone/CombatCoreEngine.{hpp,cpp}`, `src/database/MySQLConnector.{hpp,cpp}` | A fila nunca descarta. Com o MySQL fora, ou em lock/deadlock, tenta de novo com espera crescente (até 5 s) mantendo a ordem. Erro permanente vai para o log. No desligamento, o SQL perdido fica registrado no log |
| E10 SQL como texto | (auditoria) | Nenhum texto vindo do jogador nas escritas da fila. O único texto é o `target_stat` da skill (dado do Manager, com escape) |
| `secrets.php` | `www/umbra_api/config/secrets.php` | Conferido: só código de carregamento (ambiente → `secrets.local.php` → `server.json`), **sem valores**. Recomendação: versionar no próximo commit (o `jwt_helper.php` depende dele) e corrigir a regra do `CLAUDE.md`/`AGENTS.md` que o lista como segredo |

**Pendente no P0-B (baixo risco):**
- CORS `*` nos demais endpoints (E13);
- pacote de deploy sem `test.php` e debug (o Caddy já bloqueia);
- consumível com dois donos (E11): confirmar no PIE.

**Para você:**
1. Rodar `mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_auth_attempts.sql`. Sem a tabela, o limite fica desligado e só registra no log.
2. Sincronizar o PHP com o WAMP.
3. Recompilar ou reiniciar a zone.

### P0-C — Segredos e limpeza (⏳)

1. Trocar a senha do root do MySQL local, gerar `JWT_SECRET` e `UMBRA_ADMIN_SECRET` novos para produção (`openssl rand -base64 48`).
2. Substituir a senha antiga nos ~30 arquivos versionados por variável/placeholder. Os `scripts_main/proxmox/*` podem ir para `archive/`, já que o Proxmox saiu do plano.
3. Tirar os segredos reais de `config/server.json` (versionado). Opções:
   - placeholders + `secrets.local`;
   - ou parar de versionar e manter só o `.example`.

### P1 — Operação (⏳)

| # | Item | Resumo |
|---|---|---|
| 1 | **Bot de carga** | Cliente WS sem interface (Python ou C++): login no PHP, opcode 109, movimento a 10–20 Hz, skills. Rodar 10/25/50/100 bots e medir tick, CPU, banda e latência |
| 2 | **Versão mínima do cliente** | `api/client_version.php` (versão mínima + notícias), checado no login. Campo de versão **trailing** no opcode 109 com recusa educada |
| 3 | **Backups** | `mysqldump` diário + cópia para fora da VPS (bucket S3/R2). Testar a restauração (os scripts de backup/restauração já existem) |
| 4 | **Renovação do JWT** | O token expira em 60 min e não há renovação. Verificar o que quebra numa sessão de 2 h (chamadas PHP) e criar `refresh_token.php` ou estender o prazo, com revogação por `session_version` |
| 5 | **Logs** | `logging.level = INFO` em produção, rotação (spdlog + logrotate do Caddy) e alerta simples (uptime-kuma ou healthcheck externo) |
| 6 | **PHP em produção** | opcache, `display_errors=Off`, `expose_php=Off`, env do pool php-fpm (`clear_env = no` ou `env[JWT_SECRET]`) |

### P2 — Desempenho e escala (depois do primeiro teste)

Ver §3: taxa de movimento no servidor, epoll/IOCP, lock global, quantização, e mais de uma zona por máquina (corrigir o conflito de porta do admin: zona 2 = 9104 = `admin.gateway_port`).

---

## 6) Deploy na VPS (roteiro)

1. **Máquina:**
   - Ubuntu 24.04;
   - usuário `umbra` sem login;
   - SSH só com chave (`PasswordAuthentication no`, `PermitRootLogin no`);
   - `sudo bash deploy/linux/firewall_ufw.sh`.
2. **MySQL 8** (não MariaDB):
   - `bind-address = 127.0.0.1`;
   - usuários `umbra_api` e `umbra_zone` com senhas novas;
   - restaurar o dump (`scripts_main` de backup);
   - rodar as migrations de `www/umbra_api/scripts/`.
3. **Zone:**
   - compilar na VPS (`cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++ && cmake --build build --target zone_server`);
   - copiar `zone_server` para `/opt/umbra/bin/`;
   - `/etc/umbra/server.json` a partir de `config/server.production.json.example`;
   - `/etc/umbra/umbra.env` a partir de `deploy/linux/umbra.env.example` (`chmod 600`);
   - `systemctl enable --now umbra-zone@1`.
4. **PHP:**
   - php8.3-fpm + extensões (pdo_mysql, mbstring, openssl);
   - copiar `www/umbra_api` para `/var/www/umbra_api`, sem `scripts/`, `backups/` e debug;
   - `composer install --no-dev`;
   - variáveis do `umbra.env` no pool.
5. **Caddy:**
   - `deploy/linux/Caddyfile.example` → `/etc/caddy/Caddyfile`;
   - `UMBRA_DOMAIN` e `UMBRA_ADMIN_IPS`;
   - DNS do domínio apontando para a VPS.
6. **Cliente:** build empacotado com `[Umbra.Server] ApiUrl=https://<domínio>/umbra_api` e `ZoneUrl=wss://<domínio>/zone1` (ou passados pelo launcher na linha de comando).
7. **Manager:**
   - API em `https://<domínio>/umbra_api`;
   - admin TCP por túnel: `ssh -L 9103:127.0.0.1:9103 umbra@<vps>`.

---

## 7) Launcher e atualizações

| Fase | Caminho | Custo | Atualização |
|---|---|---|---|
| **Pré-alpha fechado** | **itch.io** (página restrita, chaves por testador) + **butler** | R$ 0 | Diferencial (só o que mudou); o app do itch atualiza sozinho |
| Alpha aberto | **Steam Playtest** (exige app no Steam Direct, taxa única) | ~US$ 100 uma vez | SteamPipe, fila de testadores |
| Médio prazo | **Launcher próprio** (.NET 8, mesmo stack do Manager) | Armazenamento (ex.: Cloudflare R2, sem custo de saída) | Você implementa |

**Desenho do launcher próprio:**
1. `manifest.json` assinado com ed25519: versão + lista de arquivos (caminho, tamanho, SHA-256), publicado no CDN.
2. O launcher compara os hashes locais, baixa só o que mudou (com retomada), confere, troca os arquivos de forma atômica e se atualiza sozinho.
3. No UE, dividir os `.pak` por chunk (Primary Asset Labels), para um patch tocar poucos arquivos.
4. Integração com o servidor:
   - o launcher lê `client_version.php` (P1-2);
   - abre o jogo com `-UmbraApi=... -UmbraZone=...` (✅ já suportado pelo cliente);
   - o jogo recusa entrar se estiver desatualizado.
5. Assinatura de código (Authenticode) para o SmartScreen. Opcional no teste fechado.

---

## 8) Checklist para abrir o teste (go / no-go)

| # | Item | Como conferir |
|---|---|---|
| 1 | Só 22/80/443 abertas | `nmap <vps>` de fora |
| 2 | API só em HTTPS, zone só em WSS | Cliente conecta pelo domínio; `http://` redireciona |
| 3 | Zone recusa token inválido/expirado | Conectar com token velho → revogação |
| 4 | Login com limite de tentativas | 10 senhas erradas → bloqueio temporário |
| 5 | `/umbra_api/api/admin/*` fora do IP liberado = 403 | `curl` de outra rede |
| 6 | `test.php`, debug, `config/`, `scripts/` = 404 | `curl` |
| 7 | Segredos de produção novos e só no `umbra.env` | `grep` no servidor; nada no git |
| 8 | Backup diário rodando e restauração testada | Restaurar num banco de teste |
| 9 | Bot com 50 conexões estável por 30 min | Sem "tick lento", sem queda |
| 10 | Zone reinicia sozinha após crash | `kill -9` → systemd sobe de novo em ~3 s |

---

## 9) Validação desta rodada

| Teste | Resultado |
|---|---|
| `zone_server` (Release, Windows) | Compila |
| `test_network --gtest_filter=WebSocket*` | 8/8 passam (3 existentes + 5 novos) |
| Cliente UE | **Você compila.** No Output Log aparece `[UmbraGameInstance] Endpoints: API=... Zone=...` |
| PIE local sem mudar nada | Ini vazio → comportamento igual ao de antes (`http://localhost/umbra_api`, `ws://<GameServerIP>:8082`) |

| Sintoma | Causa provável | Ação |
|---|---|---|
| Cliente cai ~60 s depois de entrar | Cliente não responde PING (não deveria acontecer no UE) | `zone.ws.idle_timeout_sec = 0` e avisar |
| Log "excedeu N msg/s; desconectando" | Envio de movimento do BP acima do limite | Aumentar `zone.ws.max_msgs_per_sec` e medir a taxa real |
| Log "conexão recusada (limite de conexões)" em teste local | Vários PIE no mesmo IP > 8 | Subir `zone.ws.max_connections_per_ip` na config dev |
| Zone não sobe: "environment=production exige auth.jwt_secret" | Segredo ausente ou fraco | Definir `JWT_SECRET` (32+ caracteres) no `umbra.env` |
| Handshake 400 atrás do proxy | Proxy não repassa `Upgrade` | No Caddy, `reverse_proxy` já repassa; em nginx precisa de `proxy_set_header Upgrade/Connection` |

**Fim do plano.**
