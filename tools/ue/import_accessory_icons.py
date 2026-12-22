# import_accessory_icons.py — importa os ICO_Acc_<Peça>_<Cor> (joias dos conjuntos nível 50) no UE 5.6.1
#
# Rodar no editor (execute_python) com o PIE fechado. Pode repetir: substitui.
# Antes: tools/blender/umbra_accessory_icons.py. Depois: www/umbra_api/scripts/set_level50_accessory_icons.sql
# Usa import_icons() de import_weapon_icons.py (mesmas configurações de textura dos ícones dos conjuntos).
import os

HERE = os.path.dirname(os.path.abspath(__file__)) if "__file__" in globals() else "D:/UmbraServerV2/tools/ue"
NS = {"UMBRA_ICON_SET": "none"}
exec(compile(open(os.path.join(HERE, "import_weapon_icons.py"), encoding="utf-8").read(), "import_weapon_icons.py", "exec"), NS)

PIECES = ("Ring", "Necklace", "Earring", "Bracelet", "Belt")
NS["import_icons"]("D:/UmbraArt/accessories/icons/", "/Game/Models/Accessories/Icons",
                   [f"ICO_Acc_{p}_{c}" for p in PIECES for c in NS["COLORS"]])
