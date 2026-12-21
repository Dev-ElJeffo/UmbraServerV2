# Scripts de VFX (editor UE 5.6.1 via MCP)

Os scripts rodam dentro do editor pelo `system_control.execute_python` do EngineWire, que só lê
arquivos de `UmbraEternumUE/Saved/MCP/`. Essa pasta é **esvaziada quando o editor reabre**, então
a cópia de verdade fica aqui. Antes de rodar:

```bash
cp tools/ue/vfx/*.py tools/ue/vfx/*.json UmbraEternumUE/Saved/MCP/ 2>/dev/null
```

| Script | O que faz |
|---|---|
| `vfx_trail_material.py` | Cria `M_VFX_Trail` (ribbon de rastro: cabeça quente, cauda que se desfaz com ruído) e `MI_VFX_Trail_Barb` |
| `vfx_mi_trail.py` | Ajusta os parâmetros do `MI_VFX_Trail_Barb` (com PIE rodando o ajuste fica só em memória; salvar fora do PIE) |
| `vfx_impact_materials.py` | Cria `M_VFX_SoftDot` (aditivo, faísca/flash) e `M_VFX_SoftSmoke` (translúcido, poeira) |
| `vfx_prev.py` + `vfx_prev.json` | Prévia congelada de sistemas Niagara a z=8000 sobre fundo preto (`clear_only` limpa) |
| `pie_use_skill.py` + `pie_use_skill.json` | Dispara uma skill no PIE pelo GameInstance (`UseSkill`), alvo 0 = seleção atual |

Validação de golpe no PIE: `slomo 0.08`, `control_editor play eject`, câmera lateral, `pie_use_skill.py`
e screenshots `editor_viewport` em sequência; no fim `slomo 1` e `play possess`.

Guia: `docs_main/GUIA_VFX_SKILLS_UE561.md`.
