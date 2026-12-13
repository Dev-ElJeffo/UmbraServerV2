# GUIA — Admin TCP: handshake com desafio, Manager remoto e `reload_exp_zones` (UE 5.6.1)

Este guia cobre o canal admin TCP entre o UmbraManager e os servidores: Auth, World, Gateway e zones.

- **O que o C++ já resolve:** o desafio do handshake (nonce emitido pelo servidor), a recarga das zonas de EXP sem reiniciar a zone e a recusa de escutar fora do loopback sem opt-in.
- **O que fica com você:** a config, o túnel e o QA.
- **Não há nada no Editor UE:** a feature não toca o cliente.

## Objetivo

- **Handshake com desafio:** o servidor entrega um nonce de uso único, e o HMAC do Manager passa a assinar `server_nonce:nonce`. Um handshake capturado na rede deixa de servir para outra conexão.
- **Comando admin novo `reload_exp_zones`:** depois de salvar uma zona de EXP no Manager, as zones recarregam a tabela `exp_zones` sem reiniciar.
- **Manager remoto:** fica documentado o caminho seguro, por túnel SSH ou VPN, mantendo o admin no loopback.
- **Protocolo:** nenhum opcode WS muda. O UE não é afetado. Só muda o protocolo admin TCP (4 bytes LE + JSON), e de forma compatível.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `admin.bind_host` | `config/server.json` | Interface do admin. O padrão é `127.0.0.1`. Fora do loopback, exige `allow_remote` |
| `admin.allow_remote` | `config/server.json` | `false` (padrão): força `127.0.0.1` mesmo que o `bind_host` diga outra coisa |
| `admin.allow_legacy_handshake` | `config/server.json` | Aceita o handshake antigo, sem desafio. O padrão é `true`, exceto com `environment = "production"` |
| `admin.shared_secret` | `config/server.json` + `admin_secret` do Manager | Precisa ser igual nos dois lados. Em produção, menos de 32 caracteres desliga o canal |

Não há SQL nesta feature.

---

## 0) Pré-requisitos

1. **Parar as zones e o world** e recompilar:
   ```bat
   cd D:\UmbraServerV2\build
   cmake --build . --config Release --target zone_server world_server umbra_server
   ```
   Com o processo rodando, o link falha com `LNK1104`.
2. Subir de novo pelo Manager (**Servidores → Start All**).
3. Manager recompilado (`dotnet build tools/UmbraManagerWpf/UmbraManager.sln`) ou reempacotado com `package_umbra_manager.bat`.

Atualize primeiro o servidor ou primeiro o Manager; os dois funcionam (ver §3).

---

## 1) Handshake novo

```
Manager                                   Servidor (AdminServer)
  │  {"type":"hello"}                        │
  │ ───────────────────────────────────────► │ gera nonce (RAND_bytes, 16 bytes → 32 hex)
  │  {"type":"challenge","nonce":"<S>"}      │ guarda na conexão (uso único)
  │ ◄─────────────────────────────────────── │
  │  {"type":"handshake","nonce":"<C>",      │
  │   "server_nonce":"<S>",                  │
  │   "hmac":HMAC-SHA256(secret,"<S>:<C>")}  │ confere S == guardado, consome, confere HMAC
  │ ───────────────────────────────────────► │
  │  {"success":true,...}                    │
  │ ◄─────────────────────────────────────── │
```

- **HMAC:** em hex minúsculo, igual nos dois lados (`AdminCrypto::hmacSha256Hex` e `AdminClient.ComputeHmacHex`).
- **Legado:** `handshake` sem `server_nonce` assina só `<C>`. É aceito apenas com `admin.allow_legacy_handshake = true`, e o set de replay de nonces continua valendo.
- **Desafio consumido:** o desafio vale uma única vez. Repetir o mesmo `server_nonce` na conexão falha.

### Produção

Com tudo atualizado (servidores **e** Manager), desligue o legado:

```json
"environment": "production",
"admin": { "allow_legacy_handshake": false }
```

Com `environment = "production"`, o padrão já é `false`.

---

## 2) Manager remoto (túnel SSH / VPN)

O canal admin **não tem criptografia**: só o handshake é autenticado, e os comandos depois dele vão em texto. Por isso:

- **Não** abra o admin para a internet. Mantenha `admin.bind_host = "127.0.0.1"` e `admin.allow_remote = false`.
- O Manager sempre conecta em `127.0.0.1:<porta admin>`. Para administrar um servidor remoto, encaminhe as **mesmas portas** por túnel:

```bat
ssh -N -L 9100:127.0.0.1:9100 -L 9101:127.0.0.1:9101 -L 9104:127.0.0.1:9104 ^
    -L 9103:127.0.0.1:9103 -L 9105:127.0.0.1:9105 usuario@servidor
```

Ajuste a lista ao seu `server.json`:

| Serviço | Porta admin padrão |
|---------|--------------------|
| Auth | 9100 |
| World | 9101 |
| Zone N | 9102 + N |
| Gateway | 9104 |

> **Conflito conhecido:** a zone 2 e o gateway usam a mesma porta 9104. Com 3 ou mais zones, mude `admin.gateway_port`.

- **VPN (WireGuard/Tailscale):** se preferir VPN, use `admin.bind_host = <IP da VPN>` e `admin.allow_remote = true`, e libere a porta no firewall **só** para a interface da VPN. O log avisa `Canal sem criptografia` ao subir; isso é esperado.
- **Mesmo segredo:** o `admin_secret` do Manager precisa ser igual ao `admin.shared_secret` do servidor.

---

## 3) Compatibilidade de versões

| Manager | Servidor | Resultado |
|---------|----------|-----------|
| novo | novo | `hello` → `challenge` → handshake com desafio |
| novo | antigo | O servidor responde `handshake required` e fecha. O Manager reconecta **uma vez** no modo legado |
| antigo | novo | Handshake legado: aceito se `allow_legacy_handshake = true`, recusado em produção |
| antigo | antigo | Sem mudança |

---

## 4) `reload_exp_zones`

- **Quando roda:** o Manager envia o comando para todas as zones conectadas ao salvar em **Zonas de EXP**. O status mostra o resumo, por exemplo `reload_exp_zones em 2/2 zone(s).`
- **Na zone:** o comando só marca um pedido atômico. O `ExpZoneManager::tick` recarrega a tabela no próximo tick, na thread do jogo (sem corrida com o admin), e zera os cooldowns por player.
- **Resposta do comando:**

  ```json
  { "ok": true, "scheduled": true, "loaded_before": 3, "message": "recarga agendada para o próximo tick", "zone_id": 1 }
  ```

- **Zone sem MySQL:** a resposta vem `ok: false` com `ExpZoneManager indisponível (zone sem MySQL?)`.
- **Mesmo helper para tudo:** todos os saves com reload na zone passam por `ReloadZonesAfterEditAsync`, em `MainViewModel.ZoneReload.cs`. Falhas vão para o console GM e para o `Audit.Log("zone_reload")`.

---

## 5) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Desafio | `src/admin/AdminServer.cpp` (`handleFrame`, `handleHandshake`) | Responde `hello` com `challenge`; consome o nonce e compara em tempo constante |
| Nonce forte | `src/admin/AdminCrypto.cpp` (`generateNonce`) | `RAND_bytes` (OpenSSL), com fallback |
| Flag de legado | `src/admin/AdminBootstrap.hpp` | `admin.allow_legacy_handshake` (padrão por ambiente) |
| Reload EXP | `src/admin/ServiceAdminRegister.cpp`, `src/zone/ExpZoneManager.*` | Pedido atômico aplicado no tick |
| Manager | `Services/AdminClient.cs` | `hello` → `challenge` → handshake, com fallback legado automático |

---

## 6) QA

Pré: servidores e Manager recompilados, 2 zones de pé.

| # | Passo | Esperado |
|---|-------|----------|
| 1 | Abrir o Manager | Todos os serviços **conectados** em até 5 s. Nenhum `Admin handshake failed` no log dos serviços |
| 2 | Abrir a aba **Zonas de EXP**, mudar o `tick_interval_sec` de uma zona de 5 para 3 e salvar | Status `reload_exp_zones em 2/2 zone(s).` Nada de erro no console GM |
| 3 | PIE com 2 players dentro da zona do passo 2, cronometrar 30 s | ~10 ganhos de EXP por player (antes: ~6). Sem reiniciar a zone |
| 4 | Parar o MySQL e subir 1 zone; salvar uma zona de EXP | Console GM: `ExpZoneManager indisponível (zone sem MySQL?)` para essa zone; as outras OK |
| 5 | Pôr `allow_legacy_handshake=false`, reiniciar a zone 1 e abrir um Manager **antigo** | O Manager antigo não autentica na zone 1. O novo autentica |
| 6 | Pôr `bind_host="0.0.0.0"` sem `allow_remote` e subir | Log `critical` (`... usando 127.0.0.1`); `netstat -ano \| findstr 9103` mostra só `127.0.0.1` |
| 7 | Túnel SSH do §2, com o Manager em outra máquina | Conecta e lista players como no local |

## 7) Problemas comuns

| Sintoma | Causa | Ação |
|---------|-------|------|
| `LNK1104` no build | `zone_server.exe`/`world_server.exe` em execução | Parar os serviços pelo Manager e recompilar |
| Manager não autentica e o log diz `handshake legado desligado` | Manager antigo com `allow_legacy_handshake=false` | Atualizar o Manager |
| Log `Admin handshake failed (bad HMAC)` | Segredo diferente entre o Manager e o `server.json` | Igualar `admin_secret` e `admin.shared_secret` |
| Status `reload_exp_zones em 0/2 zone(s).` depois de salvar EXP | Zones sem o build novo (`unknown command: reload_exp_zones`) | Recompilar e reiniciar as zones |
| Manager remoto não conecta | Túnel sem todas as portas, ou porta 9104 em conflito | Conferir a tabela de portas do §2 |
