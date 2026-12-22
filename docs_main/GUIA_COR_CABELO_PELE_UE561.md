# GUIA — Cor do cabelo e tom de pele (UE 5.6.1)

Na criação do personagem, o jogador escolhe a cor do cabelo e o tom de pele em amostras coloridas. As cores ficam salvas em `players` e todo mundo vê as mesmas cores, pelo opcode **4**. **O C++ já resolve tudo**: monta as amostras, atualiza o preview, envia as cores para a API, aplica o material e sincroniza com os outros jogadores. No WBP você só coloca dois `WrapBox`.

## Objetivo

- O jogador escolhe 1 de 10 cores de cabelo e 1 de 8 tons de pele, ou "padrão do modelo" (cor da textura, sem tingir).
- O preview da criação muda na hora: cabelo aproxima a câmera do rosto, pele mostra o corpo inteiro.
- Os outros jogadores veem as mesmas cores, porque o opcode **4** (`PlayerInfoUpdate`) ganhou dois `u32` no fim.
- Os bots da arena recebem cores fixas pelo id, aplicadas pelo SQL.
- **Não muda:** o opcode 117 (visual de equipamento), os outros opcodes e os presets de cabelo/cabeça (`hair`/`head`).

## Dados

| Campo | Onde | Uso |
|-------|------|-----|
| `players.hair_color` | Criação de personagem (jogador) | `0x01RRGGBB` (sRGB); `0` = padrão do modelo |
| `players.skin_tone` | Criação de personagem (jogador) | `0x01RRGGBB` (sRGB); `0` = padrão do modelo |

Não há campo no Manager nesta versão. Para trocar à mão: `UPDATE players SET hair_color = 0x01AD9365 WHERE id = <id>;` (Loiro).

SQL (cria as colunas e dá cor aos bots que ainda estão sem cor):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_players_hair_color_skin_tone.sql
```

---

## 0) Pré-requisitos

1. Rodar o SQL acima.
2. Sincronizar o PHP com o WAMP: `scripts_main\sync_umbra_api_to_wamp.bat`. Os arquivos são `create_character.php`, `list_characters.php` e `helpers/character_info_helper.php`.
3. Recompilar e reiniciar a `zone_server`.
4. Fazer o rebuild do módulo `UmbraEternumUE`, porque o widget tem binds novos.
5. **Parar o PIE** antes de editar o Designer.

**Assets:**

| Asset | Path | Observação |
|-------|------|------------|
| `WBP_CreateCharacter` | `/Game/Widgets/WBP_CreateCharacter` | Parent `UmbraCreateCharacterWidget` (já é) |
| `M_Umbra_Hair` | `/Game/Characters/Umbra/Hair/M_Umbra_Hair` | Mestre do cabelo; parâmetro `HairColor` (`tools/ue/make_hair_material.py`) |
| `MI_Hair_<Cor>` (10) | `/Game/Characters/Umbra/Hair/` | Presets prontos para usar como material da malha de cabelo |
| `M_Umbra_PBR_Master` | `/Game/Characters/Umbra/Materials/M_Umbra_PBR_Master` | Ganhou `SkinTone`, `SkinRef` e `SkinToneAmount` (grupo **Pele**), via `tools/ue/add_skin_tone_params.py`; **já rodado** |

---

## 1) Designer — `WBP_CreateCharacter`

### 1.1 Hierarquia

```
Border_CreationPanel
  ...
  BTN_HairPrev / Text_HairValue / BTN_HairNext     ← já existem
  BTN_HeadPrev / Text_HeadValue / BTN_HeadNext     ← já existem
  Text_HairColorLabel ("Cor do cabelo")            ← NOVO (TextBlock comum, sem bind)
  WrapBox_HairColors                               ← NOVO (BindWidgetOptional)
  Text_SkinToneLabel ("Tom de pele")               ← NOVO (TextBlock comum, sem bind)
  WrapBox_SkinTones                                ← NOVO (BindWidgetOptional)
  ...
  BTN_Create
```

### 1.2 Criar os widgets

1. No Hierarchy, clique com o botão direito no container das setas de aparência e escolha **Wrap Box**.
2. Renomeie **exatamente** para `WrapBox_HairColors`.
3. No Details:
   - **Is Variable** ligado;
   - **Wrap Size**: a largura do painel (ex.: **260**), com **Explicit Wrap Size** ligado;
   - **Horizontal Alignment**: **Left**.
4. Repita para `WrapBox_SkinTones`.
5. Opcional: coloque um TextBlock de título acima de cada WrapBox.
6. Clique em **Compile** e depois em **Save**.

Não coloque filhos nos WrapBox: o C++ apaga e recria as amostras em todo `NativeConstruct`.

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `WrapBox_HairColors` | `UWrapBox` | Não (`BindWidgetOptional`) | Recebe uma amostra "—" (padrão) e uma amostra por cor de `HairColorPalette` |
| `WrapBox_SkinTones` | `UWrapBox` | Não (`BindWidgetOptional`) | Recebe uma amostra "—" (padrão) e uma amostra por cor de `SkinTonePalette` |

### 1.3 Ajustes no Class Defaults (opcional)

Na categoria **Umbra | CharacterCreation | Color**:

| Propriedade | Padrão | Efeito |
|-------------|--------|--------|
| `HairColorPalette` | 10 cores (Preto, Castanho escuro, Castanho, Loiro, Platinado, Ruivo, Branco, Grisalho, Azul, Roxo) | Cores oferecidas, na ordem das amostras |
| `SkinTonePalette` | 8 tons, do mais claro ao mais escuro | Tons oferecidos |
| `bOfferDefaultColor` | ligado | Primeira amostra = "padrão do modelo" (valor 0) |
| `SwatchSize` | 28 | Lado da amostra em px |

Qualquer cor da paleta funciona, porque o servidor aceita qualquer `0x01RRGGBB`. Os presets `MI_Hair_*` e as cores dos bots usam as 10 cores padrão.

---

## 2) Material — o que precisa estar ligado

### 2.1 Cabelo

- A malha de cabelo tem que usar `M_Umbra_Hair` ou uma das `MI_Hair_*` no slot do cabelo (`MH_Hair` no Blender).
- O C++ cria um **MID** e troca só `HairColor`.
- Se a malha usar outro material sem o parâmetro `HairColor`, a cor não muda, mas também não dá erro.
- O degradê raiz→ponta vem da cor de vértice **R** (`HairGrad`) gravada no Blender. Sem ela, o cabelo fica todo da cor da raiz (mais escura).
- Cabelos prontos da **Templar** (classe 2), em `/Game/Characters/Umbra/TemplarV2/Hair/SK_UmbraF_Templar_Hair1..5`:
  - usam `MI_Hair_Castanho` (cor padrão quando `hair_color = 0`);
  - estão cadastrados como `hair` 1..5 por `set_templar_hair_helmet.sql`;
  - o rig está no guia `GUIA_PIPELINE_MODELO_PRONTO_EQUIPAMENTO_UE561.md` §1.2.
- Cabelos prontos da **Barbarian** (classe 1), em `/Game/Characters/Umbra/BarbarianV2/Hair/SK_UmbraF_Barbarian_Hair1..5`:
  - usam `MI_Hair_Castanho`; a `HairGrad` foi gerada pelo script (a origem não tinha);
  - substituem os 8 antigos (`/Game/Characters/CharacterMeshes/Hair/BarbarianHair/barbarianhair01..08`), apagados do catálogo por `set_barbarian_hair_helmet.sql`.
- Cabelos prontos da **DarkMage** (classe 3), em `/Game/Characters/Umbra/DarkMageV2/Hair/SK_UmbraF_DarkMage_Hair1..5`:
  - usam `MI_Hair_Castanho`; Hair1 e Hair5 trazem a `HairGrad` da origem, Hair2–4 a gerada;
  - cadastrados por `set_darkmage_hair_helmet.sql` (antes a classe não tinha cabelo).
- Cabelos prontos do **Martial** (classe 6), em `/Game/Characters/Umbra/MartialV2/Hair/SK_UmbraM_Martial_Hair1..6`:
  - 1 curto, 2 curto + barba, 3 longo, 4 longo + barba, 5 careca + barba, 6 careca com costeleta;
  - a barba faz parte da malha e usa a mesma cor do cabelo (todos os slots com `MI_Hair_Castanho`);
  - cadastrados por `set_martial_hair_helmet.sql`.
- Cabelos prontos do **Alchemist** (classe 4), em `/Game/Characters/Umbra/AlchemistV2/Hair/SK_UmbraM_Alchemist_Hair1..5`:
  - usam `MI_Hair_Castanho` (o Hair3 nos dois slots: mechas e touca);
  - cadastrados por `set_alchemist_hair.sql`.
- Cabelos prontos do **Assassin** (classe 5), em `/Game/Characters/Umbra/AssassinV2/Hair/SK_UmbraM_Assassin_Hair1..5`:
  - usam `MI_Hair_Castanho`; o capuz nível 50 esconde o cabelo (`hide_hair = true`);
  - cadastrados por `set_assassin_hair.sql`.

### 2.2 Pele

- O corpo (`MI_<Classe>_F_Body`) e a cabeça (`MI_<Classe>_F_Head`) já são filhas de `M_Umbra_PBR_Master`; não precisa fazer nada.
- O mestre calcula uma **máscara de pele** a partir da cor da textura:
  - vermelho > verde > azul;
  - croma típico de pele;
  - não muito escuro.
- Só a parte mascarada é tingida: `BaseColor * SkinTone / SkinRef`. Assim o detalhe da textura se mantém.
- `SkinToneAmount = 0` no mestre. Armaduras e tudo o que usa o mestre ficam iguais; só o C++ liga a pele (=1) no corpo e na cabeça.
- Se o tom ficar puxado para uma classe, ajuste o **SkinRef** na MI dela (Details → grupo **Pele**). O SkinRef é a cor média da pele daquela textura, em linear.

---

## 3) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Amostras de cor | `UI/UmbraCreateCharacterWidget.cpp` (`BuildColorSwatches`, `SelectColorSwatch`) | Monta os botões redondos com a cor da paleta, destaca o escolhido (borda dourada), atualiza o preview e move a câmera |
| Criar personagem | `Core/UmbraGameInstance.cpp` (`CreateCharacter`) | Envia `hair_color` e `skin_tone` no JSON do `create_character.php` |
| Leitura da API | `Core/UmbraGameInstance.cpp` | Lê `hair_color`/`skin_tone` da lista de personagens, do `appearance` da info e da resposta da criação |
| Preview da criação/seleção | `Actors/UmbraCharacterCreationManager.cpp`, `Actors/UmbraCharacterSelectionManager.cpp` | Passam as cores para `ApplyPlayerAppearance` |
| Aplicação no ator | `Components/UmbraPlayerAppearanceComponent.cpp` (`SetAppearanceColors`, `ApplyAppearanceColors`) | Cria o MID; cabelo → `HairColor`; corpo e cabeça → `SkinTone` + `SkinToneAmount=1`; com 0, volta ao material original. Reaplica depois de trocar equipamento ou malha |
| Rede | `Network/WSBinaryBPFL.cpp`, `Network/NetMovementClient.cpp` | Escreve e lê o trailing do opcode 4 e repassa a `HandleRemotePlayerAppearanceFromNetwork` |

> **Não** adicione lógica no Event Graph.

---

## 4) Protocolo

### Opcode 4 (`PlayerInfoUpdate`)

`[type:1][playerId:4][str name][str title][str guild][classId:u32][hair:u32][head:u32][hairColor:u32][skinTone:u32]`

| Campo | Tipo | Observação |
|-------|------|------------|
| `hairColor` | `u32` | **Trailing**, `0x01RRGGBB` ou 0. Frame antigo (sem o campo) → 0 |
| `skinTone` | `u32` | **Trailing**, `0x01RRGGBB` ou 0. Frame antigo → 0 |

- **Servidor:**
  - `src/zone/MovementProtocol.hpp` faz o encode e o decode.
  - `src/zone/MovementServer.hpp` cuida do handler. Com sessionAuth, **o valor do banco vence** (`MovementSessionAuth.hpp::loadPublicIdentity`), então o cliente não consegue trocar a cor sozinho.
  - Os bots usam `BotService.cpp`.
- **Cliente:** `UWSBinaryBPFL::EncodePlayerInfoUpdate` / `ParsePlayerInfoUpdateEx`.

## 5) API PHP

| Endpoint | Mudança |
|----------|---------|
| `api/character/create_character.php` | Aceita `hair_color` e `skin_tone` (opcionais). Valida o formato `0x01RRGGBB`; um valor inválido vira 0. Devolve os dois na resposta |
| `api/character/list_characters.php` | Devolve `hair_color` e `skin_tone` (0 se as colunas não existirem) |
| `helpers/character_info_helper.php` | `appearance.hair_color` / `appearance.skin_tone` |

---

## 6) QA (PIE)

PIE com **Number of Players ≥ 2**.

| Cenário | Esperado |
|---------|----------|
| Criação: clicar nas amostras de cabelo | O cabelo do preview muda na hora, a câmera vai ao rosto e a amostra fica com borda dourada |
| Criação: clicar nos tons de pele | A pele do corpo e do rosto muda; a roupa e a armadura **não** mudam |
| Amostra "—" | Volta à cor original da textura |
| Criar e voltar à seleção | O preview da seleção mostra as cores escolhidas |
| Entrar no mundo com 2 players | Cada um vê o cabelo e a pele do outro com as cores certas |
| Trocar equipamento (elmo, peito) | As cores continuam |
| Personagem antigo (0/0) | Fica igual a antes |
| Bots da arena | Cada bot tem cabelo e pele próprios (fixos pelo id) |

Logs esperados: `"[EncodePlayerInfoUpdate] Codificado:"` (Total 8 bytes maior que antes) e `"[ParsePlayerInfoUpdate] Parseado:"`.

## 7) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Sem amostras na criação | WrapBox com nome errado ou rebuild não feito | Conferir `WrapBox_HairColors` / `WrapBox_SkinTones` (maiúsculas importam) e recompilar |
| Amostra clicada, mas o cabelo não muda | A malha de cabelo não usa `M_Umbra_Hair` | Colocar uma `MI_Hair_*` no slot do cabelo da malha |
| Cabelo cinza e liso, que não muda de cor; o log mostra "Material with missing usage flag" | `M_Umbra_Hair` sem **Used with Skeletal Mesh** | No material, em Details → Usage, ligar **Used with Skeletal Mesh**, depois **Save** (o `make_hair_material.py` já liga) |
| Cabelo todo escuro, sem degradê | A malha veio sem a cor de vértice `HairGrad` | Reexportar do Blender com a cor de vértice (FBX → Vertex Color **Replace** no import) |
| A roupa também mudou de cor com a pele | A textura da roupa tem tons de pele (couro, madeira) | Baixar o croma aceito (editar o nó `0.95` da máscara no mestre) ou separar a roupa em outro material |
| O tom ficou alaranjado ou acinzentado | `SkinRef` diferente da pele da textura | Ajustar `SkinRef` na `MI_<Classe>_F_Body` / `_Head` |
| A cor some depois de logar | SQL não rodado ou PHP não sincronizado | Rodar o SQL, sincronizar o WAMP e conferir `list_characters.php` |
| O remoto vê a cor padrão | A zone não foi reiniciada | Recompilar e reiniciar a `zone_server` |

## 8) Referência de código

- **SQL:** `www/umbra_api/scripts/add_players_hair_color_skin_tone.sql`
- **Servidor:**
  - `src/zone/MovementProtocol.hpp`, `MovementServer.hpp`, `MovementSessionAuth.hpp`;
  - `BotService.cpp/.hpp`.
- **Cliente:**
  - `Components/UmbraPlayerAppearanceComponent.*`, `UI/UmbraCreateCharacterWidget.*`;
  - `Actors/UmbraCharacterCreationManager.*`, `Actors/UmbraCharacterSelectionManager.cpp`;
  - `Core/UmbraGameInstance.*`, `Network/WSBinaryBPFL.*`, `Network/NetMovementClient.cpp`;
  - `Data/UmbraDataStructures.h`.
- **Ferramentas:** `tools/ue/make_hair_material.py`, `tools/ue/add_skin_tone_params.py`.

**Fim do guia.**
