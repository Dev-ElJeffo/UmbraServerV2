# import_quad_anims.py — importa no UE 5.6.1 o kit de animações dos quadrúpedes (tools/blender/umbra_anim_quad.py).
#
# Dentro do editor (Output Log > Python):
#   exec(open('D:/UmbraServerV2/tools/ue/import_quad_anims.py', encoding='utf-8').read())
# Ou com o editor FECHADO:  bash tools/ue/run_ue_headless.sh tools/ue/import_quad_anims.py
# Só alguns modelos:  UMBRA_QUAD_MODELS = ['Grimfang']  antes do exec.
#
# Por modelo, de D:/UmbraArt/enemies/_quad_kit/<Nome>/export/A_<Nome>_<Clipe>.fbx:
#   -> /Game/Enemies/<Nome>/Anims/A_<Nome>_<Clipe> no SK_UmbraQuadruped_Skeleton (30 fps, sem root motion)
#   Idle/Walk/Trot em loop; Retarget Source = SK_<Nome> (a pelvis "Animation Scaled" não reescala: cada clipe já
#   foi feito nas proporções do próprio modelo, como no set_retarget_source.py das classes).
# Guia: docs_main/GUIA_KIT_QUADRUPEDE_UE561.md
import os

import unreal

EAL = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
KIT = "D:/UmbraArt/enemies/_quad_kit"
ROOT = "/Game/Enemies"
QUAD_SKEL = ROOT + "/_Shared/SK_UmbraQuadruped_Skeleton"
MODELS = ["BoneHound", "StitchedCarcass", "Grimfang"]
LOOPS = ("Idle", "Walk", "Trot")


def log(msg):
  unreal.log("[UmbraQuadAnimImport] " + msg)
  print(msg)


def import_clip(fbx, dst, name, skel):
  ui = unreal.FbxImportUI()
  ui.import_mesh = False
  ui.import_as_skeletal = True
  ui.import_animations = True
  ui.import_materials = ui.import_textures = False
  ui.create_physics_asset = False
  ui.mesh_type_to_import = unreal.FBXImportType.FBXIT_ANIMATION
  ui.skeleton = skel
  d = ui.anim_sequence_import_data
  d.set_editor_property("import_uniform_scale", 1.0)
  d.set_editor_property("animation_length", unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
  d.set_editor_property("remove_redundant_keys", False)
  d.set_editor_property("import_bone_tracks", True)
  t = unreal.AssetImportTask()
  t.filename, t.destination_path, t.destination_name = fbx, dst, name
  t.automated, t.replace_existing, t.save = True, True, False
  t.options = ui
  TOOLS.import_asset_tasks([t])
  path = f"{dst}/{name}"
  if EAL.does_asset_exist(path):
    return unreal.load_asset(path)
  # algumas versões acrescentam o nome da take: procura o que entrou na pasta
  for p in EAL.list_assets(dst, recursive=False):
    if p.split(".")[0].split("/")[-1].startswith(name):
      return unreal.load_asset(p)
  return None


def import_model(name):
  src = f"{KIT}/{name}/export"
  if not os.path.isdir(src):
    log(f"{name}: sem {src} (rode o umbra_anim_quad.py antes)")
    return 0
  skel = unreal.load_asset(QUAD_SKEL)
  if skel is None:
    raise RuntimeError(f"esqueleto ausente: {QUAD_SKEL} (importe os quadrúpedes com import_enemies.py)")
  body = unreal.load_asset(f"{ROOT}/{name}/SK_{name}")
  dst = f"{ROOT}/{name}/Anims"
  EAL.make_directory(dst)
  n = 0
  for f in sorted(os.listdir(src)):
    if not (f.startswith(f"A_{name}_") and f.endswith(".fbx")):
      continue
    clip = f[:-4]
    a = import_clip(f"{src}/{f}", dst, clip, skel)
    if not isinstance(a, unreal.AnimSequence):
      log(f"!! {clip}: import falhou")
      continue
    a.set_editor_property("loop", clip.split("_")[-1] in LOOPS)
    a.set_editor_property("enable_root_motion", False)
    if body is not None:
      a.set_editor_property("retarget_source_asset", body)
    EAL.save_loaded_asset(a, False)
    n += 1
    log(f"{clip}: {a.get_play_length():.2f} s, loop={a.get_editor_property('loop')}")
  log(f"{name}: {n} clipes em {dst}")
  return n


def main():
  models = globals().get("UMBRA_QUAD_MODELS") or MODELS
  total = sum(import_model(m) for m in models)
  log(f"total: {total} clipes")


main()
