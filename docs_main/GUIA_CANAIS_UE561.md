# GUIA — Canais do mapa (Fase 1) (UE 5.6.1)

Cada mapa pode rodar em vários **canais**: um processo `zone_server` por canal, cada um com limite de jogadores. O jogador vê a lista de canais e troca sem sair do level. O **C++ já resolve** a lista, a troca, a reconexão com ticket, a trava de presença e o anti-exploit. Os WBPs (`WBP_Channels`, `WBP_EntryChannel` e o botão no menu ESC) **já foram montados via MCP**; o parent do `WBP_EntryChannel` já é `UmbraEntryChannelWidget`.

Plano e análise de exploits: `docs_main/PLANO_CANAIS_WORLD.md` (IDs C01–C25 citados abaixo).

## Objetivo

- O jogador abre **ESC → Canais**, vê os canais do mapa com a lotação em faixas (Vazio / Normal / Cheio / Lotado) e marcas de Grupo / Guilda / Amigo, e troca com um clique.
- A troca salva tudo antes (itens, posição, HP/mana, buffs, DoTs, cooldowns, marca de combate) e o canal novo carrega exatamente esse estado. Não dá para usar a troca para curar, resetar cooldown, fugir de combate ou duplicar item.
- Na tela de login, depois que a conta entra (antes de carregar o level de seleção de personagem), abre **Escolha o canal** (`WBP_EntryChannel`) com os **números** de canal (Canal 1, Canal 2...). Ao clicar em **Jogar**, o cliente entra no canal com esse número no mapa do personagem; se o personagem ainda estiver preso em outro canal, vai para ele (a zone recusaria outro); se o número não existir ou estiver lotado nesse mapa, vai para o menos cheio.
- Chefes podem ter **trava de loot por conta** (vale em todos os canais).
- **Opcodes novos:** **141** (pedir lista), **142** (lista), **143** (pedir troca), **144** (resultado). **109** ganhou um campo **trailing** (ticket).
- **Não muda:** frames de movimento (25B/34B), combate, chat (continua por canal), login HTTP.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `game_servers.soft_cap` | Manager → **Canais** → "Limite suave" | Acima disso, só entra quem tem grupo/guilda/amigo no canal |
| `game_servers.hard_cap` | Manager → **Canais** → "Limite rígido" | Acima disso, ninguém entra |
| `game_servers.state = draining` | Manager → **Canais** → **Esvaziar** | O canal some da lista e não aceita entradas; quem está dentro fica |
| `game_servers.enabled` | Manager → **Canais** → "Ligado" | Desligado: a zone desse canal se recusa a subir (vale no próximo start) |
| `npc_templates.loot_lockout_hours` | Manager → **NPCs** → template → "Trava de loot (h, 0 = sem)" | Janela da trava de loot por conta (chefe). EXP continua |
| `npc_templates.loot_lockout_max_kills` | Manager → **NPCs** → template → "Loots por conta na janela" | Quantos loots por conta na janela |
| `security_events` | Manager → **Segurança** | Log anti-cheat (só leitura) |

SQL (rodar **nesta ordem**; todos são idempotentes):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_auth_attempts.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_game_servers.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_players_presence_fields.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_transfer_tickets.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_player_runtime_state.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_loot_lockouts.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_security_events.sql
```

---

## 0) Pré-requisitos

1. SQL acima aplicado.
2. PHP sincronizado com o WAMP: `scripts_main\sync_umbra_api_to_wamp.bat`.
3. `zone_server` recompilado e reiniciado (`cmake --build . --config Release --target zone_server`).
4. Rebuild do módulo `UmbraEternumUE` (classes e binds novos aparecem na reflexão).
5. **Parar o PIE** antes de editar o Designer.
6. Manager recompilado (`dotnet build tools/UmbraManagerWpf/UmbraManager.sln`).

**Assets:**

| Asset | Path | Parent Class |
|-------|------|--------------|
| `WBP_Channels` (novo) | `/Game/Widgets/UI/Channels/WBP_Channels` | `UmbraChannelSelectWidget` |
| `WBP_EntryChannel` (novo) | `/Game/Widgets/UI/Channels/WBP_EntryChannel` | `UmbraEntryChannelWidget` |
| `WBP_GameMenu` (existente) | `/Game/Widgets/UI/Settings/WBP_GameMenu` | `UmbraGameMenuWidget` (ganhou `BTN_Channels`) |

> Os caminhos acima são os padrões que o C++ carrega. Se mover `WBP_Channels`, preencha **Channels Widget Class** no Blueprint do PlayerController; se mover `WBP_EntryChannel`, preencha **Entry Channel Screen Class** no WBP de login (`UmbraLoginWidget`, Class Defaults).

---

## 1) Subir dois canais (dev, Windows)

**Pelo Manager (recomendado):** **Operação → Canais** → card **Subir canal** → **Mapa** (0 = zone padrão do dev) e **Canal** (ex.: 2) → **Subir**. Detalhes em §5.

**Pela linha de comando**, em `build/bin/Release`:

A zone aceita `--map` e `--channel` (a forma antiga `zone_server 1` continua valendo = mapa 1, canal 1).

| Comando | Porta WS | Porta admin |
|---------|----------|-------------|
| `zone_server.exe --map 1 --channel 1` (ou `zone_server.exe 1`) | 8083 | 9103 |
| `zone_server.exe --map 1 --channel 2` | 8183 | 9203 |
| `zone_server.exe 0` (padrão do dev, `scripts\start_zone_server_8082.bat`) | 8082 | 9102 |
| `zone_server.exe --map 0 --channel 2` (segundo canal do mapa 0) | 8182 | 9202 |

Regra: WS = `8082 + mapa + (canal − 1) × 100`; admin = `9102 + mapa + (canal − 1) × 100`. Dá para forçar com `--port` e `--admin-port`.

Fora de produção, a zone **se cadastra sozinha** em `game_servers` no primeiro start (log `cadastrado automaticamente`). Em produção (`environment = production`), cadastre antes:

```sql
INSERT INTO game_servers (map_id, channel_no, soft_cap, hard_cap) VALUES (1, 1, 60, 80), (1, 2, 60, 80);
```

Config da zone (`config/server.json`, seção `zone`):

| Chave | Padrão | Uso |
|-------|--------|-----|
| `channels_enabled` | `true` | Desligado = zone sem canais (sem trava de presença) |
| `public_url_template` | `ws://127.0.0.1:{port}` | URL que o cliente recebe. Produção: `wss://<domínio>/z/{server_id}` (obrigatório `wss://`) |
| `internal_host` | `127.0.0.1` | Host usado pelo gerador do Caddy |
| `build_version` | `dev` | A troca só acontece entre canais do mesmo build |

---

## 2) Designer — `WBP_Channels`

### 2.1 Estado atual (montado via MCP)

`WBP_Channels` já existe em `/Game/Widgets/UI/Channels/`, com **Parent Class** = `UmbraChannelSelectWidget`, compilado e salvo. Os brushes foram copiados de `WBP_Companions` (`bar_ready` na janela e no corpo, `button` na barra de título e nos botões, `name_bar3` na lista, `button_cancel` no X). Só mexa se quiser ajustar o visual.

Para recriar à mão: Content Browser → `/Game/Widgets/UI/Channels/` → botão direito → **User Interface → Widget Blueprint** → `WBP_Channels` → **Class Settings** → **Parent Class** = `UmbraChannelSelectWidget` e montar a hierarquia abaixo.

### 2.2 Hierarquia

```
RootCanvas (CanvasPanel)
  Border_Window (âncora central, 420×480)
    VB_Root
      Border_TitleBar > HBox_TitleRow
        Text_WindowTitle "Canais" (fill)
        SB_Close (28×28) > Btn_Close > Text_CloseIcon "X"
      Border_Clear_Body (fill, padding 12) > VB_Body
        Text_CurrentChannel          ← bind   "Canal atual: N"
        Border_Section_List (fill) > SB_ChannelScroll (ScrollBox)
          VB_ChannelList             ← bind   linhas montadas em C++
        Text_ChannelStatus           ← bind   (Collapsed)
        BTN_RefreshChannels          ← bind   > Text_RefreshChannels "Atualizar"
```

### 2.3 Binds

Renomeie **exatamente** (maiúsculas/minúsculas importam), marque **Is Variable** e dê **Compile** + **Save**.

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `VB_ChannelList` | `VerticalBox` (ou qualquer Panel) | Não (`BindWidgetOptional`) | Recebe uma linha (botão) por canal, montada em C++ com o estilo de lista do design system |
| `BTN_RefreshChannels` | `Button` | Não | Pede a lista de novo (141) |
| `Text_CurrentChannel` | `TextBlock` | Não | "Canal atual: N" |
| `Text_ChannelStatus` | `TextBlock` | Não | Mensagem da troca (cor de erro/sucesso), some sozinha em 5 s. Deixe **Visibility = Collapsed** |

### 2.4 Menu ESC — `WBP_GameMenu`

Já feito via MCP: `BTN_Options` foi duplicado como **`BTN_Channels`** (2º botão, texto "Canais", **Is Variable** ligado), compilado e salvo. Ordem atual: Opções, Canais, Continuar, Sair da conta, Sair do jogo.

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `BTN_Channels` | `Button` | Não | Fecha o menu e abre `WBP_Channels` |
| `BTN_CharacterList` | `Button` | Não | **Novo.** Fecha o menu e começa a contagem para voltar à lista de personagens (sem relogar) |
| `BTN_Logout` | `Button` | Não | Agora também com contagem (antes saía na hora) |

**A fazer no Designer (o MCP estava desligado nesta rodada):**
1. Abra `WBP_GameMenu`, selecione `BTN_Channels` e **Ctrl+D**. Renomeie a cópia para **`BTN_CharacterList`**, marque **Is Variable** e troque o texto do filho para **"Lista de personagens"**.
2. Arraste para ficar logo acima de `BTN_Logout`. **Compile** + **Save**. Não precisa de Graph.

### 2.4.1 Saída com contagem (lista de personagens e logout)

- O servidor confere as **mesmas condições da troca de canal** (tabela "Regras da troca"): em combate, morto, instância, duelo, loja, troca, conjuração ou CC = recusa com a mensagem no chat.
- Ok = contagem de **10 s** (`zone.leave_countdown_sec` no `server.json`, 0–60). **Andar mais de 60 uu cancela** (`Leave Cancel Move Distance` no GameInstance).
- No fim da contagem o cliente pede de novo (o combate pode ter começado no meio). Só com o segundo Ok ele sai.
- Lista de personagens: conta, token e o canal escolhido no login continuam; a lista é recarregada e `Lvl_Character_Selection` abre.
- Fechar o jogo no meio não burla nada: o servidor segura o personagem no mundo até a marca de combate vencer (anti combat-log).

**HUD — texto da contagem (opcional):** em `WBP_PlayerHud` (parent `UmbraPlayerHudWidget`), adicione um **TextBlock** `TXT_LeaveCountdown` no centro, um pouco acima do meio da tela (âncora central, **Visibility = Collapsed**, fonte 16–18, com sombra). Sem ele, o aviso aparece só no chat (início e cancelamento).

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `TXT_LeaveCountdown` | `TextBlock` | Não | "Voltando à lista de personagens em N s (mova-se para cancelar)" |

### 2.4.2 Canal na HUD e na lista de amigos

**Minimapa:** em `WBP_Minimap` (parent `UmbraMinimapWidget`), adicione um **TextBlock** **`TXT_ChannelLabel`** logo abaixo (ou ao lado) de `TXT_MinimapTitle`, dentro da barra do título. Comece com **Visibility = Collapsed**. O C++ aplica estilo (fonte 10, cor do texto primário, sombra), escreve "Canal N" e esconde enquanto o canal for desconhecido. Se você entrou pela URL padrão, o minimapa pergunta à zone (141) a cada 5 s, até 6 vezes.

**Lista de amigos:** no WBP do slot de amigo (parent `UmbraFriendSlotWidget`), adicione um **TextBlock** **`Text_FriendChannel`** à direita do nome (fonte menor, cor secundária). Ele mostra "Canal N" para amigo online e some para offline. **Sem esse bind**, o C++ escreve "Nome · Canal N" no `Text_FriendName`, ou seja, já funciona sem mexer no WBP.

| Nome do bind | WBP | Tipo | Obrigatório | Função |
|--------------|-----|------|-------------|--------|
| `TXT_ChannelLabel` | `WBP_Minimap` | `TextBlock` | Não | "Canal N" do canal conectado |
| `Text_FriendChannel` | slot de amigo | `TextBlock` | Não | "Canal N" do amigo online |

O canal do amigo vem de `api/social/get_friend_list.php` (`channel_no`, `map_id`): presença do amigo num canal vivo e fora de troca. **Amigo que bloqueou você aparece sempre offline e sem canal** (mesma regra da lista de canais da zone).

### 2.5 Tela de canal do login — `WBP_EntryChannel`

Abre uma vez por login, **na própria tela de login** (`Lvl_TestAuth`): quando a conta e a lista de personagens chegam, o formulário some e a janela de canal aparece sobre o fundo do login. Só depois do **Entrar** o `Lvl_Character_Selection` carrega. Já está montado via MCP em `/Game/Widgets/UI/Channels/WBP_EntryChannel`, com **Parent Class** = `UmbraEntryChannelWidget`. Quem abre é o `UmbraLoginWidget` (`Entry Channel Screen Class`).

Se o parent voltar a ser `UserWidget` (ex.: asset recriado), a tela não abre e um warning aparece no Output Log; corrigir em **Class Settings** → **Parent Class** = `UmbraEntryChannelWidget` → **Compile** + **Save**.

Hierarquia:

```
RootCanvas (CanvasPanel)
  Border_Backdrop (tela inteira, preto 60%)   bloqueia cliques na seleção de personagem
  Border_Window (âncora central, 440×460)
    VB_Root
      Border_TitleBar > Text_WindowTitle "Escolha o canal"
      Border_Clear_Body (fill, padding 12) > VB_Body
        Text_EntryChannelStatus      ← bind   "Carregando canais..." / erro
        Border_Section_List (fill) > SB_EntryChannelScroll (ScrollBox)
          VB_EntryChannelList        ← bind   linhas montadas em C++
        HBox_Buttons
          BTN_CancelChannel          ← bind   > Text_CancelChannel "Voltar"
          Spacer_Buttons (fill)
          BTN_EnterChannel           ← bind   > Text_EnterChannel "Entrar"
```

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `VB_EntryChannelList` | `VerticalBox` (ou qualquer Panel) | Não | Uma linha por número: "Canal N · Vazio/Normal/Cheio/Lotado" (pior lotação entre os mapas) |
| `BTN_EnterChannel` | `Button` | Não | Guarda o número escolhido e abre a seleção de personagem (desabilitado até a lista chegar) |
| `BTN_CancelChannel` | `Button` | Não | Logout e recarrega a tela de login (formulário limpo) |
| `Text_EntryChannelStatus` | `TextBlock` | Não | "Carregando canais..." ou "Todos os canais estão lotados" |

Regras da tela (C++):
- Lista: `api/zone/list_world_channels.php` (só token). Canal ligado, `online` e com heartbeat de até 15 s; esvaziando não aparece.
- Já vem marcado o menos cheio. **Lotado** (faixa 3): linha desabilitada.
- **Sem canais** (banco sem `game_servers`, `-UmbraZone=`, erro do PHP) ou **timeout** de 8 s (`Load Timeout Sec`): a tela fecha sozinha, a seleção de personagem abre e o Jogar usa o menos cheio (ou a `ZoneUrl` padrão, se não houver canal).
- A escolha vale até o logout. Voltar da partida para a seleção de personagem não pergunta de novo.

**No Jogar** (sem tela): `SelectCharacter` → `api/zone/list_channels.php` do mapa do personagem → URL do canal (preso > número do login > menos cheio) → abre o level. Espera no máximo 6 s (`Play Channel Timeout Sec` no WBP do item); depois disso entra pela URL padrão.

**Mapa do personagem:** `players.current_zone = "Zone_<n>"` → mapa `n` (inclusive `Zone_0`, o padrão do dev na porta 8082). Sem número (ex.: `Tutorial`), vale o menor mapa com canal vivo.

---

## 3) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Janela de canais | `Source/UmbraEternumUE/UI/UmbraChannelSelectWidget.cpp` | Ao abrir pede a lista (141); monta as linhas; canal atual e lotado ficam desabilitados; clique pede a troca (143) com o motivo grupo/guilda/amigo quando houver; mostra o resultado (144) e fecha no sucesso |
| Abrir/fechar | `Source/UmbraEternumUE/UmbraEternumUEPlayerController.cpp` (`ToggleChannels`) | Abre pela pilha de janelas (`UmbraWindowManagerSubsystem`) |
| Menu ESC | `Source/UmbraEternumUE/UI/UmbraGameMenuWidget.cpp` (`OnChannelsClicked`) | Fecha o menu e chama `ToggleChannels` |
| Lista e troca | `Source/UmbraEternumUE/Core/UmbraGameInstanceChannels.cpp` | `RequestChannelList`, `RequestChannelSwitch`, parse do 142/144, anti-spam de 1 s, delegates `OnChannelListUpdated` / `OnChannelSwitchResult` |
| Ticket no 109 | `Core/UmbraGameInstance.cpp` (`SendZoneSessionAuth`) + `Network/WSBinaryBPFL.cpp` (`BuildSessionAuthNotifyWithTicket`) | O ticket do 144 vai uma vez só no próximo 109 e é descartado |
| Reconexão sem trocar de level | `Network/NetMovementClient.cpp` (`BeginChannelSwitch`) | Fecha o socket antigo **sem** diálogo de desconexão, sem sair do grupo e sem marcar offline; limpa jogadores/NPCs/companheiros do canal antigo e conecta no novo |
| URL segura | `UmbraGameInstanceChannels.cpp` (`IsAllowedChannelUrl`) | `wss://` só no **mesmo host** da `ZoneUrl` configurada (sempre) e `ws://` só em localhost/rede local (C17). Uma URL adulterada no banco não leva mais o JWT para outro servidor |
| Canal do login | `UmbraGameInstanceChannels.cpp` (`FetchLoginChannels`, `SetLoginChannelNo`) | Pede `api/zone/list_world_channels.php`, dispara `OnLoginChannelsLoaded` e guarda o número escolhido até o logout |
| Canal de entrada | `UmbraGameInstanceChannels.cpp` (`FetchEntryChannel`, `SelectEntryChannel`) | Depois do `SelectCharacter` chama `api/zone/list_channels.php` (`channels`, `preferred_server_id`, `held_server_id`) e grava a URL: preso > número do login > menos cheio. Com `-UmbraZone=` na linha de comando, não faz nada |
| Tela do login | `UI/UmbraEntryChannelWidget.cpp` + `UI/UmbraLoginWidget.cpp` (`TryOpenEntryChannelScreen`) | Quando a lista de personagens chega, o login esconde o formulário e abre a tela (Z 100) se ainda não houve escolha; a tela monta as linhas, marca o menos cheio, timeout de 8 s; **Entrar** abre `Lvl_Character_Selection`, **Voltar** faz logout e recarrega o login |
| Canal atual na HUD | `Core/UmbraGameInstanceChannels.cpp` (`SetCurrentChannelNo`, `OnCurrentChannelChanged`) + `UI/UmbraMinimapWidget.cpp` | Muda na entrada, no 142 (`isCurrent`) e **só quando a troca conclui** (antes mudava no 144, mesmo se o destino falhasse) |
| Canal dos amigos | `Core/UmbraGameInstance.cpp` (`GetFriendChannelNo`) + `UI/UmbraFriendSlotWidget.cpp` | Lê `channel_no` do `get_friend_list.php` |
| Saída com contagem | `Core/UmbraGameInstanceChannels.cpp` (`RequestLeaveWorld`, `ReturnToCharacterSelectLevel`) + `UI/UmbraGameMenuWidget.cpp` + `UI/UmbraPlayerHudWidget.cpp` | 145 início → contagem → 145 fim → sai. Mover cancela; timeout de resposta 5 s |
| Botão Jogar | `UI/UmbraCharacterItemWidget.cpp` (`HandlePlayClicked`) | Chama `SelectCharacter` e abre o level quando `OnEntryChannelsLoaded` chega (mínimo 0,2 s, máximo 6 s) |

> **Não** adicione lógica no Event Graph. Para hooks cosméticos (som ao trocar), use o delegate `OnChannelSwitchResult` do GameInstance só para som/animação.

**O que o servidor já faz:** trava de presença (um personagem carregado em um canal só, C02), barreira de gravação antes do ticket (C01), ticket de uso único de 30 s guardado só como hash (C04/C05), restauração de posição/HP/mana/buffs/DoTs/cooldowns e da marca de combate (C07/C12/C13), regras de troca (abaixo), checagem de `session_version` a cada 3 s (kick da sessão velha), presença segura por 10 s ao desconectar em combate (C06), trava de loot de chefe por conta (C08) e log em `security_events`.

### Regras da troca (servidor)

| Situação | Resultado (144) |
|----------|-----------------|
| Dano dado/recebido nos últimos 10 s | `InCombat` |
| Morto, em instância/dungeon, em duelo ou com desafio pendente, loja pessoal aberta, troca aberta, conjurando, sob CC | `Busy` |
| Menos de 60 s desde a última troca, ou mais de 10 trocas na hora (penalidade de 600 s) | `Cooldown` (com os segundos) |
| Destino acima do limite rígido, ou acima do suave sem grupo/guilda/amigo lá | `Full` |
| Destino offline, desligado, esvaziando ou com outro build | `TargetOffline` |

**Limites por client no servidor** (o do cliente não vale contra client modificado): 141 e 143 no máximo 1 a cada 1,5 s; 145 1 por segundo. O excedente é descartado em silêncio. O cliente espera 2 s entre pedidos de canal, então nunca bate no limite.

**Posição:** a zone grava a posição de quem andou mais de 50 uu a cada 3 s (`zone.position_autosave_sec`, mínimo 2) pela fila de gravação, só enquanto a presença for dela. O vendedor e a quest no PHP aceitam até ~90 m de diferença entre a posição do cliente e a do banco. O `api/character/update_position.php` foi desativado (aceitava posição do cliente = teleporte).

**Canal duplicado:** uma zone que sobe com mapa/canal que já tem heartbeat recente (menos de 15 s) **se recusa a subir**, em dev e em produção. Antes ela apagava a presença dos jogadores da zone viva (limpeza de órfãos), o que abria o mesmo personagem em dois canais. Depois de uma queda, espere 15 s antes de subir de novo.

---

## 4) Protocolo

Todos little-endian; strings = `u16` de tamanho + UTF-8.

### Opcode 109 (`SessionAuthNotify`) — campo trailing

| Campo | Tipo | Observação |
|-------|------|------------|
| `token` | `u16+utf8` (≤ 4096) | igual ao antigo |
| `ticket` | `u16+utf8` (64) | **trailing**. Hex minúsculo com 64 caracteres; qualquer outra coisa = login normal. Frame antigo = sem ticket |

### Opcode 141 (`ChannelListRequest`, cliente → zone)

Só o byte do opcode.

### Opcode 142 (`ChannelList`, zone → cliente)

| Campo | Tipo | Observação |
|-------|------|------------|
| `count` | `u16` | máx. 64 |
| × count: `serverId` | `u32` | |
| `channelNo` | `u16` | |
| `load` | `u8` | 0 vazio, 1 normal, 2 cheio, 3 lotado (nunca o CCU exato) |
| `flags` | `u8` | 0x01 grupo, 0x02 guilda, 0x04 amigo |
| `isCurrent` | `u8` | 1 = canal atual |

### Opcode 143 (`ChannelSwitchRequest`, cliente → zone)

| Campo | Tipo | Observação |
|-------|------|------------|
| `targetServerId` | `u32` | 0 = inválido |
| `reason` | `u8` | 0 lista, 1 grupo, 2 guilda, 3 amigo (desconhecido = lista; o servidor confere no banco) |

### Opcode 144 (`ChannelSwitchResult`, zone → cliente)

| Campo | Tipo | Observação |
|-------|------|------------|
| `status` | `u8` | 0 Ok, 1 InCombat, 2 Cooldown, 3 Full, 4 Busy, 5 TargetOffline, 6 Error |
| `cooldownSeconds` | `u16` | só em Cooldown |
| `url` | `u16+utf8` (≤ 256) | só em Ok |
| `ticket` | `u16+utf8` (64) | só em Ok |

### Opcode 145 (`LeaveCheckRequest`, cliente → zone)

| Campo | Tipo | Observação |
|-------|------|------------|
| `phase` | `u8` | 0 = início da contagem, 1 = fim (outro valor = frame ignorado) |

### Opcode 146 (`LeaveCheckResult`, zone → cliente)

| Campo | Tipo | Observação |
|-------|------|------------|
| `phase` | `u8` | eco do pedido |
| `status` | `u8` | mesmos valores do 144: 0 Ok, 1 InCombat, 4 Busy, 6 Error |
| `seconds` | `u16` | fase 0 Ok: contagem a cumprir; InCombat: segundos até a marca vencer |

Zone sem canais (sem banco ou `zone.channels_enabled=false`): responde Ok direto (não há marca de combate para conferir).

### Opcode 110 (`SessionRevokedNotify`) — motivos novos

| Motivo | Quando |
|--------|--------|
| 4 `ServerFull` | Canal lotado na entrada |
| 5 `CharacterBusy` | Personagem ainda carregado em outro canal (ex.: saiu em combate há menos de 10 s) |
| 6 `ChannelTransfer` | Sessão encerrada pela troca |

Servidor: `src/zone/MovementProtocol.hpp`, `src/zone/ChannelTransferService.cpp`, `src/zone/ChannelDirectory.cpp`, `src/zone/MovementServer.hpp`.
Cliente: `Core/UmbraGameInstanceChannels.cpp`, `Network/NetMovementClient.cpp` (forward do 142/144/146).

---

## 5) Manager — passo a passo

### Canais

1. Abrir **UmbraManager** → **Operação → Canais** → **Atualizar** (F5).
2. A grade mostra estado, jogadores (CCU exato, só no Manager), limites, portas, build e último heartbeat.
3. Selecionar um canal → ajustar **Limite suave** / **Limite rígido** / **Ligado** → **Salvar canal** (Ctrl+S). A zone aplica em até 5 s, sem reload.
4. **Esvaziar / voltar a aceitar**: para manutenção. O canal some da lista e não aceita entradas novas; quem está dentro continua até trocar ou sair.
5. **Subir canal** (card no topo): **Mapa** + **Canal** → **Subir**. O Manager roda `zone_server.exe --map N --channel C` na pasta do build **desta máquina** (canal 1 usa a forma antiga `zone_server.exe N`). Portas: WS `8082 + mapa + (canal − 1) × 100`, admin `9102 + o mesmo`. Em dev a zone se cadastra sozinha; em ~3 s a linha aparece na grade com **Processo = rodando (PID n)**.
6. **Iniciar / Parar** (painel do canal selecionado):
   - **Iniciar** sobe a zone daquele canal (canal desligado não sobe: marque **Ligado** e salve antes).
   - **Parar** manda `shutdown` pelo canal admin: a zone salva e libera os jogadores e sai. Se não sair em 12 s (ou sem admin conectado), o processo é encerrado à força. Com jogadores dentro, pede confirmação.
7. Todo canal desta máquina listado na grade vira serviço do Manager (card no Dashboard, linha em Serviços, aba de log, conexão admin), então os `reload_*` depois de salvar NPC/skill/loot chegam em **todos** os canais. Os dois processos gravam no mesmo `logs/zone_server.log`.

> Produção (Linux): o Manager não sobe processo remoto. Use `systemctl start umbra-zone@<mapa>-<canal>` (§8); a coluna **Processo** mostra "—" para canal de outra máquina.

### Segurança

1. **Operação → Segurança** → filtrar por tipo, conta e horas → **Atualizar**.

| Tipo | Significado |
|------|-------------|
| `switch_denied` | Troca negada (motivo no detalhe) |
| `ticket_invalid` | Ticket inexistente ou de outra conta (possível reuso/roubo) |
| `ticket_rejected` | Ticket válido recusado na chegada (destino errado, sessão velha, presença) |
| `ticket_full` | Destino lotou entre o ticket e a chegada |
| `boss_lockout` | Conta passou do limite de loot do chefe no período |

### Trava de loot de chefe

1. **Conteúdo → NPCs** → editar o template do chefe.
2. **Trava de loot (h, 0 = sem)** = ex. `24`; **Loots por conta na janela** = ex. `1`.
3. **Salvar**. O Manager manda `reload_npc_instances` e `reload_loot` para as zones.

O período é fixo (ex.: 24 h = blocos de 24 h desde a época Unix), contado por **conta** em todos os canais. Passou do limite: o corpo não abre loot, mas o EXP vale.

---

## 6) QA (PIE)

PIE com **Number of Players ≥ 2**, zones `--map 1 --channel 1` e `--map 1 --channel 2` rodando.

| Cenário | Esperado |
|---------|----------|
| Login | "Escolha o canal" aparece ainda no fundo do login, com 2 linhas e a menos cheia em dourado; a seleção de personagem só carrega depois do **Entrar** |
| Escolher o canal 2 → **Entrar** → **Jogar** | Seleção de personagem abre; o level carrega já no canal 2 (ESC → Canais mostra "Canal atual: 2") |
| **Voltar** na tela de canal | Logout; formulário de login limpo de novo |
| Sair da partida para a seleção de personagem | Não pergunta o canal de novo |
| Só a zone do canal 1 rodando | Só uma linha; Entrar e Jogar funcionam |
| Banco sem `game_servers` ou PHP fora do ar | A tela some sozinha (na hora ou em 8 s); Jogar entra pela URL padrão |
| Escolher canal 2, fechar o jogo em combate no canal 1 e entrar em < 10 s | Vai para o canal 1 (onde o personagem está preso), não para o 2 |
| Personagem com `current_zone = Zone_0` | A tela lista os canais do mapa 0 (não do mapa 1) |
| ESC → **Canais** | Janela abre com 2 linhas, a atual em dourado e desabilitada |
| P1 clica no canal 2 | "Trocando de canal...", janela fecha, P1 some para P2 e reaparece no mesmo lugar, sem tela de desconexão |
| P2 troca para o canal 2 | Os dois se veem de novo |
| Trocar com dano nos últimos 10 s | "Você está em combate..." |
| Trocar duas vezes seguidas | "Aguarde N s para trocar de canal de novo." |
| Trocar com buff de 5 min e skill em cooldown | Mesmos tempos restantes no canal novo; HP/mana iguais (não enche) |
| Trocar durante duelo, loja aberta ou instância | Mensagem de "Não dá para trocar de canal agora" |
| Manager: **Subir canal** mapa 0, canal 2 | Linha nova "Mapa 0 · Canal 2", online, Processo rodando, porta 8182; card "Zone 0 · Canal 2" no Dashboard com Admin OK |
| Manager: **Parar** o canal 2 com P1 dentro | Confirmação; P1 cai; linha fica offline/sem heartbeat; P1 entra de novo sem "personagem ainda em outro canal" |
| Manager: **Esvaziar** o canal 2 | Some da lista em até 5 s; quem está lá continua |
| Manager: limite rígido do canal 2 = jogadores atuais | Linha "Lotado", desabilitada |
| Chefe com trava 24 h / 1 kill: matar no canal 1 e no canal 2 | Loot só na primeira; `boss_lockout` na aba Segurança |
| Cliente antigo (sem ticket no 109) | Entra normal pelo login |
| Fechar o jogo em combate e entrar em < 10 s | Desconectado com "personagem ainda em outro canal"; depois de 10 s entra |
| Menu ESC → **Lista de personagens**, parado | Contagem de 10 s na HUD (ou aviso no chat); abre a seleção sem pedir login; o canal do login continua valendo |
| Mesma coisa, andando durante a contagem | "Saída cancelada: você se moveu." |
| Atacar um NPC e logo pedir a lista / logout | "Você está em combate. Aguarde N s para sair." |
| Começar a contagem e tomar dano no meio | No fim da contagem a zone recusa (InCombat) e você fica no mundo |
| Minimapa | "Canal 1"; trocar para o canal 2 → "Canal 2" só depois de conectar no destino |
| Lista de amigos (player B online no canal 2) | "Canal 2" ao lado do nome de B; offline sem canal |
| B bloqueia A | Na lista de A, B aparece offline e sem canal |
| Subir a mesma zone duas vezes (Manager "Subir" 2×) | A segunda recusa no log ("já está rodando"); os jogadores da primeira seguem normais |

Logs esperados:
- Zone: `[ChannelDirectory] canal registrado: server_id=`, `[ChannelTransfer]` na troca.
- UE: `[UmbraGameInstance] 143 enviado`, `[UmbraGameInstance] 144 Ok: trocando para`, `[NetMovementClient] Troca de canal: fechando socket atual`, `SessionAuthNotify (109) enviado`.

---

## 7) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Zone não sobe: "mapa X canal Y já está rodando" | Outra zone desse canal com heartbeat recente | Parar a outra; após queda, esperar 15 s |
| Botão "Lista de personagens" não aparece | `BTN_CharacterList` não existe no `WBP_GameMenu` | §2.4 (duplicar `BTN_Channels`) |
| Contagem não aparece na tela | Falta `TXT_LeaveCountdown` no HUD | §2.4.1; o chat mostra início e cancelamento |
| "O servidor não respondeu" ao sair | Zone antiga (sem o 145) | Recompilar e reiniciar o `zone_server` |
| Rótulo do canal não aparece | Falta `TXT_ChannelLabel` no `WBP_Minimap`, ou canal ainda 0 | §2.4.2 |
| Janela vazia: "Nenhum outro canal disponível." | Só um canal vivo, ou heartbeat parado | Manager → Canais: ver "Último heartbeat"; subir a outra zone |
| Zone não sobe: `não cadastrado em game_servers` | Produção sem a linha do canal | `INSERT` do §1 |
| Zone não sobe: `está desativado (enabled=0)` | Canal desligado no Manager | Ligar e reiniciar |
| Zone não sobe: `exige zone.public_url_template com wss://` | Produção com URL `ws://` | Ajustar `public_url_template` |
| 144 Ok mas o cliente cai com "Não foi possível trocar" | URL recusada pelo cliente (`ws://` remoto ou host diferente da `ZoneUrl` `wss://`) | Conferir `public_url_template` e a `ZoneUrl` do ini |
| Troca sempre `TargetOffline` | Destino esvaziando, desligado, sem heartbeat ou com outro `build_version` | Manager → Canais |
| Economia (inventário, loja) responde 409 "trocando de canal" | `transfer_state` preso (crash da zone no meio da troca) | Entrar no jogo de novo: com `saving` há mais de 60 s (ou `released` há mais de 35 s), a zone retoma a presença no login e volta para `none` |
| `BTN_Channels` não faz nada | Nome do bind diferente ou `WBP_Channels` fora do caminho padrão | Conferir o nome; preencher **Channels Widget Class** no PlayerController |
| Linhas sem estilo | `DA_UmbraUIStyle` ausente | Normal: valem os padrões do design system |
| Tela de canal vazia / nenhuma linha | Nenhum canal ligado, `online` e com heartbeat recente | Manager → **Canais**: "Ligado" marcado e heartbeat atualizando; zone rodando |
| Login vai direto para a seleção, sem tela de canal | `WBP_EntryChannel` com parent errado ou fora do caminho padrão (warning `[UmbraLoginWidget]` no log) | Parent `UmbraEntryChannelWidget`; caminho padrão ou **Entry Channel Screen Class** no WBP de login |
| Editor crasha no PIE ao entrar no level: `Fatal world leaks ... TransBuffer ... REINST_WBP_EntryChannel_C` | Instância do preview do WBP ficou presa no histórico de undo depois da troca de parent (só no editor) | Fechar e abrir o editor de novo; não é bug do jogo |
| Jogar não vai para o canal escolhido | Número não existe no mapa do personagem, está lotado, ou o personagem está preso em outro canal (log `Canal N indisponível`) | Normal; conferir os canais do mapa no Manager |
| PHP sem `list_world_channels.php` ou com mapa errado | WAMP desatualizado | `scripts_main\sync_umbra_api_to_wamp.bat` |

## 8) Deploy (Linux)

- `deploy/linux/umbra-zone@.service` + `deploy/linux/umbra-zone-start.sh`: uma instância por canal, `umbra-zone@<mapa>-<canal>` (ex.: `sudo systemctl enable --now umbra-zone@1-1 umbra-zone@1-2`). Parada com SIGTERM: a zone salva e marca o canal offline.
- `deploy/linux/gen_caddy_zones.sh`: gera `/etc/caddy/umbra_zones.caddy` (um bloco `/z/<server_id>` por canal) a partir de `game_servers`. O `Caddyfile.example` importa esse arquivo. Rodar de novo ao criar canal.
- `config/server.production.json.example`: chaves `channels_enabled`, `public_url_template` (`wss://<domínio>/z/{server_id}`), `internal_host`, `build_version`.

## 9) Fora da Fase 1 (decidido)

- **"Chefe só no canal 1"**: não entrou; a trava de loot por conta cobre o farm entre canais (C08).
- **Corpo no mundo por 10 s ao desconectar em combate**: substituído pela presença presa por 10 s (o personagem não entra em outro canal antes disso).
- **Lista de canais no `login.php`**: substituída por `api/zone/list_world_channels.php` (tela do login) + `api/zone/list_channels.php` (no Jogar).
- **Chat entre canais**: Fase 2 (World). Hoje grupo, guilda e sussurro valem dentro do canal.

## 10) Referência de código

- Servidor: `src/zone/ChannelDirectory.{hpp,cpp}`, `src/zone/ChannelTransferService.{hpp,cpp}`, `src/zone/MovementServer.hpp` (`setPresenceHooks`, `detachPlayerForTransfer`), `src/zone/MovementSessionAuth.hpp`, `src/zone/CombatCoreEngine.cpp` (`enqueuePlayerBarrier`, `exportSkillCooldownsJson`), `src/zone/LootService.cpp` (`isLootLockedOut`), `src/zone/main_zone.cpp` (`--map/--channel`), `src/database/MySQLConnector.cpp` (`executePreparedTransaction`)
- Testes: `tests/test_channels.cpp` (`ChannelTests` no ctest)
- Cliente: `Core/UmbraGameInstanceChannels.cpp`, `Data/UmbraChannelTypes.h`, `UI/UmbraChannelSelectWidget.{h,cpp}`, `UI/UmbraEntryChannelWidget.{h,cpp}`, `UI/UmbraLoginWidget.cpp`, `UI/UmbraCharacterItemWidget.cpp`, `Network/NetMovementClient.cpp`, `Network/WSBinaryBPFL.cpp`
- PHP: `api/zone/list_world_channels.php`, `api/zone/list_channels.php`, `helpers/presence_helper.php`, `api/admin/list_game_servers.php`, `api/admin/update_game_server.php`, `api/admin/list_security_events.php`
- SQL: `www/umbra_api/scripts/create_game_servers.sql` e os outros do topo
- Manager: `ViewModels/MainViewModel.Channels.cs` (subir/parar), `Services/ProcessManagerService.cs` (`ParseZoneArgs`), `Services/AppConfig.cs` (`BuildZoneChannelDefinition`), `Views/Operations/ChannelsView.xaml`, `Views/Operations/SecurityEventsView.xaml`, `Models/GameServerRow.cs`

**Fim do guia.**
