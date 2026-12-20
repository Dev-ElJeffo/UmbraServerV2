# import_class_gear.py — importa no UE 5.6.1 o que o umbra_gear_rig.py exportou (Python do editor).
#
# Definir CLS/SHORT/TAG/PARTS/KIND antes de executar (ou usar pelo MCP, prefixando as variáveis).
#   TWO_SIDED (opcional) = partes de uma camada só com o verso à vista (capa, gola, cano da bota)
#   KIND "tex"  = texturas + MI de cada parte;  "mesh" = SKM + materiais;  "icon" = ícones
# Rodar em lotes de 2-3 partes: texturas 4K de uma vez estouram a VRAM do editor.
import os
import unreal

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
SRC = f"D:/UmbraArt/characters/{CLS.lower()}_{TAG.lower()}/export"
ROOT = f"/Game/Characters/Umbra/{CLS}V2"
MASTER = "/Game/Characters/Umbra/Materials/M_Umbra_PBR_Master"
TWO_SIDED = globals().get("TWO_SIDED", ())
tools = unreal.AssetToolsHelpers.get_asset_tools()


def run(path, dst, name, options=None):
  t = unreal.AssetImportTask()
  t.filename, t.destination_path, t.destination_name = path, dst, name
  t.automated, t.replace_existing, t.save = True, True, False
  if options:
    t.options = options
  tools.import_asset_tasks([t])
  return unreal.load_asset(f"{dst}/{name}")


def texture(part, kind):
  name = f"T_{SHORT}_{TAG}_{part}_{kind}"
  path = f"{SRC}/textures/{name}.png"
  if not os.path.exists(path):
    return None
  t = run(path, ROOT + "/textures", name)
  C = unreal.TextureCompressionSettings
  t.set_editor_property("srgb", kind == "BC")
  t.set_editor_property("compression_settings", {"BC": C.TC_DEFAULT, "ORM": C.TC_MASKS, "N": C.TC_NORMALMAP}[kind])
  if kind == "N":
    t.set_editor_property("flip_green_channel", True)
  EAL.save_loaded_asset(t, False)
  return t


def do_tex(part):
  tx = {"BaseColor": texture(part, "BC"), "ORM": texture(part, "ORM"), "Normal": texture(part, "N")}
  name, d = f"MI_{SHORT}_{TAG}_{part}", ROOT + "/Materials"
  mi = unreal.load_asset(f"{d}/{name}") if EAL.does_asset_exist(f"{d}/{name}") else tools.create_asset(
    name, d, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
  MEL.set_material_instance_parent(mi, unreal.load_asset(MASTER))
  if part in TWO_SIDED:
    o = mi.get_editor_property("base_property_overrides")
    o.set_editor_property("override_two_sided", True)
    o.set_editor_property("two_sided", True)
    mi.set_editor_property("base_property_overrides", o)
  if tx["Normal"] is None:  # sem normal map: usar a plana (a padrão do master tem relevo)
    tx["Normal"] = unreal.load_asset("/Engine/EngineMaterials/FlatNormal")
  for p, t in tx.items():
    if t:
      MEL.set_material_instance_texture_parameter_value(mi, p, t)
  MEL.update_material_instance(mi)
  EAL.save_loaded_asset(mi, False)
  print("TEX", part, {p: (t.blueprint_get_size_x() if t else None) for p, t in tx.items()})


def do_mesh(part):
  name = f"SK_Umbra{TAG}_{CLS}_{part}"
  ui = unreal.FbxImportUI()
  ui.import_mesh = ui.import_as_skeletal = True
  ui.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH
  ui.skeleton = unreal.load_asset("/Game/Characters/Mannequins/Meshes/SK_Mannequin")
  ui.import_animations = ui.import_materials = ui.import_textures = ui.create_physics_asset = False
  d = ui.skeletal_mesh_import_data
  d.set_editor_property("import_uniform_scale", 1.0)
  d.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS)
  d.set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)  # máscara do tecido
  sk = run(f"{SRC}/{name}.fbx", ROOT, name, ui)
  mi = unreal.load_asset(f"{ROOT}/Materials/MI_{SHORT}_{TAG}_{part}")
  mats = []
  for m in sk.get_editor_property("materials"):  # o iterador devolve cópias: montar a lista nova
    m.set_editor_property("material_interface", mi)
    mats.append(m)
  sk.set_editor_property("materials", mats)
  EAL.save_loaded_asset(sk, False)
  b = sk.get_bounds()
  print("MESH", part, sk.get_editor_property("skeleton").get_name(), "altura", round(b.box_extent.z * 2, 1),
        [(str(m.get_editor_property("material_slot_name")), m.get_editor_property("material_interface").get_name())
         for m in sk.get_editor_property("materials")])


def do_icon(part):
  name = f"ICO_{SHORT}_{TAG}_{part}"
  if not os.path.exists(f"{SRC}/icons/{name}.png"):
    return
  t = run(f"{SRC}/icons/{name}.png", ROOT, name)
  t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
  t.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
  t.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
  EAL.save_loaded_asset(t, False)
  print("ICON", part, t.blueprint_get_size_x())


for _p in PARTS:
  {"tex": do_tex, "mesh": do_mesh, "icon": do_icon}[KIND](_p)
