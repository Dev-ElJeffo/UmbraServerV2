# import_weapon_icons.py — importa os ICO_Weapon_<Classe>_<Cor> (armas lendárias nível 50) no UE 5.6.1
#
# Rodar no editor (execute_python) ou sem janela (run_ue_headless.sh), com o PIE fechado. Pode repetir: substitui.
# Antes: tools/blender/umbra_weapon_icons.py. Depois: www/umbra_api/scripts/set_level50_weapon_icons.sql
# Configurações de textura copiadas de um ícone de conjunto (mesmo visual no inventário).
import os

import unreal

SRC = "D:/UmbraArt/weapons/export/icons/"
DEST = "/Game/Models/weapons/Icons"
REF = "/Game/Characters/Umbra/BarbarianV2/ICO_Barb_F_Chest_Black"
CLASSES = ("Barbarian", "DarkMage", "Alchemist", "Assassin", "Templar", "Martial")
COLORS = ("Black", "Blue", "Purple", "Green")
EAL = unreal.EditorAssetLibrary


def import_icons(src, dest, names):
  """Importa <src>/<nome>.png em <dest> com as configurações de textura do ícone de referência."""
  ref = unreal.load_asset(REF)
  tools = unreal.AssetToolsHelpers.get_asset_tools()
  ok, bad = 0, []
  for nm in names:
    png = f"{src}{nm}.png"
    if not os.path.exists(png):
      bad.append("falta " + png)
      continue
    t = unreal.AssetImportTask()
    t.filename, t.destination_path = png, dest
    t.automated, t.replace_existing, t.save = True, True, False
    tools.import_asset_tasks([t])
    ico = unreal.load_asset(f"{dest}/{nm}")
    for k in ("compression_settings", "mip_gen_settings", "lod_group", "srgb", "never_stream", "filter"):
      ico.set_editor_property(k, ref.get_editor_property(k))
    if EAL.save_asset(f"{dest}/{nm}", False):
      ok += 1
    else:
      bad.append("salvar " + nm)
  print(f"[import_icons] {dest}: ok={ok} erros={bad}")


if globals().get("UMBRA_ICON_SET", "weapons") == "weapons":
  import_icons(SRC, DEST, [f"ICO_Weapon_{c}_{k}" for c in CLASSES for k in COLORS])
