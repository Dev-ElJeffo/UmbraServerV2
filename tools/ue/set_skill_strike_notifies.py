# set_skill_strike_notifies.py — reimporta no UE 5.6.1 os clipes de skill refeitos e prepara as marcas do golpe.
#
# Dentro do editor (Output Log > Python), com o PIE fechado:
#   exec(open('D:/UmbraServerV2/tools/ue/set_skill_strike_notifies.py', encoding='utf-8').read())
# Só alguns clipes:  UMBRA_SKILL_CLIPS = ['CrushingImpact']  antes do exec.
#
# De D:/UmbraArt/anim/<pasta>/UmbraAnimExport/<prefixo><Clipe>.fbx -> /Game/Game/Animations/Combat/<Classe>/<prefixo><Clipe>,
# no esqueleto dos clipes da classe (o do BasicAttack_A), Retarget Source Asset = corpo da classe.
# Tira as marcas UmbraContact / UmbraLink / UmbraCancel antigas; as novas (quadros em SKILLS, 30 fps) entram depois
# pelo EngineWire (animation_physics.edit_animation add_notify com notifyName) ou à mão (Add Notify > New Notify...):
# a API Python só cria notify com o nome da classe. O script imprime a lista para conferir.
#
# Emenda (GUIA_FLUIDEZ_COMBATE_UE561 §11): UmbraLink = daqui o próximo comando guardado (básico ou skill) sai;
# UmbraCancel = daqui andar corta a recuperação. Todo clipe termina na guarda, a mesma do início do combo.
import os

import unreal

EAL = unreal.EditorAssetLibrary
ANL = unreal.AnimationLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
MARKS = ("UmbraContact", "UmbraLink", "UmbraCancel")

# classe -> (sexo do corpo, pasta no D:/UmbraArt/anim, prefixo, {clipe: (contato, ligação, cancelamento) em quadros})
# O contato é o tempo de cast do servidor (ou o hit_window_ms na skill instantânea): não mudar sem mudar o banco.
SKILLS = {
  "Barbarian": ("F", "barbarian_f", "A_Barb_F_", {
    "CrushingImpact": (24, 30, 34),     # pouso do salto (cast 800 ms, leap_takeoff_ms 200)
    "RuinStrike": (15, 21, 25),
    "WildCharge": (9, 16, 19),
    "WarCry": (30, 44, 47),
    "Stomp": (9, 15, 20),
    "RendingCut": (9, 19, 22),          # 2o golpe no f15 (hit do servidor)
    "ChainThrow": (9, 22, 25),
    "InstinctRecovery": (45, 50, 53),
    "PrimalRetaliation": (9, 16, 19),
    "CrimsonFrenzy": (15, 24, 28),
    "AvatarRuin": (60, 66, 69),
  }),
}


def log(msg):
  unreal.log("[UmbraSkillImport] " + msg)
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


def import_class(cls, only):
  sex, folder, pre, clips = SKILLS[cls]
  dst = f"/Game/Game/Animations/Combat/{cls}"
  ref = unreal.load_asset(f"{dst}/{pre}BasicAttack_A")
  if not ref:
    log(f"!! {cls}: {pre}BasicAttack_A não encontrado (esqueleto de referência)")
    return
  skel = ref.get_editor_property("skeleton")
  body = unreal.load_asset(f"/Game/Characters/Umbra/{cls}V2/SK_Umbra{sex}_{cls}_Body")
  for clip, (contact, link, cancel) in clips.items():
    if only and clip not in only:
      continue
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
    for n in MARKS:
      ANL.remove_animation_notify_events_by_name(a, n)
    ok = EAL.save_loaded_asset(a, False)
    log(f"SKILL {dst}/{pre}{clip} {a.get_play_length():.3f}s salvo={ok} "
        f"marcas: UmbraContact f{contact}, UmbraLink f{link}, UmbraCancel f{cancel}")


for c in SKILLS:
  import_class(c, globals().get("UMBRA_SKILL_CLIPS"))
