# data/navmesh — navmesh dos mapas para o servidor

Guia completo: `docs_main/GUIA_NAVMESH_UE561.md`.

| Arquivo | Quem cria | Vai para o git? | O que é |
|---|---|---|---|
| `<Level>.navgeo` | Editor UE, comando `Umbra.Nav.Export` | **Sim** | Os triângulos da navmesh (o chão andável) que o UE gerou para aquele level, mais as medidas do agente. É a fonte. |
| `<Level>.navbin` | A zone, sozinha | Não (`.gitignore`) | Cache da navmesh já montada. Só deixa a próxima subida da zone mais rápida. Pode apagar quando quiser: a zone remonta. |

- O nome do arquivo é o nome curto do level (`Lvl_Arena_Ring01`, `Lvl_Tutorial_`), o mesmo que aparece no fim do `level_path` do Manager.
- A zone lê esta pasta ao subir (config `navmesh.dir`, padrão `data/navmesh`, relativo à pasta de onde a zone é iniciada).
- Depois de exportar de novo, mande `reload_navmesh` à zone ou reinicie a zone.
