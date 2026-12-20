# set_retarget_source.py — marca o corpo da classe como Retarget Source de cada clipe dela
#
# O pelvis do SK_Mannequin é "Animation Scaled": sem essa referência a UE supõe que o clipe foi feito no Manny e
# escala a altura do quadril (o Martial ficava 7,5 cm acima do chão). Rodar depois de importar clipes. Pode repetir.
import unreal

EAL = unreal.EditorAssetLibrary
for cls, g in (("Barbarian", "F"), ("Templar", "F"), ("DarkMage", "F"), ("Alchemist", "M"), ("Martial", "M"), ("Assassin", "M")):
  body = unreal.load_asset(f"/Game/Characters/Umbra/{cls}V2/SK_Umbra{g}_{cls}_Body")
  n = loops = bad = 0
  for p in EAL.list_assets(f"/Game/Game/Animations/Combat/{cls}", recursive=False):
    a = unreal.load_asset(p)
    if not isinstance(a, unreal.AnimSequence) or not a.get_name().startswith("A_"):
      continue
    n += 1
    loops += bool(a.get_editor_property("loop"))
    if a.get_editor_property("retarget_source_asset") == body:
      continue      # já marcado: não regrava o arquivo
    a.set_editor_property("retarget_source_asset", body)
    bad += not EAL.save_loaded_asset(a, False)
  print("RETARGET", cls, n, "clipes,", loops, "em loop,", bad, "sem salvar")
