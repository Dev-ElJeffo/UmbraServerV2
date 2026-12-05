# exr_to_png_blender.py — converte os EXR exportados do UE (fonte dos Megascans) para PNG 8 bits.
#
# O Python do sistema não lê EXR; o Blender lê. Roda em background, sem abrir janela:
#   "C:\Program Files\Blender Foundation\Blender 5.2\blender.exe" -b --python tools/textures/exr_to_png_blender.py
#
# Para cada D:/UmbraArt/textures/_ue_export/<Set>/*.exr gera o .png ao lado:
#   color.exr  → valores lineares convertidos para sRGB (é assim que o UE guarda a fonte float de cor)
#   normal/mask → dado cru (0..1 → 0..255), sem conversão de cor
import glob
import os

import bpy
import numpy as np

ROOT = r"D:/UmbraArt/textures/_ue_export"


def linear_to_srgb(x):
    x = np.clip(x, 0.0, 1.0)
    return np.where(x <= 0.0031308, x * 12.92, 1.055 * np.power(x, 1.0 / 2.4) - 0.055)


def convert(path):
    out = os.path.splitext(path)[0] + ".png"
    img = bpy.data.images.load(path, check_existing=False)
    img.colorspace_settings.name = "Non-Color"  # lê o float cru, sem transformação de cor
    w, h = img.size
    px = np.empty(w * h * 4, dtype=np.float32)
    img.pixels.foreach_get(px)
    px = px.reshape(h, w, 4)
    is_color = os.path.basename(path).startswith("color")
    rgb = px[:, :, :3]
    stats = f"média {rgb.mean():.3f} máx {rgb.max():.3f}"
    if is_color:
        rgb = linear_to_srgb(rgb)
    rgb = np.clip(rgb, 0.0, 1.0)
    outimg = bpy.data.images.new("conv", w, h, alpha=False, float_buffer=False)
    outimg.colorspace_settings.name = "Non-Color"
    flat = np.concatenate([rgb, np.ones((h, w, 1), dtype=np.float32)], axis=2).reshape(-1)
    outimg.pixels.foreach_set(flat)
    outimg.filepath_raw = out
    outimg.file_format = "PNG"
    outimg.save()
    bpy.data.images.remove(img)
    bpy.data.images.remove(outimg)
    print(f"[exr] {os.path.relpath(out, ROOT)} ({w}x{h}, {stats}{', sRGB' if is_color else ''})")


files = sorted(glob.glob(os.path.join(ROOT, "*", "*.exr")))
for f in files:
    convert(f)
print(f"[exr] fim ({len(files)} arquivos)")
