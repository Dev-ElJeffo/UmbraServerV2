# export_ue_textures.py — exporta texturas que já estão no projeto UE para o formato do pack de terreno.
#
# Lê "ue_imports" de tools/ue/terrain_biomes.json. Cada entrada é uma variação ("<Categoria> <N>") com os
# paths dos assets de cor, normal e máscara (ORDp do Megascans ou ORM do Fab). Exporta o ARQUIVO-FONTE
# guardado no asset (sem perda da compressão do UE) para:
#   D:/UmbraArt/textures/_ue_export/<Set>/{color,normal,mask}.<png|tga|bmp|jpg>  + manifest.json
# Depois, pack_terrain_layers.py converte isso para o padrão do pack (<N>_diffuseOriginal, <N>_normal...).
#
# Uso (MCP execute_python, código inline):
#   exec(open(r"D:/UmbraServerV2/tools/ue/export_ue_textures.py", encoding="utf-8").read())
import json
import os

import unreal

CONFIG_PATH = r"D:/UmbraServerV2/tools/ue/terrain_biomes.json"


def export_one(asset_path, out_base):
    """Exporta no primeiro formato que o UE aceitar para a fonte daquele asset (o exportador PNG
    recusa algumas fontes do Megascans). Retorna o arquivo gerado ou None."""
    tex = unreal.load_asset(asset_path)
    if tex is None:
        print(f"[export] não achei {asset_path}")
        return None
    # Megascans (Bridge) guarda a fonte em EXR float: só o exportador EXR aceita.
    for ext in (".png", ".tga", ".exr"):
        out_file = out_base + ext
        task = unreal.AssetExportTask()
        task.object = tex
        task.filename = out_file
        task.automated = True
        task.prompt = False
        task.replace_identical = True
        if unreal.Exporter.run_asset_export_task(task) and os.path.isfile(out_file):
            return out_file
    print(f"[export] falha ao exportar {asset_path} (png/tga/bmp/jpg)")
    return None


def main():
    with open(CONFIG_PATH, encoding="utf-8") as f:
        cfg = json.load(f)
    root = os.path.join(cfg["source_root"], "_ue_export")
    entries = cfg.get("ue_imports", {})
    done = 0
    for set_name, e in entries.items():
        cat, num = set_name.rsplit(" ", 1)
        sid = cat.replace(" ", "_") + "_" + num
        out_dir = os.path.join(root, sid)
        os.makedirs(out_dir, exist_ok=True)
        files = {}
        for key in ("color", "normal", "mask"):
            if not e.get(key):
                continue
            out = export_one(e[key], os.path.join(out_dir, key))
            if out:
                files[key] = out
        with open(os.path.join(out_dir, "manifest.json"), "w", encoding="utf-8") as f:
            json.dump({"set": set_name, "mask_type": e.get("mask_type", "ORM"), "files": files,
                       "source": e}, f, ensure_ascii=False, indent=2)
        done += 1
        print(f"[export] {set_name}: {sorted(files)}")
    print(f"[export] fim ({done} variações em {root})")


main()
