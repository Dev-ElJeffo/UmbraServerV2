# GUIA — Árvore de skills (UE 5.6.1)

O livro de skills deixa de ser uma grade por faixa de nível e vira uma **árvore**. Cada skill pode ter um **pré-requisito** (outra skill num rank mínimo), validado no servidor ao aprender. As posições e as ligações são montadas em **C++**. O WBP só tem o layout e as abas.

## Objetivo

- O jogador vê a progressão da classe:
  - linhas por nível, com o rótulo "Nv N" à esquerda;
  - ligações douradas quando o pré-requisito está cumprido e cinza quando não está.
- Uma skill com pré-requisito pendente aparece **bloqueada** e não pode ser aprendida:
  - o card mostra a tag "Requer X";
  - o detalhe mostra o chip "Requer: X rank N" e o motivo no botão.
- Painel de habilidades com abas:
  - **Árvore** (ativa);
  - **Especializações (em breve)**, reservada e desabilitada para os próximos incrementos.
- **Sem opcode novo.** A zone não muda: aprender e melhorar skill continua via PHP (`learn_skill.php` / `upgrade_skill.php`).

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `skills.prereq_skill_id` | Manager → Skills → "Pré-requisito" | Skill que precisa estar aprendida antes (vazio = nenhuma) |
| `skills.prereq_rank` | Manager → Skills → "rank do pré-req." | Rank mínimo da skill pré-requisito (padrão 1) |
| `skills.tree_row` | Manager → Skills → "linha na árvore" | Linha do nó, com 0 = topo (vazio = automático pelo nível exigido) |
| `skills.tree_column` | Manager → Skills → "coluna na árvore" | Coluna do nó, com 0 = esquerda (vazio = automático) |

SQL (idempotente):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_skills_tree_fields.sql
```

---

## 0) Pré-requisitos

1. Rebuild do módulo `UmbraEternumUE`, por causa dos arquivos novos `UI/SkillBook/UmbraSkillTreeLinesWidget.{h,cpp}`.
2. **Parar o PIE** antes de editar o Designer.
3. SQL acima aplicado.
4. PHP sincronizado com o WAMP: `scripts_main\sync_umbra_api_to_wamp.bat`.
5. `zone_server`: **não** precisa recompilar.

**Assets:**

| Asset | Path | Parent Class |
|-------|------|--------------|
| Livro de skills | `/Game/Widgets/UI/Skills/WBP_SkillBook` | `UmbraSkillBookWidget` |
| Card (nó da árvore) | `/Game/Widgets/UI/Skills/WBP_SkillBookCard` | `UmbraSkillBookEntryWidget` |

---

## 1) Designer — WBP_SkillBook

### 1.1 Hierarquia

```
List_Column_VBox
  HB_PanelTabs           ← NOVO
    Btn_Tab_Tree         ← NOVO (texto Text_Tab_Tree = "Árvore")
    Btn_Tab_Specs        ← NOVO (texto Text_Tab_Specs = "Especializações (em breve)")
  HB_SkillFilters        ← já existe (Todas/Ativas/Passivas/Buffs)
  HB_SkillSearch         ← já existe
  Skills_ScrollBox
    Panel_SkillGrid      ← já existe: o C++ monta a árvore aqui dentro
```

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `Btn_Tab_Tree` | `UButton` | Não (`BindWidgetOptional`) | Aba ativa (estilo TabActive) |
| `Btn_Tab_Specs` | `UButton` | Não (`BindWidgetOptional`) | Aba reservada: o C++ desabilita e mostra o tooltip "Especializações: em breve" |
| `Panel_SkillGrid` | `UVerticalBox` / `UScrollBox` | Sim para a árvore | Recebe a faixa "Ataque básico" e o canvas da árvore |

### 1.2 Class Defaults (categoria **Umbra|SkillBook|Tree**)

| Propriedade | Padrão | Efeito |
|-------------|--------|--------|
| **Use Skill Tree** | ligado | Desligado = volta à grade antiga por faixa de nível |
| **Tree Node Size** | 92 × 112 | Tamanho de cada card (o mesmo `SizeBox_Card` do `WBP_SkillBookCard`) |
| **Tree Node Gap** | 18 × 30 | Vão entre colunas e entre linhas (as ligações passam no vão vertical) |
| **Tree Gutter Width** | 44 | Coluna dos rótulos "Nv N" |

Se mudar o tamanho do card no `WBP_SkillBookCard`, ajuste **Tree Node Size** para o mesmo valor.

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Parse | `Core/UmbraGameInstance.cpp` (`get_available_skills`) | Lê `prereq_skill_id`, `prereq_rank`, `prereq_name`, `prereq_met`, `tree_row` e `tree_column` em `FUmbraSkillData`. Com a API antiga, nada fica bloqueado e a posição é automática |
| Árvore | `UI/UmbraSkillBookWidget.cpp` (`PopulateSkillTree`) | Monta a faixa "Ataque básico" e depois as linhas × colunas (regras na tabela abaixo) |
| Ligações | `UI/SkillBook/UmbraSkillTreeLinesWidget.cpp` | `NativePaint` desenha os cotovelos: dourado quando cumprido, cinza quando pendente |
| Estado do card | `UI/SkillBook/UmbraSkillBookLayout.cpp`, `UI/UmbraSkillBookEntryWidget.cpp` | Com o pré-requisito pendente, o card fica em `Locked` com a tag "Requer X" |
| Detalhe e botão | `UI/UmbraSkillBookWidget.cpp` (`BuildDetailPanel`, `UpdateActionButton`) | Chip "Requer: X rank N" e motivo "Requer X no rank N." |
| Abas | `UI/UmbraSkillBookWidget.cpp` (`ApplyPanelTabs`) | Estilo das abas e Especializações desabilitada |

Regras de layout da árvore (`PopulateSkillTree`):

| Caso | Comportamento |
|------|---------------|
| Linha automática | Posição do nível exigido entre os níveis distintos da classe |
| Coluna explícita | Respeitada se estiver livre |
| Coluna automática | Prefere a coluna do pré-requisito; senão, a primeira livre |
| Skill fora do filtro ou da busca | Fica **esmaecida**, e a forma da árvore se mantém |

> **Não** adicione lógica no Event Graph.

## 3) Servidor (PHP)

| Arquivo | O que faz |
|---------|-----------|
| `api/skills/learn_skill.php` | Recusa com **403** e "Pré-requisito: X rank N" se faltar a skill ou o rank exigido |
| `api/skills/get_available_skills.php` | Devolve os campos da árvore. `can_learn` já considera o pré-requisito |
| `helpers/skill_rank_helper.php` | `skill_tree_select_columns` e `skill_tree_prereq_error`. Funcionam antes da migration (sem pré-requisito) |
| `api/admin/skill_admin_helpers.php` | Whitelist dos campos. Bloqueia uma skill pré-requisito de si mesma e ciclos (A → B → A) |

## 5) Manager — passo a passo

1. **UmbraManager** → **Skills** → filtrar a classe → **Atualizar**. A lista de pré-requisito usa as skills carregadas na grade.
2. Abrir a skill. No bloco **Árvore de skills**, escolher o **Pré-requisito** e o **rank do pré-req.**
3. Opcional: preencher **linha na árvore** e **coluna na árvore**. Vazio = automático.
4. Clicar em **Salvar skill**. Não precisa de reload na zone, porque só o PHP e o cliente usam esses campos.
5. No jogo, reabrir o livro (**K**) para recarregar as skills.

---

## 6) QA (PIE)

PIE com **Number of Players ≥ 2** (cada um com a sua classe).

| Cenário | Esperado |
|---------|----------|
| Skill B com pré-requisito A rank 1, A não aprendida | B com a tag vermelha "Requer A", ligação cinza e botão desabilitado com o motivo |
| Aprender A | Ligação A → B fica dourada e B passa a "Aprender" (se nível e pontos ok) |
| Forçar o aprendizado de B por fora (requisição manual ao `learn_skill.php`) | 403 com "Pré-requisito: A rank 1" |
| Manager: B com pré-requisito B | Erro "A skill não pode ser pré-requisito de si mesma" |
| Manager: ciclo A → B → A | Erro "Pré-requisito em ciclo..." |
| Filtro "Buffs" / busca | Skills fora do filtro esmaecidas, árvore intacta |
| Antes do SQL | Livro abre normal, árvore automática por nível, sem bloqueios |
| Aba Especializações | Desabilitada, tooltip "Especializações: em breve" |

## 7) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Volta a grade antiga | **Use Skill Tree** desligado ou sem `Panel_SkillGrid` | Ligar em Class Defaults; conferir o bind |
| Cards sobrepostos ou cortados | **Tree Node Size** diferente do `SizeBox_Card` | Igualar os dois valores |
| Árvore larga demais (rolagem lateral) | Muitas colunas na mesma linha | Usar `tree_row` para quebrar em linhas, ou reduzir **Tree Node Gap** |
| Ligação não aparece | Pré-requisito de outra classe ou skill desativada | O pré-requisito precisa estar na mesma classe e ativo |
| Manager salva, mas o campo volta vazio | SQL não aplicado (o PHP descarta colunas que não existem) | Rodar `add_skills_tree_fields.sql` |
| Card não mostra "Requer X" | PHP antigo no WAMP | Rodar o sync com o WAMP |

## 8) Referência de código

- Cliente:
  - `UmbraEternumUE/Source/UmbraEternumUE/UI/UmbraSkillBookWidget.cpp` (`PopulateSkillTree`, `ApplyPanelTabs`)
  - `UmbraEternumUE/Source/UmbraEternumUE/UI/SkillBook/UmbraSkillTreeLinesWidget.cpp`
  - `UmbraEternumUE/Source/UmbraEternumUE/Data/UmbraSkillDataStructures.h` (`PrereqSkillID`, `TreeRow`...)
- PHP/SQL:
  - `www/umbra_api/api/skills/learn_skill.php`
  - `www/umbra_api/api/skills/get_available_skills.php`
  - `www/umbra_api/helpers/skill_rank_helper.php`
  - `www/umbra_api/api/admin/skill_admin_helpers.php`
  - `www/umbra_api/scripts/add_skills_tree_fields.sql`
- Manager:
  - `tools/UmbraManagerWpf/UmbraManager/ViewModels/MainViewModel.Skills.cs`
  - `tools/UmbraManagerWpf/UmbraManager/Views/SkillsEditorView.xaml`

**Fim do guia.**
