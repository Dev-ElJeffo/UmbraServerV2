# umbra_char_build.py — driver do pipeline de personagens (Blender 5.2, background)
#
# Uso:
#   blender.exe -b --factory-startup --python tools/blender/umbra_char_build.py -- base   female|male
#   blender.exe -b <base_X.blend>     --python tools/blender/umbra_char_build.py -- rig    female|male
#   blender.exe -b <base_X_skin.blend> --python tools/blender/umbra_char_build.py -- final  female|male
#   blender.exe -b <base_X_skin.blend> --python tools/blender/umbra_char_build.py -- qa     female|male <pasta_png>
#   blender.exe -b --factory-startup --python tools/blender/umbra_char_build.py -- all    female|male [<pasta_png>]
#
# Saídas em D:/UmbraArt/characters/_base/ (ver docs_main/GUIA_PIPELINE_PERSONAGENS_UE561.md).

import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import umbra_char_lib as L  # noqa: E402

bpy = L.bpy
BASE_DIR = L.ART_ROOT + "/_base"


def step_base(g):
  body, _ = L.build_base(g)
  L.save(f"{BASE_DIR}/base_{g}.blend")
  return {"base": body["clean_stats"], "landmarks": L.mesh_landmarks(body)}


def step_rig(g):
  rep = L.rig_body(g)
  ref = bpy.data.objects[L.GENDERS[g]["ref_mesh"]]
  ref.hide_set(True)
  ref.hide_render = True
  L.save(f"{BASE_DIR}/base_{g}_skin.blend")
  return rep


def step_final(g):
  rep = L.finalize_base(g, f"{BASE_DIR}/export")
  L.save(f"{BASE_DIR}/base_{g}_final.blend")
  return rep


def step_qa(g, out_dir):
  os.makedirs(out_dir, exist_ok=True)
  with bpy.data.libraries.load(L.QUINN_BLEND, link=False) as (src, dst):
    dst.actions = [a for a in src.actions if "RuinStrike" in a or "Idle_Combat" in a]
  body = next(o for o in bpy.data.objects if o.name.startswith("BODY_"))
  ref_arm = bpy.data.objects["REF_root"]
  arm = bpy.data.objects["root"]
  outs = []
  outs += L.deform_test(ref_arm, "A_Barb_F_RuinStrike", arm, [15, 30], f"{out_dir}/def_{g}", [body])
  outs += L.deform_test(ref_arm, "A_Barb_F_Idle_Combat", arm, [1], f"{out_dir}/idle_{g}", [body])
  return {"renders": outs}


def main():
  argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
  if len(argv) < 2:
    print(__doc__ if __doc__ else "uso: -- <base|rig|final|qa|all> <female|male> [pasta]")
    return
  cmd, g = argv[0], argv[1]
  rep = {}
  if cmd == "base":
    rep = step_base(g)
  elif cmd == "rig":
    rep = step_rig(g)
  elif cmd == "final":
    rep = step_final(g)
  elif cmd == "qa":
    rep = step_qa(g, argv[2])
  elif cmd == "all":
    rep["base"] = step_base(g)
    rep["rig"] = step_rig(g)
    if len(argv) > 2:
      bpy.ops.wm.open_mainfile(filepath=f"{BASE_DIR}/base_{g}_skin.blend")
      rep["qa"] = step_qa(g, argv[2])
    bpy.ops.wm.open_mainfile(filepath=f"{BASE_DIR}/base_{g}_skin.blend")
    rep["final"] = step_final(g)
  print("@@JSON@@" + json.dumps(rep, default=str))


main()
