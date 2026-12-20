# import_cc_icons.py — reimporta os ícones de efeito (todos os T_CC_*.png) por cima dos assets atuais.
#
# Antes: python tools/textures/make_cc_icons.py UmbraEternumUE/Content/Widgets/UI/Status/Source
# Uso (editor aberto, fora do PIE): exec(open(r"D:/UmbraServerV2/tools/ue/import_cc_icons.py", encoding="utf-8").read())
import glob
import os

import unreal

SRC = r"D:/UmbraServerV2/UmbraEternumUE/Content/Widgets/UI/Status/Source/"
DST = "/Game/Widgets/UI/Status/Source"

for name in sorted(os.path.basename(p)[:-4] for p in glob.glob(SRC + "T_CC_*.png")):
    task = unreal.AssetImportTask()
    for key, value in dict(filename=SRC + name + ".png", destination_path=DST, destination_name=name,
                           automated=True, replace_existing=True, save=False).items():
        task.set_editor_property(key, value)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = unreal.load_asset(DST + "/" + name)
    # UI sem compressão em bloco; com mips, porque o ícone de 256 px aparece com 16 a 32 px.
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SHARPEN2)
    tex.set_editor_property("filter", unreal.TextureFilter.TF_TRILINEAR)
    tex.set_editor_property("never_stream", True)
    tex.set_editor_property("srgb", True)
    print("[cc]", name, tex.blueprint_get_size_x(), "salvo", unreal.EditorAssetLibrary.save_loaded_asset(tex, False))
