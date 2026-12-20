# umbra_gear_color_icons.py — ícones 256 px das variações de cor, sem abrir o UE (Blender 5.2)
#
# Uso (não salva o .blend; caminho do .blend e cores em tools/ue/gear_color_sets.py):
#   blender.exe -b <classe>_rig.blend --python tools/blender/umbra_gear_color_icons.py -- <classe> [Peça ...] [--out <pasta>]
#
# Saída: <export da classe>/icons/ICO_<curto>_<M|F>_<Peça>_<Cor>.png (ou a pasta do --out)
# Guia: docs_main/GUIA_VARIACAO_COR_EQUIPAMENTO_UE561.md
import os
import shutil
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(HERE, "..", "ue")]
import umbra_gear_rig as G  # noqa: E402
import gear_color_sets as C  # noqa: E402

import bpy  # noqa: E402
import bmesh  # noqa: E402
import numpy as np  # noqa: E402

LUMA = np.array([.3, .59, .11])


def srgb_to_linear(c):
  return np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)


def linear_to_srgb(c):
  c = np.clip(c, 0, 1)
  return np.where(c <= .0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - .055)


def recolor(lin, metal, HueShift=0, Saturation=1, Brightness=1, ClothTint=0, ClothColor=(.5, .5, .5),
            MetalTint=0, MetalColor=(.8, .8, .8)):
  """Mesma conta do M_Umbra_PBR_Master: matiz → saturação → brilho → tingimento. Mudou lá, mudar aqui."""
  a = 2 * np.pi * HueShift
  k = np.ones(3) / np.sqrt(3)
  K = np.array([[0, -k[2], k[1]], [k[2], 0, -k[0]], [-k[1], k[0], 0]])
  R = np.cos(a) * np.eye(3) + np.sin(a) * K + (1 - np.cos(a)) * np.outer(k, k)
  x = np.clip(lin @ R.T.astype(lin.dtype), 0, 1)
  g = (x @ LUMA)[..., None]
  x = (g + (x - g) * Saturation) * Brightness
  g = (x @ LUMA)[..., None] * 3
  cloth = x + (g * np.array(ClothColor) - x) * ClothTint
  met = x + (g * np.array(MetalColor) - x) * MetalTint
  return (cloth + (met - cloth) * metal[..., None]).astype(np.float32)


def pixels(path):
  """PNG em valores crus, na metade da resolução (basta para ícone de 256 px)."""
  im = bpy.data.images.load(path)
  im.colorspace_settings.name = "Non-Color"
  w, h = im.size
  a = np.empty(w * h * 4, np.float32)
  im.pixels.foreach_get(a)
  a = a.reshape(h, w, 4)[::2, ::2].copy()
  bpy.data.images.remove(im)
  return a


def main():
  args = sys.argv[sys.argv.index("--") + 1:]
  out = None
  if "--out" in args:
    i = args.index("--out")
    out = args[i + 1]
    del args[i:i + 2]
  cls, *only = args
  c = C.CLASSES[cls]
  out = out or c["exp"] + "/icons"
  os.makedirs(out, exist_ok=True)
  tmp = tempfile.mkdtemp(prefix="umbra_ico_")
  G.out_dir = lambda *a: tmp  # o ícone original do export não pode ser sobrescrito
  cfg = dict(name=c["name"], short=c["short"], tag=c["tag"], rules=c["parts"], two_sided=c.get("two_sided", False))

  for part in only or c["parts"]:
    base = f"{c['short']}_{c['tag']}_{part}"
    tex = f"{c['exp']}/textures/T_{base}_"
    bc = srgb_to_linear(pixels(tex + "BC.png")[..., :3]).astype(np.float32)
    metal = pixels(tex + "ORM.png")[..., 2]
    h, w = metal.shape
    img = bpy.data.images.new("R_" + part, w, h, alpha=False)
    img.colorspace_settings.name = "sRGB"
    ob = bpy.data.objects[f"{c['name']}_{part}"]

    if (cls, part) in (("barbarian", "Gloves"), ("darkmage", "Gloves"), ("templar", "Gloves"), ("assassin", "Gloves")):  # par muito afastado: só uma luva no ícone
      bm = bmesh.new()
      bm.from_mesh(ob.data)
      bmesh.ops.delete(bm, geom=[v for v in bm.verts if v.co.x > 0], context='VERTS')
      bm.to_mesh(ob.data)
      bm.free()

    swapped = 0
    for mt in ob.data.materials:  # todos os slots: a saia tem dois
      if not mt or not mt.node_tree:
        continue
      for n in mt.node_tree.nodes:
        if n.type == 'TEX_IMAGE' and any(
            l.to_node.type == 'BSDF_PRINCIPLED' for s in n.outputs for l in s.links):
          n.image = img
          swapped += 1
    if not swapped:
      raise RuntimeError(f"{part}: nenhuma textura ligada ao Principled BSDF")

    for color in C.METAL:
      px = np.ones((h, w, 4), np.float32)
      px[..., :3] = linear_to_srgb(recolor(bc, metal, **C.params(cls, part, color)))
      img.pixels.foreach_set(px.ravel())
      img.update()
      img.pack()
      G.icons(cfg, [part])
      shutil.move(f"{tmp}/ICO_{base}.png", f"{out}/ICO_{base}_{color}.png")
      for x in [x for x in bpy.data.objects if x.name.startswith("_ICON_")]:
        bpy.data.objects.remove(x, do_unlink=True)
    print("ok", part)
  shutil.rmtree(tmp, ignore_errors=True)


main()
