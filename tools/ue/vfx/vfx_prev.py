# Prévia de VFX: coloca cópias de um sistema congeladas em instantes diferentes, sobre fundo escuro.
# Lê Saved/MCP/vfx_prev.json:
#   {"system": "/Game/...", "times": [0.1, 0.2], "spacing": 300, "yaw": 0}
#   {"items": [["/Game/...", 0.1], ...]}  ou  {"clear_only": true}
import json
import unreal

cfg = json.load(open(unreal.Paths.project_saved_dir() + "MCP/vfx_prev.json"))
EAS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for a in EAS.get_all_level_actors():
    if a.get_actor_label().startswith("VFXPREV_"):
        EAS.destroy_actor(a)

if cfg.get("clear_only"):
    print("PREV limpo")
else:
    BASE = unreal.Vector(0, 0, 8000)
    sp = cfg.get("spacing", 300)
    items = cfg.get("items") or [[cfg["system"], t] for t in cfg["times"]]

    floor = EAS.spawn_actor_from_class(unreal.StaticMeshActor, BASE + unreal.Vector(0, 0, -120))
    floor.set_actor_label("VFXPREV_Floor")
    floor.static_mesh_component.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Plane"))
    floor.set_actor_scale3d(unreal.Vector(30, 30, 1))
    black = unreal.load_asset("/Engine/EngineDebugMaterials/BlackUnlitMaterial")
    if black:
        floor.static_mesh_component.set_material(0, black)

    for i, (spath, t) in enumerate(items):
        sysobj = unreal.load_asset(spath)
        loc = BASE + unreal.Vector(0, (i - (len(items) - 1) / 2.0) * sp, 0)
        act = EAS.spawn_actor_from_class(unreal.NiagaraActor, loc, unreal.Rotator(0, 0, cfg.get("yaw", 0)))
        act.set_actor_label("VFXPREV_%d" % i)
        comp = act.niagara_component
        comp.set_asset(sysobj)
        comp.activate(True)
        steps = max(1, int(t / 0.01))
        comp.advance_simulation(steps, t / steps)
        comp.set_paused(True)
        print("PREV", i, t, loc)
