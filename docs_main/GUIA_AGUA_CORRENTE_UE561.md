# GUIA — Água corrente: rios, cachoeiras e volumes de água (UE 5.6.1)

Os rios do mundo de Arraxis saem do pipeline, como o relevo e a pintura: o escultor traça a água morro abaixo, escava o leito e marca as cachoeiras. No UE, três atores em **C++** montam a água a partir desses dados; **não há Blueprint nem Event Graph**. A água é **realista**: `M_Umbra_WaterFlow` é translúcido, com normais correndo no sentido do rio e cor e opacidade pela profundidade.

## Objetivo

- Rios com fluxo visível, cachoeiras nos paredões, leito e margem pintados, sem simulação (leve para a GPU integrada).
- **Volumes de água nadáveis** (mar e lagos) já posicionados para a feature de **nado**, que é futura.
- **Sem opcode, sem servidor, sem PHP nem Manager.** Rio raso (até ~1,5 m) é atravessado andando. O nado vai exigir um modo de movimento novo no `zone_server` (autoritativo) e no cliente: é uma feature à parte.

---

## 0) Pré-requisitos

1. **Compilar o módulo `UmbraEternumUE`** (rebuild do editor ou Live Coding), porque há três classes novas.
2. Relevo com os rios já aplicado (o Claude importa `base_v11.raw` ou mais novo) e pesos importados (leito e margem pintados).
3. Material de água criado: `tools/ue/build_water_material.py`, que o Claude já rodou.

**Assets:**

| Asset | Path | Uso |
|-------|------|-----|
| Material master | `/Game/Environment/Water/M_Umbra_WaterFlow` | Água corrente realista |
| Rio | `/Game/Environment/Water/MI_Umbra_WaterFlow` | Rios normais |
| Rio corrompido | `/Game/Environment/Water/MI_Umbra_WaterFlow_Corrompido` | Rio Rubro da Carne Negra |
| Cachoeira | `/Game/Environment/Water/MI_Umbra_Waterfall` | Lâmina das quedas (fluxo rápido, clara) |
| Normal da água | `/Game/Medieval_Sewer_Dungeon/Textures/T_Water_Normal` | Usada pelo master |
| Malha da fita/lâmina | `/Engine/BasicShapes/Plane` | Padrão dos atores |

---

## 1) Criar os rios no level (depois de compilar)

Peça ao Claude, ou rode no **Output Log → Python**:

```python
exec(open("D:/UmbraServerV2/tools/ue/world_rivers.py", encoding="utf-8").read())
```

Ele lê `D:/UmbraArt/terrain/world/out/zonas/rios.json` e cria, na pasta **`Arraxis_Agua`**:

| Ator | Classe | O que é |
|------|--------|---------|
| `Agua_Rio_<nome>` | `AUmbraRiverActor` | Spline na superfície da água + fita de malha, com largura por ponto |
| `Agua_Cachoeira_<rio>_<n>` | `AUmbraWaterfallActor` | Lâmina vertical do topo até a base da queda (+ Niagara opcional) |
| `Agua_Volume_Mar` | `AUmbraWaterVolume` | Caixa do mar inteiro (topo no nível do mar, −19173 cm) |
| `Agua_Volume_Lago_<nome>` | `AUmbraWaterVolume` | Caixa do Lago da Névoa |

Rodar de novo apaga os `Agua_*` e recria. Se ajustar um à mão, **renomeie** (tire o `Agua_`) para não ser apagado.

**Salve o level** (Ctrl+S).

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| `AUmbraRiverActor` | `Source/UmbraEternumUE/Actors/UmbraRiverActor.cpp` | `SetRiverPath(pontos, larguras)` monta a spline; `RebuildRibbon` cria um `USplineMeshComponent` por segmento (plano escalado na largura), sem colisão e sem sombra, com corte a 600 m. Refaz sozinho ao mover ou editar a spline (`OnConstruction`) |
| `AUmbraWaterfallActor` | `.../Actors/UmbraWaterfallActor.cpp` | `SetupWaterfall(topo, base, largura)` põe o ator na base, virado para o sentido do rio, e ergue a lâmina na altura da queda; `MistSystem` (Niagara) opcional na base |
| `AUmbraWaterVolume` | `.../Actors/UmbraWaterVolume.cpp` | `SetupVolume` (caixa com topo na superfície), `GetSurfaceZ`, `IsPointInWater`. Overlap apenas; **não altera o movimento** (base para o nado) |

> **Não** adicione lógica no Event Graph. Para mudar o comportamento, o caminho é expor no C++.

---

## 3) Ajustar a aparência (Material Instance)

Abra a MI (duplo clique) → **Parameter Groups → Agua**:

| Parâmetro | Padrão (rio / cachoeira) | Efeito |
|-----------|--------------------------|--------|
| `FlowSpeed` | 0,12 / 1,4 | Velocidade da correnteza |
| `Tiling` | 4 / 3 | Tamanho das ondinhas |
| `ShallowColor` / `DeepColor` | verde-escuro / azul-petróleo | Cor no raso / no fundo |
| `DepthFadeCm` | 250 | Profundidade em que a água fica "funda" |
| `OpacityShallow` / `OpacityDeep` | 0,35 / 0,88 | Transparência no raso / no fundo |
| `NormalStrength` | 0,6 / 0,9 | Força das ondinhas |
| `Roughness`, `Specular` | 0,04 / 0,6 | Brilho |

Se a correnteza andar ao contrário num rio, inverta o sinal de `FlowSpeed` numa MI própria para ele e troque o `Water Material` do ator.

**Névoa das cachoeiras:** o projeto ainda não tem Niagara de névoa. Quando houver, selecione `Agua_Cachoeira_*` → **Details → Mist System** → o asset.

---

## 4) Mudar ou criar rios

Os rios ficam em `tools/world/zones.json → rios.lista`:

| Campo | Exemplo | Efeito |
|-------|---------|--------|
| `nascente` | `[530, 270]` (px8 = metros / 8) | De onde a água sai; o rio desce pelo maior declive até o mar |
| `largura_m` | `[6, 22]` | Largura na nascente e na foz |
| `prof_m` | `1.5` | Profundidade do leito abaixo da água |
| `corrompido` | `true` | Usa a MI corrompida |
| `queda_cachoeira_m` (global) | `12` | Queda mínima, em 40 m, para virar cachoeira |

Depois: o Claude roda o `esculpir` (relevo + `rios.json`), importa a base e refaz os pesos; você importa os pesos; o Claude roda o `world_rivers.py`.

**Rios atuais:**

| Rio | Caminho | Cachoeiras |
|-----|---------|------------|
| Rio de Drakon | Neve de Drakon → costa do Vale (oeste) | 3 (até ~120 m) |
| Rio da Névoa | Platô de Eremos → costa sul | 1 (~225 m) |
| Rio de Aldran | Aldran → Costa de Khar-Duum | 3 (até ~243 m) |
| Rio Rubro da Carne Negra | Carne Negra → costa norte | 2 (até ~82 m), água avermelhada |

---

## 5) QA

| Cenário | Esperado |
|---------|----------|
| Voo sobre os rios | Fita de água contínua no leito, sem buraco entre segmentos, correnteza no sentido da foz |
| Beira do rio | Leito com seixos e musgo, margem úmida; água transparente no raso e escura no fundo |
| Cachoeiras | Lâmina em pé do topo à base, correndo para baixo |
| Atravessar o rio | O personagem anda no leito (raso); nada bloqueia |
| PIE com 2 players | Os dois veem a mesma água (é estática; nada replica) |
| Desempenho | A fita some a ~600 m; sem queda de FPS perceptível |

## 6) Troubleshooting

| Sintoma | Causa | Ação |
|---------|-------|------|
| `world_rivers.py`: "UmbraRiverActor não existe" | C++ não compilado | Compilar o editor e rodar de novo |
| Rio aparece no editor mas **não no PIE** | A fita é transitória e o construction script não roda no PIE/jogo | Corrigido (30/11): o `BeginPlay` remonta a fita. O Output Log mostra `[UmbraRiverActor] ...: N segmentos de água montados` |
| Água cinza ou xadrez | MI não encontrada | Rodar `tools/ue/build_water_material.py` |
| Correnteza ao contrário | UV do plano no sentido oposto | MI própria com `FlowSpeed` negativo |
| Fita flutuando ou enterrada | Relevo mudou depois do `rios.json` | Regerar o relevo (`esculpir`) e rodar `world_rivers.py` |
| Rio duplicado depois de mover | Componentes antigos | Já tratado no `RebuildRibbon`; se persistir, apagar o ator e rodar o script |
| Água muito escura ou clara | Cor e opacidade | Ajustar `ShallowColor`/`DeepColor`/`Opacity*` na MI |
