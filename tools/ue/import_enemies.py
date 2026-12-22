# import_enemies.py — importa no UE 5.6.1 os inimigos exportados pelo tools/blender/umbra_enemy_rig.py.
#
# Roda DENTRO do editor (MCP system_control.execute_python ou Output Log > Python), em lotes de 2-3 chaves
# (texturas 4K de uma vez estouram a VRAM do editor):
#   UMBRA_ENEMY_KEYS = ['sentinel', 'archer']
#   exec(open('D:/UmbraServerV2/tools/ue/import_enemies.py', encoding='utf-8').read())
#
# Por chave, de D:/UmbraArt/enemies/<chave>/export/:
#   textures/T_<Nome>_BC|ORM|N.png -> /Game/Enemies/<Nome>/Textures (N com verde invertido: normal OpenGL do glTF)
#   MI_<Nome> (pai M_Umbra_PBR_Master) -> corpo e peças (o gerador usa um material só por criatura)
#   SK_<Nome>.fbx -> humanoide no SK_Mannequin; quadrúpede no SK_UmbraQuadruped_Skeleton (o 1º cria o esqueleto)
#   SM_<Nome>_<Peça>.fbx -> Static Mesh (vai no socket HandGrip_R/L pelo npc_templates.*_hand_mesh_path)
# Guia: docs_main/GUIA_RIG_INIMIGOS_UE561.md
import os

import unreal

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
ART = "D:/UmbraArt/enemies"
ROOT = "/Game/Enemies"
MASTER = "/Game/Characters/Umbra/Materials/M_Umbra_PBR_Master"
MANNY_SKEL = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
QUAD_SKEL = ROOT + "/_Shared/SK_UmbraQuadruped_Skeleton"

# chave -> (Nome, tipo). Mesma tabela do ENEMIES do umbra_enemy_rig.py.
ENEMIES = {
  "sentinel": ("Sentinel", "humanoid"), "archer": ("BoneArcher", "humanoid"), "acolyte": ("Acolyte", "humanoid"),
  "ghoul": ("Ghoul", "humanoid"), "bone_hound": ("BoneHound", "quadruped"),
  "fallen_knight": ("FallenKnight", "humanoid"), "bone_weaver": ("BoneWeaver", "humanoid"),
  "stitched_carcass": ("StitchedCarcass", "quadruped"), "mordrek": ("Mordrek", "humanoid"),
  "grimfang": ("Grimfang", "quadruped"), "vael_thorn": ("VaelThorn", "humanoid"),
}


def log(msg):
  unreal.log("[UmbraEnemyImport] " + msg)
  print(msg)


def run(path, dst, name, options=None):
  t = unreal.AssetImportTask()
  t.filename, t.destination_path, t.destination_name = path, dst, name
  t.automated, t.replace_existing, t.save = True, True, False
  if options:
    t.options = options
  TOOLS.import_asset_tasks([t])
  return unreal.load_asset(f"{dst}/{name}")


def texture(src, dst, name, kind):
  path = f"{src}/textures/{name}.png"
  if not os.path.exists(path):
    return None
  t = run(path, dst, name)
  C = unreal.TextureCompressionSettings
  t.set_editor_property("srgb", kind == "BC")
  t.set_editor_property("compression_settings", {"BC": C.TC_DEFAULT, "ORM": C.TC_MASKS, "N": C.TC_NORMALMAP}[kind])
  if kind == "N":
    t.set_editor_property("flip_green_channel", True)
  EAL.save_loaded_asset(t, False)
  return t


def material(src, base, name):
  tx = {p: texture(src, base + "/Textures", f"T_{name}_{k}", k) for p, k in
        (("BaseColor", "BC"), ("ORM", "ORM"), ("Normal", "N"))}
  mpath = f"{base}/Materials/MI_{name}"
  mi = unreal.load_asset(mpath) if EAL.does_asset_exist(mpath) else TOOLS.create_asset(
    f"MI_{name}", base + "/Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
  MEL.set_material_instance_parent(mi, unreal.load_asset(MASTER))
  if tx["Normal"] is None:
    tx["Normal"] = unreal.load_asset("/Engine/EngineMaterials/FlatNormal")
  for p, t in tx.items():
    if t:
      MEL.set_material_instance_texture_parameter_value(mi, p, t)
  MEL.update_material_instance(mi)
  EAL.save_loaded_asset(mi, False)
  return mi


def skeletal(src, base, name, kind, mi):
  ui = unreal.FbxImportUI()
  ui.import_mesh = ui.import_as_skeletal = True
  ui.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH
  ui.import_animations = ui.import_materials = ui.import_textures = False
  ui.create_physics_asset = False
  creating_quad = False
  if kind == "humanoid":
    ui.skeleton = unreal.load_asset(MANNY_SKEL)
  elif EAL.does_asset_exist(QUAD_SKEL):
    ui.skeleton = unreal.load_asset(QUAD_SKEL)
  else:
    creating_quad = True  # 1º quadrúpede: o import cria SK_<Nome>_Skeleton, que vira o compartilhado
  d = ui.skeletal_mesh_import_data
  d.set_editor_property("import_uniform_scale", 1.0)
  d.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS)
  sk = run(f"{src}/SK_{name}.fbx", base, f"SK_{name}", ui)
  if sk is None:
    raise RuntimeError(f"import falhou: SK_{name}")
  if creating_quad:
    made = sk.get_editor_property("skeleton")
    old = made.get_path_name().split(".")[0]
    EAL.make_directory(ROOT + "/_Shared")
    if not EAL.rename_asset(old, QUAD_SKEL):
      raise RuntimeError(f"não consegui mover {old} para {QUAD_SKEL}")
    log(f"esqueleto quadrúpede compartilhado criado: {QUAD_SKEL}")
  mats = []
  for m in sk.get_editor_property("materials"):  # o iterador devolve cópias: montar a lista nova
    m.set_editor_property("material_interface", mi)
    mats.append(m)
  sk.set_editor_property("materials", mats)
  EAL.save_loaded_asset(sk, False)
  b = sk.get_bounds()
  return sk, round(b.box_extent.z * 2), sk.get_editor_property("skeleton").get_name()


def static_parts(src, base, name, mi):
  out = []
  for f in sorted(os.listdir(src)):
    if not (f.startswith(f"SM_{name}_") and f.endswith(".fbx")):
      continue
    sm_name = f[:-4]
    ui = unreal.FbxImportUI()
    ui.import_mesh, ui.import_as_skeletal = True, False
    ui.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    ui.import_materials = ui.import_textures = ui.import_animations = False
    d = ui.static_mesh_import_data
    d.set_editor_property("combine_meshes", True)
    d.set_editor_property("auto_generate_collision", False)
    d.set_editor_property("generate_lightmap_u_vs", False)
    d.set_editor_property("import_uniform_scale", 1.0)
    sm = run(f"{src}/{f}", base, sm_name, ui)
    if sm is None:
      log(f"  falhou: {sm_name}")
      continue
    for i in range(len(sm.static_materials)):
      sm.set_material(i, mi)
    EAL.save_loaded_asset(sm, False)
    b = sm.get_bounds()
    out.append((sm_name, [round(b.box_extent.x * 2), round(b.box_extent.y * 2), round(b.box_extent.z * 2)]))
  return out


def import_enemy(key):
  name, kind = ENEMIES[key]
  src = f"{ART}/{key}/export"
  base = f"{ROOT}/{name}"
  if not os.path.exists(f"{src}/SK_{name}.fbx"):
    log(f"{key}: sem SK_{name}.fbx em {src} (rodar o umbra_enemy_rig.py antes)")
    return
  mi = material(src, base, name)
  sk, h, skel = skeletal(src, base, name, kind, mi)
  parts = static_parts(src, base, name, mi)
  log(f"{key}: SK_{name} altura {h} cm, esqueleto {skel}; peças {parts}")


for _k in globals().get("UMBRA_ENEMY_KEYS", []):
  import_enemy(_k)
