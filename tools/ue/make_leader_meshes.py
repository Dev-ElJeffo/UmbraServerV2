# make_leader_meshes.py — cria a malha líder (invisível) de cada classe com as proporções do próprio corpo
#
# O personagem toca a animação numa malha invisível e o corpo e as peças a seguem (Leader Pose). Com a Quinn de líder,
# braços, mãos e dedos dos corpos V2 eram puxados para as medidas dela. Aqui cada classe ganha SK_..._Leader: cópia do
# corpo com todos os slots em MAT_Translucent e a física do manequim. Cadastro: set_class_leader_meshes.sql.
# A altura do quadril depende também do Retarget Source dos clipes: tools/ue/set_retarget_source.py.
# Rodar no editor (execute_python). Pode repetir.
import unreal

EAL = unreal.EditorAssetLibrary
P = "/Game/Characters/Umbra/"
HIDE = unreal.load_asset("/Game/Models/char01rig/char001/MAT_Translucent")
PHYS = unreal.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple").get_editor_property("physics_asset")
for cls, g in (("Barbarian", "F"), ("Templar", "F"), ("DarkMage", "F"), ("Alchemist", "M"), ("Martial", "M"), ("Assassin", "M")):
  src = f"{P}{cls}V2/SK_Umbra{g}_{cls}_Body"
  dst = f"{P}{cls}V2/SK_Umbra{g}_{cls}_Leader"
  m = unreal.load_asset(dst) if EAL.does_asset_exist(dst) else EAL.duplicate_asset(src, dst)
  mats = list(m.get_editor_property("materials"))
  for x in mats:
    x.set_editor_property("material_interface", HIDE)
  m.set_editor_property("materials", mats)
  m.set_editor_property("physics_asset", PHYS)
  ok = EAL.save_loaded_asset(m)
  print(dst, ok, [x.material_interface.get_name() for x in m.materials], m.get_editor_property("physics_asset").get_name())
