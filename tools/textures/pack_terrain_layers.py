# pack_terrain_layers.py — empacota as variações do pack de texturas para o landscape.
#
# Lê tools/ue/terrain_biomes.json e, para cada variação usada (camadas + rochas, de todos os biomas), gera:
#   T_<Set>_BH.png   RGB = diffuseOriginal, A = height
#   T_<Set>_N.png    normal (DirectX, como vem do pack)
#   T_<Set>_ARM.png  R = ao, G = roughness (1 - smoothness), B = metallic (o material não usa: o mapa do pack não é confiável)
#
# Requer Python 3 com Pillow e numpy:
#   py tools/textures/pack_terrain_layers.py            (pula o que já existe)
#   py tools/textures/pack_terrain_layers.py --force    (refaz tudo)
import json
import os
import sys

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
CONFIG = os.path.normpath(os.path.join(HERE, "..", "ue", "terrain_biomes.json"))
FORCE = "--force" in sys.argv


def set_id(set_name):
    # "Cobble Stone 4" -> ("Cobble Stone", "4", "Cobble_Stone_4")
    cat, num = set_name.rsplit(" ", 1)
    return cat, num, cat.replace(" ", "_") + "_" + num


def collect_sets(cfg):
    sets = set()
    for b in cfg["biomes"]:
        for v in b["layers"].values():
            sets.add(v["set"] if isinstance(v, dict) else v)
        r = b["rock"]
        sets.add(r["set"] if isinstance(r, dict) else r)
    sets.update(cfg.get("library", []))
    return sorted(sets)


def load_any_gray(img):
    """PNG cinza de 16 bits (I;16) vira 8 bits sem estourar (convert('L') só cortaria)."""
    if img.mode in ("I;16", "I;16B", "I"):
        a = np.asarray(img, dtype=np.uint32)
        return (a >> 8).clip(0, 255).astype(np.uint8)
    return np.asarray(img.convert("L"), dtype=np.uint8)


def squarify(img):
    """Escaneamento retangular ladrilhável (ex.: 4x2 m em 2048x1024) vira quadrado repetindo o lado menor:
    mesma escala real, sem emenda. O Texture Array exige fatias quadradas do mesmo tamanho."""
    w, h = img.size
    if w == h or max(w, h) % min(w, h):
        return img
    a = np.asarray(img)
    reps = (w // h, 1) if w > h else (1, h // w)
    reps = reps + (1,) * (a.ndim - 2)
    return Image.fromarray(np.tile(a, reps))


def convert_ue_exports(cfg):
    """Converte o que export_ue_textures.py tirou do UE (_ue_export/<Set>/) para o padrão do pack:
    <src>/<Cat>/<Cat>/<N>/<N>_diffuseOriginal.png, _normal, _height, _ao, _smoothness.
    ORDp (Megascans): R = AO, G = roughness, B = altura. ORM (Fab): R = AO, G = roughness, B = metal;
    sem altura no ORM, ela sai da luminância da cor (com contraste esticado), só para o height blend ter recorte."""
    src_root = cfg["source_root"]
    exp_root = os.path.join(src_root, "_ue_export")
    for set_name in cfg.get("ue_imports", {}):
        cat, num, sid = set_id(set_name)
        man_path = os.path.join(exp_root, sid, "manifest.json")
        if not os.path.isfile(man_path):
            print(f"[pack] {sid}: sem exportação do UE (rode export_ue_textures.py no editor)")
            continue
        with open(man_path, encoding="utf-8") as f:
            man = json.load(f)
        files = {}
        for k, p in man["files"].items():
            if p.lower().endswith(".exr"):
                # EXR (fonte dos Megascans): usa o PNG gerado por exr_to_png_blender.py.
                p = os.path.splitext(p)[0] + ".png"
                if not os.path.isfile(p):
                    print(f"[pack] {sid}: falta {os.path.basename(p)} (rode exr_to_png_blender.py no Blender)")
                    continue
            files[k] = p
        dst = os.path.join(src_root, cat, cat, num)
        if not FORCE and os.path.isfile(os.path.join(dst, f"{num}_diffuseOriginal.png")):
            continue
        if "color" not in files or "normal" not in files:
            print(f"[pack] {sid}: exportação sem cor/normal")
            continue
        os.makedirs(dst, exist_ok=True)
        # Texture Array do material automático exige todas as camadas do mesmo tamanho: limita em max_px
        # (padrão 2048; o Icy Road do Fab vem em 4K).
        max_px = int(cfg.get("max_px", 2048))
        color = squarify(Image.open(files["color"]).convert("RGB"))
        if max(color.size) > max_px:
            color = color.resize((max_px, max_px), Image.LANCZOS)
        size = color.size
        color.save(os.path.join(dst, f"{num}_diffuseOriginal.png"))
        normal = squarify(Image.open(files["normal"]).convert("RGB"))
        if normal.size != size:
            normal = normal.resize(size, Image.BILINEAR)
        normal.save(os.path.join(dst, f"{num}_normal.png"))
        height = None
        if "mask" in files:
            mask = squarify(Image.open(files["mask"]).convert("RGB"))
            if mask.size != size:
                mask = mask.resize(size, Image.BILINEAR)
            m = np.asarray(mask, dtype=np.uint8)
            Image.fromarray(m[:, :, 0], "L").save(os.path.join(dst, f"{num}_ao.png"))
            Image.fromarray(255 - m[:, :, 1], "L").save(os.path.join(dst, f"{num}_smoothness.png"))
            if man.get("mask_type", "ORM").upper() == "ORDP":
                height = m[:, :, 2]
        if height is None:
            lum = load_any_gray(color).astype(np.float32)
            lo, hi = np.percentile(lum, (2, 98))
            height = (np.clip((lum - lo) / max(hi - lo, 1.0), 0, 1) * 255).astype(np.uint8)
        Image.fromarray(height, "L").save(os.path.join(dst, f"{num}_height.png"))
        print(f"[pack] {sid}: convertido do UE ({man.get("mask_type")}) -> {dst}")


def find(folder, num, suffix):
    for ext in (".png", ".bmp", ".jpg", ".tga"):
        p = os.path.join(folder, f"{num}_{suffix}{ext}")
        if os.path.isfile(p):
            return p
    return None


def load_rgb(path):
    return np.asarray(Image.open(path).convert("RGB"), dtype=np.uint8)


def load_gray(path, size, default):
    w, h = size
    if not path:
        return np.full((h, w), default, dtype=np.uint8)
    img = Image.open(path).convert("RGB")
    if img.size != size:
        print(f"[pack]   {os.path.basename(path)} com tamanho {img.size} != {size}; redimensionando")
        img = img.resize(size, Image.BILINEAR)
    return np.asarray(img, dtype=np.uint8)[:, :, 0]


def pack_one(src_root, out_root, set_name):
    cat, num, sid = set_id(set_name)
    folder = os.path.join(src_root, cat, cat, num)
    out_dir = os.path.join(out_root, sid)
    os.makedirs(out_dir, exist_ok=True)
    out_bh = os.path.join(out_dir, f"T_{sid}_BH.png")
    out_n = os.path.join(out_dir, f"T_{sid}_N.png")
    out_arm = os.path.join(out_dir, f"T_{sid}_ARM.png")
    if not FORCE and all(os.path.isfile(p) for p in (out_bh, out_n, out_arm)):
        print(f"[pack] {sid}: já existe (use --force para refazer)")
        return

    paths = {k: find(folder, num, k) for k in ("diffuseOriginal", "height", "normal", "ao", "smoothness", "metallic")}
    missing = [k for k in ("diffuseOriginal", "normal") if not paths[k]]
    if missing:
        print(f"[pack] {sid}: faltando {missing} em {folder}")
        return

    diff = load_rgb(paths["diffuseOriginal"])
    h, w = diff.shape[:2]
    size = (w, h)

    height = load_gray(paths["height"], size, 128)
    Image.fromarray(np.dstack([diff, height]), "RGBA").save(out_bh)

    Image.fromarray(load_rgb(paths["normal"]), "RGB").save(out_n)

    ao = load_gray(paths["ao"], size, 255)
    rough = 255 - load_gray(paths["smoothness"], size, 51)
    metal = load_gray(paths["metallic"], size, 0)
    Image.fromarray(np.dstack([ao, rough, metal]), "RGB").save(out_arm)
    print(f"[pack] {sid}: ok ({w}x{h})")


def make_noise(out_root, size=512, seed=7):
    """Ruído tileável (dados, não arte) usado pelo material para quebrar a repetição:
    R = macro (~3 ciclos por ladrilho), G = médio (~8), B = fino (~20). Filtrado no domínio de
    frequência, então a borda emenda sozinha."""
    out_dir = os.path.join(out_root, "_shared")
    os.makedirs(out_dir, exist_ok=True)
    out = os.path.join(out_dir, "T_Umbra_TerrainNoise.png")
    if not FORCE and os.path.isfile(out):
        print("[pack] ruído: já existe")
        return
    rng = np.random.default_rng(seed)
    fy = np.fft.fftfreq(size)[:, None] * size
    fx = np.fft.fftfreq(size)[None, :] * size
    radius = np.sqrt(fx * fx + fy * fy)
    chans = []
    for cycles in (3.0, 8.0, 20.0):
        spec = np.fft.fft2(rng.standard_normal((size, size)))
        field = np.real(np.fft.ifft2(spec * np.exp(-(radius / cycles) ** 2)))
        lo, hi = np.percentile(field, (1, 99))
        chans.append((np.clip((field - lo) / (hi - lo), 0, 1) * 255).astype(np.uint8))
    Image.fromarray(np.dstack(chans), "RGB").save(out)
    print(f"[pack] ruído: ok ({size}x{size})")


def main():
    with open(CONFIG, encoding="utf-8") as f:
        cfg = json.load(f)
    convert_ue_exports(cfg)
    sets = collect_sets(cfg)
    print(f"[pack] {len(sets)} variações")
    for s in sets:
        pack_one(cfg["source_root"], cfg["packed_root"], s)
    make_noise(cfg["packed_root"])
    print("[pack] fim")


if __name__ == "__main__":
    main()
