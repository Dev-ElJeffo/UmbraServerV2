# GUIA — Telas de carregamento (UE 5.6.1)

Há uma tela de carregamento do login para a lista de personagens, da lista para o mundo (e na volta) e na entrada da arena e das instâncias. **O C++ já faz tudo**: não há WBP obrigatório nem lógica no Graph. O usuário só põe, se quiser, uma imagem de fundo e um logo.

## Objetivo

- O jogador não vê mais a tela congelada durante o `OpenLevel`, nem o mundo chegando cru (zone conectando, chão sem colisão, landscape baixando, HUD montando aos poucos).
- A tela mostra a **etapa** ("Conectando ao servidor…", "Carregando personagem…", "Carregando o mundo…", "Preparando a interface…", "Quase lá…") e uma **dica** sorteada.
- Nenhum opcode muda. O sinal usado é o envio do **109** (SessionAuthNotify).

---

## 0) Pré-requisitos

1. Rebuild do módulo `UmbraEternumUE`: o `Build.cs` ganhou o módulo **MoviePlayer**, então é preciso **fechar o editor e compilar** (o Live Coding não pega módulo novo).
2. Nada no Manager e nada de SQL.

**Assets opcionais:**

| Asset | Path | Uso |
|-------|------|-----|
| Fundo | `/Game/Widgets/UI/Loading/T_Loading_Background` | Imagem esticada na tela inteira; sem ela fica a cor sólida (quase preta) |
| Logo | `/Game/Widgets/UI/Loading/T_Loading_Logo` | Centro, acima da etapa, com altura máxima de 160 px |

Para importar: **Content Browser** → criar a pasta `Widgets/UI/Loading` → arrastar o PNG → renomear **exatamente** para `T_Loading_Background` / `T_Loading_Logo` → **Texture Group** = **UI**, **Compression** = **UserInterface2D (RGBA)**, **Never Stream** = ligado → **Save**.

---

## 1) Designer (opcional)

A tela é montada em C++ (`UUmbraLoadingCoverWidget`). Para trocar o layout, crie um WBP filho com parent `UmbraLoadingCoverWidget`. Ele só é usado se passar a ser referenciado no C++ (hoje o C++ cria a classe base), então só faça isso se quiser outro layout e avise para trocarmos a classe.

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `Border_Cover` | `UBorder` | Não | Cor sólida de fundo |
| `Image_Background` | `UImage` | Não | Recebe `T_Loading_Background` |
| `Image_Logo` | `UImage` | Não | Recebe `T_Loading_Logo` |
| `Text_Cover` | `UTextBlock` | Não | Etapa atual |
| `Text_Tip` | `UTextBlock` | Não | Dica sorteada |

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| `BeginLoadingTravel(Kind)` | `Core/UmbraGameInstanceInstances.cpp` | Chamado logo antes do `OpenLevel`. Sorteia a dica, prepara o MoviePlayer e cobre o level atual |
| Camada 1: MoviePlayer | idem (`SetupMoviePlayerLoadingScreen`) | Tela Slate (fundo, logo, "Carregando…", dica) durante a carga bloqueante. **Só fora do editor** (Standalone ou jogo empacotado); no PIE o MoviePlayer é nulo |
| Camada 2: `UUmbraLoadingCoverWidget` | `UI/UmbraLoadingCoverWidget.*` | No `PostLoadMapWithWorld` do level novo, cobre a tela (`AddToViewport(1000)`) e consulta a cada 0,2 s se o destino está pronto |
| Pronto: lista de personagens | `GetLoadingTravelStep` | Sem carga assíncrona e sem streaming pendente. Teto de 10 s |
| Pronto: mundo | `GetLoadingTravelStep` | 109 enviado → pawn existe → streaming (World Partition e níveis) completo → chão abaixo do pawn → `WBP_PlayerHUD` no viewport. Depois espera mais 0,6 s ("Quase lá…") para as texturas assentarem. Teto de 20 s, com aviso no log mostrando a etapa que travou |
| HUD sem Level Blueprint | `PollLoadingTravelReady` | Depois de 3 s, cria o `WBP_PlayerHUD` pelo C++ |
| Pontos de entrada | `UmbraLoginWidget.cpp` (login → lista), `UmbraCharacterItemWidget.cpp` (lista → mundo), `UmbraGameInstanceChannels.cpp` (mundo → lista; viagem para `Lvl_Arena_*`) | Cada um chama `BeginLoadingTravel` (a arena só usa o MoviePlayer e a tela da H5.5) |
| Instância (135) | `SetLocalPawnFrozen` | A tela da instância continua até o pawn ser posto na entrada, mesmo que a espera do mundo termine antes |

> **Não** adicione lógica no Event Graph.

---

## 4) QA

**PIE (camada 2):**

1. Login → **Entrar** → tela "Carregando…"/"Carregando personagens…" até a lista aparecer com os modelos.
2. Escolher o personagem → **Jogar** → as etapas passam por "Conectando ao servidor…" → "Carregando o mundo…" → "Quase lá…". Ao sumir, o personagem já está no chão, com a HUD inteira e os NPCs por perto.
3. Menu → **Trocar personagem** → tela até a lista voltar.
4. Arena e dungeon: a tela continua como na H5.5, agora com dica/logo quando houver.
5. PIE com 2 players: o 2º client também passa pela tela, sem ficar preso.

**Standalone (camada 1):** botão direito no `.uproject` → **Launch game** (ou **Play → Standalone Game**). A tela não pode congelar na imagem anterior durante o `OpenLevel`.

| Sintoma | Causa | Ação |
|---------|-------|------|
| A tela some só depois de 20 s | Uma etapa nunca ficou pronta | Output Log: `Tela de carregamento: teto de 20 s atingido (etapa: …)` mostra qual etapa travou |
| Fica em "Conectando ao servidor…" | A zone não subiu ou o WS não conectou (109 não saiu) | Conferir a zone e o `NetMovementClient` no level |
| Fica em "Carregando o mundo…" | Sem colisão abaixo do pawn (spawn fora do landscape) ou streaming parado | Conferir a posição salva do personagem e o World Partition |
| Sem fundo e sem logo | Assets ausentes ou com outro nome | Path e nome exatos da §0; o log mostra `fundo=sim/não logo=sim/não` |
| No PIE não aparece imagem durante a carga | Normal: o MoviePlayer não roda no editor | Testar em Standalone |
