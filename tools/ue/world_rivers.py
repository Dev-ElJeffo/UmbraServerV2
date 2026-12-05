# world_rivers.py — cria os rios, as cachoeiras e os volumes de água no level aberto (roda DENTRO do UE).
#
# Lê D:/UmbraArt/terrain/world/out/zonas/rios.json (gerado pelo tools/world/sculpt_zones.py esculpir) e:
#   - AUmbraRiverActor por rio (Agua_Rio_<nome>): spline com a superfície da água + fita com MI_Umbra_WaterFlow
#     (ou MI_Umbra_WaterFlow_Corrompido);
#   - AUmbraWaterfallActor por queda (Agua_Cachoeira_<n>): lâmina com MI_Umbra_Waterfall;
#   - AUmbraWaterVolume (Agua_Volume_Mar / Agua_Volume_Lago): áreas nadáveis, prontas para a feature de nado.
# Tudo na pasta Arraxis_Agua. Idempotente: apaga os "Agua_*" e recria.
# Requer o C++ compilado (AUmbraRiverActor, AUmbraWaterfallActor, AUmbraWaterVolume).
#
#   exec(open("D:/UmbraServerV2/tools/ue/world_rivers.py", encoding="utf-8").read())
import json
import unicodedata

import unreal

RIOS = globals().get("UMBRA_RIOS_JSON", "D:/UmbraArt/terrain/world/out/zonas/rios.json")
SEA_Z = -19173.0
FOLDER = "Arraxis_Agua"
EAS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

for cls in ("UmbraRiverActor", "UmbraWaterfallActor", "UmbraWaterVolume"):
    if not hasattr(unreal, cls):
        raise RuntimeError(f"{cls} não existe: compile o C++ do UmbraEternumUE (Live Coding ou rebuild) e rode de novo")


def slug(s):
    s = unicodedata.normalize("NFKD", s).encode("ascii", "ignore").decode()
    return "".join(c if c.isalnum() else "_" for c in s).strip("_")


rem = 0
for a in EAS.get_all_level_actors():
    if a.get_actor_label().startswith("Agua_"):
        EAS.destroy_actor(a)
        rem += 1

mat_rio = unreal.load_asset("/Game/Environment/Water/MI_Umbra_WaterFlow")
mat_rubro = unreal.load_asset("/Game/Environment/Water/MI_Umbra_WaterFlow_Corrompido")
rios = json.load(open(RIOS, encoding="utf-8"))
n_rio = n_cach = 0
for r in rios:
    pts = [unreal.Vector(x, y, z + 5.0) for x, y, z in r["pontos_cm"]]
    act = EAS.spawn_actor_from_class(unreal.UmbraRiverActor, pts[0], unreal.Rotator())
    act.set_actor_label("Agua_Rio_" + slug(r["nome"]))
    act.set_folder_path(FOLDER)
    act.set_editor_property("water_material", mat_rubro if r.get("corrompido") else mat_rio)
    act.set_river_path(pts, [float(w) for w in r["largura_cm"]])
    n_rio += 1
    for k, c in enumerate(r["cachoeiras"]):
        top = unreal.Vector(*c["topo_cm"])
        base = unreal.Vector(*c["base_cm"])
        wf = EAS.spawn_actor_from_class(unreal.UmbraWaterfallActor, base, unreal.Rotator())
        wf.set_actor_label(f"Agua_Cachoeira_{slug(r['nome'])}_{k + 1}")
        wf.set_folder_path(FOLDER)
        wf.setup_waterfall(top, base, float(c["largura_cm"]))
        n_cach += 1

# volumes nadáveis (o nado em si é feature futura: servidor + cliente)
mar = EAS.spawn_actor_from_class(unreal.UmbraWaterVolume, unreal.Vector(0, 0, SEA_Z), unreal.Rotator())
mar.set_actor_label("Agua_Volume_Mar")
mar.set_folder_path(FOLDER)
mar.setup_volume(unreal.Vector2D(0.0, 0.0), unreal.Vector2D(406400.0, 406400.0), SEA_Z, 50000.0)
for a in EAS.get_all_level_actors():
    if a.get_actor_label().startswith("Umbra_Lago_"):
        o, e = a.get_actor_bounds(False)
        lago = EAS.spawn_actor_from_class(unreal.UmbraWaterVolume, o, unreal.Rotator())
        lago.set_actor_label("Agua_Volume_Lago_" + slug(a.get_actor_label()[11:]))
        lago.set_folder_path(FOLDER)
        lago.setup_volume(unreal.Vector2D(o.x, o.y), unreal.Vector2D(e.x, e.y), a.get_actor_location().z, 900.0)

print(f"[rios] {rem} antigos apagados; {n_rio} rios, {n_cach} cachoeiras e os volumes de água criados")
