# umbra_accessory_icons.py — ícones 256 px das joias dos conjuntos nível 50 (5 peças x 4 cores), Blender 5.2
#
# Uso (não salva .blend nenhum):
#   blender.exe -b --factory-startup --python tools/blender/umbra_accessory_icons.py -- [Peça ...] [--out <pasta>]
#
# As peças são modeladas aqui por código (anel, colar, brinco, bracelete, cinto). Um ícone por peça e cor,
# compartilhado pelas 6 classes. Cores: as mesmas das armas lendárias (COLOR/FINISH de tools/ue/import_weapons.py):
# Metal = aro/corrente, Trim = engaste/fivela, Grip = couro do cinto, Glow = gema.
# Saída: <out>/ICO_Acc_<Peça>_<Cor>.png (padrão D:/UmbraArt/accessories/icons)
# Depois: tools/ue/import_accessory_icons.py (UE) e www/umbra_api/scripts/set_level50_accessory_icons.sql
# Guia: docs_main/GUIA_CONJUNTOS_EQUIPAMENTO_UE561.md
import math
import os
import sys

import bmesh
import bpy
from mathutils import Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import umbra_weapon_icons as W  # noqa: E402

OUT = "D:/UmbraArt/accessories/icons"
PIECES = ("Ring", "Necklace", "Earring", "Bracelet", "Belt")
ROLES = ("Metal", "Trim", "Grip", "Glow")


def mat(role):
  m = bpy.data.materials.get("_ACC_" + role) or bpy.data.materials.new("_ACC_" + role)
  m.use_nodes = True
  return m


def obj(name, bm, role, loc=(0, 0, 0), rot=(0, 0, 0), smooth=True):
  me = bpy.data.meshes.new(name)
  bm.to_mesh(me)
  bm.free()
  if smooth:
    for f in me.polygons:
      f.use_smooth = True
  me.materials.append(mat(role))
  ob = bpy.data.objects.new(name, me)
  bpy.context.scene.collection.objects.link(ob)
  ob.location = loc
  ob.rotation_euler = [math.radians(a) for a in rot]
  return ob


def torus(R, r, seg=48, rs=16, sz=1.0, arc=1.0):
  """Toro no plano XY; sz achata/estica a seção em Z; arc < 1 faz só um pedaço (sem fechar)."""
  bm = bmesh.new()
  rings = []
  n = seg if arc >= 1 else seg + 1
  for i in range(n):
    a = 2 * math.pi * arc * i / seg
    c, s = math.cos(a), math.sin(a)
    ring = []
    for j in range(rs):
      b = 2 * math.pi * j / rs
      d = R + r * math.cos(b)
      ring.append(bm.verts.new((d * c, d * s, r * math.sin(b) * sz)))
    rings.append(ring)
  m = len(rings) if arc >= 1 else len(rings) - 1
  for i in range(m):
    A, B = rings[i], rings[(i + 1) % len(rings)]
    for j in range(rs):
      bm.faces.new((A[j], A[(j + 1) % rs], B[(j + 1) % rs], B[j]))
  return bm


def gem(r, sz=1.0, sub=2):
  bm = bmesh.new()
  bmesh.ops.create_icosphere(bm, subdivisions=sub, radius=r)
  for v in bm.verts:
    v.co.z *= sz
  return bm


def box(x, y, z):
  bm = bmesh.new()
  bmesh.ops.create_cube(bm, size=1)
  for v in bm.verts:
    v.co = Vector((v.co.x * x, v.co.y * y, v.co.z * z))
  return bm


def gem_set(name, loc, rot, r, sz=1.0):
  """Engaste (aro do Trim) + gema (Glow) voltados para a câmera (o eixo Z da peça aponta para -Y)."""
  a = obj(name + "_Bezel", torus(r * 1.05, r * .22, 32, 10), "Trim", loc, rot)
  b = obj(name + "_Gem", gem(r, sz), "Glow", loc, rot, smooth=False)
  return [a, b]


def tilt(obs, ax):
  """Inclina o conjunto em torno de X (todas as peças pelo mesmo pivô, a origem)."""
  root = bpy.data.objects.new("_ACC_ROOT", None)
  bpy.context.scene.collection.objects.link(root)
  for o in obs:
    o.parent = root
  root.rotation_euler = (math.radians(ax), 0, 0)
  return obs + [root]


def build(piece):
  face = (90, 0, 0)  # Z da peça → -Y (de frente para a câmera)
  if piece == "Ring":
    return [obj("Ring", torus(1.0, .16, 64, 18, sz=1.4), "Metal", rot=(68, 0, 18)),
            *gem_set("RingG", (0, -.32, .98), (68, 0, 18), .32, 1.25)]  # gema no topo, de frente
  if piece == "Necklace":
    R, ax = 1.5, 28
    obs = tilt([obj("Chain", torus(R, .07, 96, 10), "Metal")], ax)
    a = math.radians(ax)
    front = Vector((0, -R * math.cos(a), -R * math.sin(a)))
    obs.append(obj("Bail", torus(.16, .05, 24, 8), "Trim", front + Vector((0, -.04, -.14)), (0, 90, 0)))
    obs += gem_set("Pend", front + Vector((0, -.08, -.62)), face, .42, 1.5)
    return obs
  if piece == "Earring":
    obs = [obj("Hook", torus(.32, .045, 32, 8, arc=.75), "Metal", (0, 0, .55), (90, 0, -45))]
    obs.append(obj("Link", box(.05, .05, .32), "Trim", (0, 0, .08)))
    obs += gem_set("Drop", (0, -.02, -.42), face, .3, 1.7)
    return obs
  if piece == "Bracelet":
    obs = [obj("Band", torus(1.0, .2, 64, 18, sz=2.2), "Metal")]
    for k, a in enumerate((-32, 0, 32)):
      t = math.radians(a - 90)
      obs += gem_set(f"BrG{k}", (1.2 * math.cos(t), 1.2 * math.sin(t), 0), (90, 0, a), .2 if k != 1 else .27)
    return tilt(obs, 24)
  if piece == "Belt":
    bm = bmesh.new()  # faixa curva de couro: pedaço de cilindro sem tampa, com espessura
    seg, R, h = 56, 1.4, .5
    rows = []
    for i in range(seg + 1):
      a = math.radians(-90 + 150 + 300 * i / seg)  # quase volta inteira, aberta atrás
      rows.append([bm.verts.new((R * math.cos(a), R * math.sin(a), z)) for z in (-h / 2, h / 2)])
    for i in range(seg):
      bm.faces.new((rows[i][0], rows[i + 1][0], rows[i + 1][1], rows[i][1]))
    bmesh.ops.solidify(bm, geom=bm.faces[:], thickness=.07)
    obs = [obj("Strap", bm, "Grip", smooth=False)]
    front = (0, -R - .06, 0)
    obs.append(obj("BuckleF", torus(.42, .08, 4, 8), "Trim", front, (90, 0, 45)))  # moldura quadrada
    obs.append(obj("BuckleIn", box(.4, .04, .34), "Metal", (0, -R - .03, 0)))
    obs += gem_set("BeltG", (0, -R - .12, 0), face, .16)
    return tilt(obs, 22)
  raise KeyError(piece)


def paint(colors, finish, col):
  for role in ROLES:
    m = mat(role)
    b = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    rgb = colors[col][role]
    b.inputs["Base Color"].default_value = (*rgb, 1)
    b.inputs["Metallic"].default_value = finish[role][0]
    b.inputs["Roughness"].default_value = finish[role][1]
    b.inputs["Emission Color"].default_value = (*rgb, 1)
    b.inputs["Emission Strength"].default_value = 1.2 if role == "Glow" else 0.0


def main():
  args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
  out = OUT
  if "--out" in args:
    i = args.index("--out")
    out = args[i + 1]
    del args[i:i + 2]
  pieces = args or list(PIECES)
  os.makedirs(out, exist_ok=True)
  colors, finish = W.weapon_tables()
  for o in list(bpy.data.objects):
    bpy.data.objects.remove(o, do_unlink=True)
  sc, cam = W.scene_setup()
  for piece in pieces:
    obs = build(piece)
    bpy.context.view_layer.update()
    W.frame(cam, [o for o in obs if o.type == 'MESH'])
    for col in W.COLORS:
      paint(colors, finish, col)
      sc.render.filepath = f"{out}/ICO_Acc_{piece}_{col}.png"
      bpy.ops.render.render(write_still=True)
    for o in obs:
      bpy.data.objects.remove(o, do_unlink=True)
    print("ok", piece)


if __name__ == "__main__":
  main()
