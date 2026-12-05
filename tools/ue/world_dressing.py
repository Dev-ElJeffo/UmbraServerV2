# world_dressing.py — aplica a vegetação e os marcos do tools/world/dressing.py no level aberto (roda DENTRO do UE).
#
# - Foliage: cria (ou atualiza) FT_Umbra_<tipo> em /Game/Environment/Foliage com a mesh e a distância de corte
#   (GPU integrada: árvores somem a ~450 m, arbustos a ~120 m), apaga as instâncias antigas desses tipos e
#   adiciona as do foliage.json em lotes.
# - Marcos: apaga os atores "Dressing_*" e recria os do marcos.json (StaticMeshActor), na pasta Arraxis_Dressing.
# Idempotente: rodar de novo refaz tudo. Não mexe em foliage de outros tipos (o que o usuário pintar à mão).
#
#   UMBRA_DRESSING_ARGS = {"dir": "D:/UmbraArt/terrain/world/out/dressing", "foliage": True, "marcos": True}
#   exec(open("D:/UmbraServerV2/tools/ue/world_dressing.py", encoding="utf-8").read())
import json
import os

import unreal

ARGS = globals().get("UMBRA_DRESSING_ARGS", {})
DIR = ARGS.get("dir", "D:/UmbraArt/terrain/world/out/dressing")
FT_DIR = "/Game/Environment/Foliage"
EAS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
WORLD = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()

CULL = {"Arbusto": (9000, 12000), "Rochedo": (25000, 32000)}  # cm (início, fim); árvores: padrão abaixo


def foliage_type(tipo, mesh_path):
    path = f"{FT_DIR}/FT_Umbra_{tipo}"
    ft = unreal.load_asset(path) if EAL.does_asset_exist(path) else None
    if ft is None:
        ft = AT.create_asset(f"FT_Umbra_{tipo}", FT_DIR, unreal.FoliageType_InstancedStaticMesh,
                             unreal.FoliageType_InstancedStaticMeshFactory())
    mesh = unreal.load_asset(mesh_path)
    if mesh is None:
        raise RuntimeError(f"mesh não encontrada: {mesh_path}")
    ft.set_editor_property("mesh", mesh)
    base = tipo.rstrip("0123456789")
    c0, c1 = CULL.get(base, (35000, 45000))
    ft.set_editor_property("cull_distance", unreal.Int32Interval(min=c0, max=c1))
    EAL.save_loaded_asset(ft)
    return ft


def limpar_foliage(fts):
    """Apaga só as instâncias dos tipos FT_Umbra_* (o resto fica)."""
    n = 0
    for ifa in unreal.GameplayStatics.get_all_actors_of_class(WORLD, unreal.InstancedFoliageActor):
        for comp in ifa.get_components_by_class(unreal.FoliageInstancedStaticMeshComponent):
            mesh = comp.get_editor_property("static_mesh")
            if mesh and any(ft.get_editor_property("mesh") == mesh for ft in fts):
                n += comp.get_instance_count()
                comp.clear_instances()
    return n


if ARGS.get("foliage", True):
    data = json.load(open(os.path.join(DIR, "foliage.json"), encoding="utf-8"))
    fts = {t: foliage_type(t, v["mesh"]) for t, v in data["tipos"].items()}
    apagadas = limpar_foliage(list(fts.values()))
    total = 0
    for tipo, inst in data["instancias"].items():
        if not inst:
            continue
        ft = fts[tipo]
        for k in range(0, len(inst), 1500):
            trs = []
            for x, y, z, yaw, esc in inst[k:k + 1500]:
                rot = unreal.Rotator(roll=0.0, pitch=0.0, yaw=float(yaw))
                trs.append(unreal.Transform(unreal.Vector(x, y, z), rot, unreal.Vector(esc, esc, esc)))
            unreal.InstancedFoliageActor.add_instances(WORLD, ft, trs)
            total += len(trs)
    print(f"[dressing] foliage: {apagadas} instâncias antigas apagadas, {total} adicionadas em {len(fts)} tipos")

if ARGS.get("marcos", True):
    marcos = json.load(open(os.path.join(DIR, "marcos.json"), encoding="utf-8"))
    rem = 0
    for a in EAS.get_all_level_actors():
        if a.get_actor_label().startswith("Dressing_"):
            EAS.destroy_actor(a)
            rem += 1
    feitos = 0
    for m in marcos:
        mesh = unreal.load_asset(m["mesh"])
        if mesh is None:
            print(f"[dressing] mesh não encontrada: {m['mesh']}")
            continue
        x, y, z = m["pos_cm"]
        a = EAS.spawn_actor_from_object(mesh, unreal.Vector(x, y, z), unreal.Rotator(roll=0, pitch=0, yaw=m["yaw"]))
        a.set_actor_scale3d(unreal.Vector(m["escala"], m["escala"], m["escala"]))
        a.set_actor_label("Dressing_" + m["rotulo"])
        grupo = m["rotulo"].split("_")[0]
        a.set_folder_path(f"Arraxis_Dressing/{grupo}")
        feitos += 1
    print(f"[dressing] marcos: {rem} antigos apagados, {feitos} criados")
