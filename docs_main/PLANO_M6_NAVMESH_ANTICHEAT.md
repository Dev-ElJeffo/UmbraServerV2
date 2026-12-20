# PLANO — M6: anti-cheat de colisão pela navmesh

Status: **plano aprovado para salvar em 2026-12-15; implementação ainda não começou.** Fase do plano de movimentação (`GUIA_MOVIMENTACAO_REDE_UE561.md`). Branch `feat/movement-netcode`.

## Contexto (hoje)

- **O que a zone já barra** (`MovementServer::handleMoveUpdate`, `src/zone/MovementServer.hpp` ~2670): velocidade (`tsMs`), orçamento de distância (relógio da zone), teleporte, coordenada inválida e travas de deslize/respawn.
- **O que passa:** a zone não sabe de **paredes**. Noclip, ou `ghost`/`fly` no PIE, atravessa parede, entra em sala fechada e anda no ar, sempre dentro da velocidade.
- **O que já existe para aproveitar:**
  - `NavMeshService`, com consultas thread-safe: `hasLineOfSight`, `findPath`, `nearestPoint`, `groundZ`;
  - malhas em `data/navmesh` (Tutorial, Arena_Ring01, Arena_Coliseum01);
  - o resolver camada → level + offset (`ZoneServer.cpp` ~535, usado pelos mobs N2 e bots D2).
- A malha usa raio 42 e meia-altura 96, as mesmas medidas da cápsula do jogador.

## Checagens (cada move aceito pelas regras atuais)

| Checagem | Regra | Pega |
|----------|-------|------|
| **Parede** | A reta último ponto aceito → novo sai da malha (`hasLineOfSight`) **e** o `findPath` é parcial ou > reta × 1,5 + 150 uu | Noclip através de parede, sala fechada |
| **Fora da malha** | No chão (`isInAir = 0`), o `nearestPoint` está a mais de 60 uu na horizontal, ou o Z fica fora de chão + 96 ± 150. Só conta com sequência ≥ 1 s | Andar no ar/dentro de geometria |
| **Ar e pouso** | No ar, sem checar parede. No pouso, o ponto precisa estar na malha e ser alcançável pela malha a partir da decolagem. Mais de 3 s seguidos no ar = suspeita de `fly` | Voo, pulo para área inalcançável |

- **Por que o `findPath` só depois da reta:** a malha é erodida e voxelizada (célula de 25), e cortar uma quina faria a reta falhar. O `findPath` raramente roda.
- **Isentos:**
  - 1º move e move que fecha uma trava (dash/147/respawn/teleporte);
  - level sem `.navgeo` (`nav_skipped`);
  - bots (não passam por `handleMoveUpdate`).

## Modos: `navmesh.player_check`

| Modo | Efeito |
|------|--------|
| `off` | Nada |
| `log` (padrão no M6a) | Aceita; conta e loga (com limite de frequência) o que seria recusado: posições, motivo, level |
| `enforce` | Recusa. Depois de 3 recusas em 250 ms (regra do M2), manda o 123 `reason = 1` para o **último ponto válido** (o cliente do M3 desliza até 250 uu) |

Comando admin novo para trocar sem reiniciar: `nav_player_check {"mode":"log"}`. Sem argumento, mostra o modo atual.

## Entregas

- **M6a:** tudo acima, em `log`. O usuário joga 10–15 min (Tutorial: pedras, escadas, rampas, pulos, props, bordas do volume; e as arenas). O Claude lê o `move_stats` e o log.
- **M6b:** ajuste de tolerâncias ou correção da malha conforme os dados; padrão → `enforce`; QA com `ghost`/`fly`.

## Diagnóstico (`move_stats`)

- **Contagem:** `nav_checks`, `nav_wall`, `nav_offmesh`, `nav_air`, `nav_skipped`, `nav_corr`.
- **Custo:** `nav_us_avg`, `nav_us_max`.

## Custo e threads

- **Custo:** um `hasLineOfSight` por move (µs). O `nearestPoint` só no chão; o `findPath` só quando a reta falha ou no pouso.
- **Threads:** o resolver lê canais e instâncias, que têm outros mutexes, então é chamado **fora** do `mu_`, num cache por camada renovado a cada 1 s (como a IA). O Detour usa um objeto de consulta por thread (modelo do N2).

## Sem mudança

Protocolo, cliente UE, PHP e Manager não mudam. O 123 `reason = 1` já existe, e o último opcode continua sendo o **160**.

## Arquivos

| Camada | Arquivo |
|--------|---------|
| Zone | `src/zone/nav/PlayerNavCheck.{hpp,cpp}` (novo), `src/zone/MovementServer.hpp`, `src/zone/ZoneServer.cpp`, `src/admin/ServiceAdminRegister.cpp`, `CMakeLists.txt` |
| Testes | `tests/test_navmesh.cpp`, no chão 20 × 20 m com o rio. Casos: andar normal ok; atravessar o rio = parede; cortar quina ok; parado no rio = fora da malha; pouso alcançável ok; pouso inalcançável = ar |
| Config | `config/server.json.example` (`navmesh.player_check`). O `server.json` real fica intocado; o padrão vem do código |
| Docs | `GUIA_MOVIMENTACAO_REDE_UE561.md` §12 e uma referência em `GUIA_NAVMESH_UE561.md` |

## QA

**M6a (`log`):** jogar normalmente; `nav_wall` e `nav_offmesh` devem ficar perto de 0. O que aparecer → print e leitura das posições no log.

**M6b (`enforce`), PIE com 2 players:**
- `ghost` contra parede: volta em ~0,3 s com deslize, e o outro client não o vê atravessar;
- `fly` por 3 s: volta ao chão;
- pular a cerca: passa;
- dash na parede: como no M3;
- trocar para `log`: só conta.

## Riscos

| Risco | Tratamento |
|-------|------------|
| Lugar andável sem malha (pedra, caixote, degrau > 45, fora do volume) | `log` primeiro + sequência de 1 s + tolerância de 60 uu; o M6b corrige malha ou tolerância |
| Malha velha depois de mexer no level | Exportar de novo + `reload_navmesh` (sintoma no guia) |
| Pulo legítimo sobre obstáculo | Parede não é checada no ar; só o pouso alcançável |
