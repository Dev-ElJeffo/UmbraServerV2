# import_combo_anims.py — importa no UE 5.6.1 os golpes do combo do ataque básico (F3 do PLANO_FLUIDEZ_COMBATE_UE561).
#
# Dentro do editor (Output Log > Python), com o PIE fechado:
#   exec(open('D:/UmbraServerV2/tools/ue/import_combo_anims.py', encoding='utf-8').read())
# Só algumas classes:  UMBRA_COMBO_CLASSES = ['Barbarian']  antes do exec.
#
# Por classe, de D:/UmbraArt/anim/<pasta>/UmbraAnimExport/<prefixo>Combo_<n>.fbx:
#   -> /Game/Game/Animations/Combat/<Classe>/<prefixo>Combo_<n> no esqueleto dos clipes da classe (o do BasicAttack_A),
#      Retarget Source Asset = corpo da classe (como o tools/ue/set_retarget_source.py).
# As marcas UmbraContact / UmbraLink / UmbraCancel (quadros em STRIKES) entram depois, pelo EngineWire
# (animation_physics.edit_animation add_notify com notifyName) ou à mão (Add Notify > New Notify...):
# a API Python só cria notify com o nome da classe. O script imprime a lista para conferir.
# Guia: docs_main/GUIA_FLUIDEZ_COMBATE_UE561.md §10.
import os

import unreal

EAL = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()

# classe -> (sexo do corpo, pasta no D:/UmbraArt/anim, prefixo, {golpe: (contato, ligação, cancelamento) em quadros a 30 fps})
STRIKES = {
  "Barbarian": ("F", "barbarian_f", "A_Barb_F_", {
    "Combo_1": (8, 11, 14),
    "Combo_2": (10, 13, 16),
    "Combo_3": (10, 13, 16),
    "Combo_4": (10, 13, 16),
    "Combo_5": (11, 14, 17),
  }),
}


def log(msg):
  unreal.log("[UmbraComboImport] " + msg)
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
  return unreal.load_asset(path) if EAL.does_asset_exist(path) else None


def import_class(cls):
  sex, folder, pre, strikes = STRIKES[cls]
  dst = f"/Game/Game/Animations/Combat/{cls}"
  ref = unreal.load_asset(f"{dst}/{pre}BasicAttack_A")
  if not ref:
    log(f"!! {cls}: {pre}BasicAttack_A não encontrado (esqueleto de referência)")
    return
  skel = ref.get_editor_property("skeleton")
  body = unreal.load_asset(f"/Game/Characters/Umbra/{cls}V2/SK_Umbra{sex}_{cls}_Body")
  for clip, (contact, link, cancel) in strikes.items():
    fbx = f"D:/UmbraArt/anim/{folder}/UmbraAnimExport/{pre}{clip}.fbx"
    if not os.path.isfile(fbx):
      log(f"!! sem FBX: {fbx}")
      continue
    a = import_clip(fbx, dst, pre + clip, skel)
    if not a:
      log(f"!! falhou: {pre}{clip}")
      continue
    a.set_editor_property("loop", False)
    a.set_editor_property("enable_root_motion", False)
    if body:
      a.set_editor_property("retarget_source_asset", body)
    ok = EAL.save_loaded_asset(a, False)
    log(f"COMBO {dst}/{pre}{clip} {a.get_play_length():.3f}s salvo={ok} "
        f"marcas: UmbraContact f{contact}, UmbraLink f{link}, UmbraCancel f{cancel}")


for c in (globals().get("UMBRA_COMBO_CLASSES") or list(STRIKES)):
  import_class(c)
