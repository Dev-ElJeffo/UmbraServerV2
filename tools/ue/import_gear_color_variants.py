# import_gear_color_variants.py — cria as MI_*_<Cor> e importa os ICO_*_<Cor> (Python do UE 5.6.1)
#
# Uso, com o editor FECHADO (Git Bash):
#   UMBRA_GEAR_CLASSES=darkmage bash tools/ue/run_ue_headless.sh tools/ue/import_gear_color_variants.py
#
# UMBRA_GEAR_CLASSES (obrigatória): classes do gear_color_sets.py, separadas por vírgula.
# Rodar de novo REGRAVA os parâmetros das variações: ajuste feito à mão no editor é perdido.
# Antes: umbra_gear_color_icons.py. Resultado em D:/UmbraArt/logs/gear_color_variants.txt
# (unreal.log não aparece no commandlet).
import os
import sys
import traceback
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gear_color_sets as C  # noqa: E402

LOG = "D:/UmbraArt/logs/gear_color_variants.txt"
MASTER = "M_Umbra_PBR_Master"
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()


def material(root, base, color, values):
  """Cria/atualiza a MI filha da original (herda as texturas) e devolve os problemas encontrados."""
  err = []
  folder, name = f"{root}/Materials/Variants", f"MI_{base}_{color}"
  path = f"{folder}/{name}"
  parent = unreal.load_asset(f"{root}/Materials/MI_{base}")
  if not parent:
    raise RuntimeError(f"material original não existe: {root}/Materials/MI_{base}")
  if EAL.does_asset_exist(path):
    mi = unreal.load_asset(path)
  else:
    mi = tools.create_asset(
      name, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
  MEL.set_material_instance_parent(mi, parent)
  for k, v in values.items():
    if isinstance(v, tuple):
      MEL.set_material_instance_vector_parameter_value(mi, k, unreal.LinearColor(*v, 1))
    else:
      MEL.set_material_instance_scalar_parameter_value(mi, k, v)
  MEL.update_material_instance(mi)

  if mi.get_base_material().get_name() != MASTER:
    err.append("master " + mi.get_base_material().get_name())
  for k, v in values.items():
    if isinstance(v, tuple):
      g = MEL.get_material_instance_vector_parameter_value(mi, k)
      diff = max(abs(a - b) for a, b in zip((g.r, g.g, g.b), v))
    else:
      diff = abs(MEL.get_material_instance_scalar_parameter_value(mi, k) - v)
    if diff > 1e-3:
      err.append("parâmetro " + k)
  tex = MEL.get_material_instance_texture_parameter_value(mi, "BaseColor")
  if not tex or tex.get_name() != f"T_{base}_BC":
    err.append("textura BaseColor")
  if not EAL.save_asset(path, False):
    err.append("salvar material")
  return err


def icon(root, base, color, exp):
  """Importa o PNG com as mesmas configurações de textura do ícone original."""
  png, path = f"{exp}/icons/ICO_{base}_{color}.png", f"{root}/ICO_{base}_{color}"
  if not os.path.exists(png):
    return ["falta " + png]
  t = unreal.AssetImportTask()
  t.filename, t.destination_path = png, root
  t.automated, t.replace_existing, t.save = True, True, False
  tools.import_asset_tasks([t])
  ico, old = unreal.load_asset(path), unreal.load_asset(f"{root}/ICO_{base}")
  for k in ("compression_settings", "mip_gen_settings", "lod_group", "srgb", "never_stream", "filter"):
    ico.set_editor_property(k, old.get_editor_property(k))
  return [] if EAL.save_asset(path, False) else ["salvar ícone"]


def main():
  os.makedirs(os.path.dirname(LOG), exist_ok=True)
  ok = bad = 0
  with open(LOG, "w", encoding="utf-8") as f:
    classes = [c.strip() for c in os.environ.get("UMBRA_GEAR_CLASSES", "").split(",") if c.strip()]
    if not classes or any(c not in C.CLASSES for c in classes):
      f.write(f"UMBRA_GEAR_CLASSES inválida: {classes}; opções: {list(C.CLASSES)}\n")
      return
    for cls in classes:
      c = C.CLASSES[cls]
      root = f"/Game/Characters/Umbra/{c['dir']}"
      for part in c["parts"]:
        base = f"{c['short']}_{c['tag']}_{part}"
        for color in C.METAL:
          try:
            err = material(root, base, color, C.params(cls, part, color)) + icon(root, base, color, c["exp"])
          except Exception:
            err = [traceback.format_exc()]
          if err:
            bad += 1
            f.write(f"{base}_{color}: {'; '.join(err)}\n")
          else:
            ok += 1
    f.write(f"ok {ok} com problema {bad}\n")


main()
