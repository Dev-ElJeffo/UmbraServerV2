# set_weapon_sockets.py — grava no SK_Mannequin os sockets de arma calculados no Blender
#
# Rodar no editor (execute_python). Fonte: D:/UmbraArt/anim/<classe>/sockets.json (umbra_anim_scene.py).
# Só mexe nos sockets por classe; os genéricos (HandGrip_R/L, WeaponBack), usados pelos NPCs, ficam iguais.
import glob
import json
import unreal

SK = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
mesh = unreal.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")
socks = {str(s.get_editor_property("socket_name")): s for s in (mesh.get_socket_by_index(i) for i in range(mesh.num_sockets()))}
for f in sorted(glob.glob("D:/UmbraArt/anim/*/sockets.json")):
  for name, d in json.load(open(f)).items():
    s = socks.get(name)
    if not s or str(s.get_editor_property("bone_name")) != d["bone"]:
      print("FALTA", name)
      continue
    p, y, r = d["pyr"]
    s.set_editor_property("relative_location", unreal.Vector(*d["loc"]))
    s.set_editor_property("relative_rotation", unreal.Rotator(pitch=p, yaw=y, roll=r))
    s.set_editor_property("relative_scale", unreal.Vector(1, 1, 1))
    print("OK", name)
print("salvo", unreal.EditorAssetLibrary.save_asset(SK, False))
