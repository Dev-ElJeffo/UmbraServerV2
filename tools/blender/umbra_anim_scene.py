# umbra_anim_scene.py — monta a cena de animação de uma classe e calcula os sockets da arma
#
# Uso: blender.exe -b <personagem_rig.blend> --python tools/blender/umbra_anim_scene.py -- <Classe>
# Limpa o arquivo do rig (referências e high polys), prende as armas novas na mão e nas costas com folga
# medida contra o corpo V2, grava D:/UmbraArt/anim/<pasta>/<pasta>_anim.blend e sockets.json (espaço do UE).
import json
import math
import os
import sys

import bpy
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
ROOT, WEAPONS = "D:/UmbraArt/anim/", "D:/UmbraArt/weapons/umbra_weapons.blend"
NAME = sys.argv[sys.argv.index("--") + 1]
FLIP = Matrix.Diagonal((1, -1, 1, 1))
# back = (pegada r,u ; eixo do cabo r,f,u ; lado do fio r,f,u)
CFG = {
  # flip_r: machado duplo girado 180° no cabo (eixo X) para o fio largo ir na frente nos golpes de ida (combo v3, 2026-12-23)
  "Barbarian": dict(dir="barbarian_f", r="SM_Barbarian_Axe", back=((17, 98), (-.50, 0, .86), (.86, 0, .50)), flip_r=True),
  "DarkMage": dict(dir="darkmage_f", r="SM_DarkMage_Scythe", back=((18, 94), (-.60, 0, .80), (.80, 0, .60))),
  "Alchemist": dict(dir="alchemist_m", r="SM_Alchemist_Mace", back=((13, 150), (-.42, 0, -1), (1, 0, -.42))),
  "Martial": dict(dir="martial_m", r="SM_Martial_Cestus_R", l="SM_Martial_Cestus_L"),
  # stow = armas guardadas em sockets próprios: (objeto, mão, socket, osso, posição r,f,u, eixo X, eixo Y, eixo que procura folga)
  "Templar": dict(dir="templar_f", r="SM_Templar_Sword", l="SM_Templar_Shield", stow=(
    ("WPN_BACK", "r", "WeaponHip_L_Templar", "pelvis", (None, 12, 103), (-.10, -.50, -.86), (0, .86, -.50), "r"),
    ("WPN_BACKL", "l", "ShieldBack_Templar", "spine_05", (-3, None, 126), (0, 0, 1), (1, 0, 0), "f"))),
  # mesma adaga nas duas mãos, em pegada reversa (lâmina sai do lado do mindinho); uma em cada quadril, lâmina para baixo
  # e para trás. "-" = posição procurada de fora para dentro pelo lado direito.
  "Assassin": dict(dir="assassin_m", r="SM_Assassin_Dagger", l="SM_Assassin_Dagger", reverse=True, stow_cloth=True, stow=(
    ("WPN_BACK", "r", "WeaponHip_R_Assassin", "pelvis", ("-", 3, 100), (.12, -.30, -.95), (0, .95, -.30), "r"),
    ("WPN_BACKL", "l", "WeaponHip_L_Assassin", "pelvis", (None, 3, 100), (-.12, -.30, -.95), (0, .95, -.30), "r"))),
}[NAME]

A = bpy.data.objects["root"]
for o in list(bpy.data.objects):
  if o is A or (o.type == "MESH" and o.parent is A and o.name.startswith(NAME + "_") and not o.name.endswith("_Proxy")):
    o.hide_render = False
    continue
  if o.type != "EMPTY" and o.name != "PREVIEW_Flask":
    bpy.data.objects.remove(o, do_unlink=True)
import umbra_anim_lib as L  # noqa: E402


def c(r, f, u):
  return Vector((-r, -f, u))


def hand_M(s):
  M = Matrix.Translation(L._grip_point(s)) @ L._hand_frame(s).to_4x4()
  if CFG.get("reverse"):      # pegada reversa: a lâmina sai pelo lado do mindinho
    M = M @ Matrix.Rotation(math.pi, 4, "Z")
  if s == "r" and CFG.get("flip_r"):      # arma girada no próprio cabo (troca o lado do fio)
    M = M @ Matrix.Rotation(math.pi, 4, "X")
  return M @ Matrix.Rotation(math.pi, 4, "X") if s == "l" and "Shield" in CFG.get("l", "") else M      # face do escudo para fora


def attach(ob, bone, M):
  if ob.name not in bpy.context.scene.collection.objects:
    bpy.context.scene.collection.objects.link(ob)
  ob.parent, ob.parent_type, ob.parent_bone, ob.matrix_parent_inverse = A, "BONE", bone, Matrix()
  bpy.context.view_layer.update()
  ob.matrix_world = A.matrix_world @ M
  bpy.context.view_layer.update()


def socket(M, bone):
  U = FLIP @ (A.data.bones[bone].matrix_local.inverted() @ M) @ FLIP
  X, Y, Z = U.col[0].to_3d(), U.col[1].to_3d(), U.col[2].to_3d()
  yaw = math.atan2(X.y, X.x)
  sy = Vector((-math.sin(yaw), math.cos(yaw), 0))
  pyr = math.atan2(X.z, math.hypot(X.x, X.y)), yaw, math.atan2(Z.dot(sy), Y.dot(sy))
  return {"bone": bone, "loc": [round(v, 2) for v in U.translation], "pyr": [round(math.degrees(v), 2) for v in pyr]}


def body_tree(cloth=True):
  """Corpo e equipamento sem braços, em cm no espaço do armature (cloth=False: sem capa e panos soltos)."""
  vs, fs = [], []
  arm = ("upperarm", "lowerarm", "hand", "thumb", "index", "middle", "ring", "pinky")
  inv = A.matrix_world.inverted()
  for o in bpy.data.objects:
    if o.type != "MESH" or not o.name.startswith(NAME + "_"):
      continue
    gi = {g.index for g in o.vertex_groups if g.name.startswith(arm)}
    base, M = len(vs), inv @ o.matrix_world
    skip = {v.index for v in o.data.vertices if sum(e.weight for e in v.groups if e.group in gi) > .3}
    vs += [M @ v.co for v in o.data.vertices]
    fs += [[base + i for i in p.vertices] for p in o.data.polygons if not skip & set(p.vertices)
           and (cloth or not o.material_slots[p.material_index].name.startswith("Cloth"))]
  return BVHTree.FromPolygons(vs, fs)


A.data.pose_position = "REST"
bpy.context.view_layer.update()
names = list(dict.fromkeys(x for k in ("r", "l") if k in CFG for x in (CFG[k], CFG[k] + "_Legend")))
with bpy.data.libraries.load(WEAPONS, link=False) as (src, dst):
  dst.objects = names
W = {o.name.split(".")[0]: o for o in dst.objects}
out = {}
for k in ("r", "l"):
  if k in CFG:
    if NAME != "Martial":
      L.H.measure_handle(k, W[CFG[k]].name, None, 4 if "Shield" in CFG[k] else None)
    M = hand_M(k)
    for suf, tag in (("", ""), ("_Legend", "_LEG")):
      o = W[CFG[k] + suf]
      if k == "l" and CFG.get("l") == CFG.get("r"):      # mesma arma nas duas mãos: cópia para a esquerda
        o = bpy.data.objects[f"WPN_R{tag}"].copy()
      o.name = f"WPN_{k.upper()}{tag}"
      attach(o, "hand_" + k, M)
      o.hide_render = bool(suf)
    out[f"HandGrip_{k.upper()}_{NAME}"] = socket(M, "hand_" + k)
if "back" in CFG:
  (gr, gu), xd, yd = CFG["back"]
  X = c(*xd).normalized()
  Y = (c(*yd) - c(*yd).project(X)).normalized()
  R = Matrix((X, Y, X.cross(Y))).transposed().to_4x4()
  tree, depth = body_tree(), {}
  for tag in ("", "_LEG"):
    vs = [v.co for v in bpy.data.objects["WPN_R" + tag].data.vertices]
    f = -60.0
    while f < 0 and min(tree.find_nearest((Matrix.Translation(c(gr, f, gu)) @ R) @ v)[3] for v in vs) > 1.2:
      f += .5
    depth[tag] = f - .5
  M = Matrix.Translation(c(gr, min(depth.values()), gu)) @ R
  print("QA costas", depth)
  for tag in ("", "_LEG"):
    o = bpy.data.objects["WPN_R" + tag].copy()
    o.name = "WPN_BACK" + tag
    attach(o, "spine_05", M)
    o.hide_render = bool(tag)
  out["WeaponBack_" + NAME] = socket(M, "spine_05")
for ob, k, sock, bone, pos, xd, yd, ax in CFG.get("stow", ()):
  X = c(*xd).normalized()
  Y = (c(*yd) - c(*yd).project(X)).normalized()
  R, best = Matrix((X, Y, X.cross(Y))).transposed().to_4x4(), 0
  tree = body_tree(ax == "f" or CFG.get("stow_cloth", False))
  for tag in ("", "_LEG"):
    vs, d = [v.co for v in bpy.data.objects[f"WPN_{k.upper()}{tag}"].data.vertices], -60.0

    def at(d):
      return Matrix.Translation(c(*[d if v is None else -d if v == "-" else v for v in pos])) @ R
    while d < 0 and min(tree.find_nearest(at(d) @ v)[3] for v in vs) > 1.2:
      d += .5
    best = min(best, d - .5)
  print("QA guardada", ob, best)
  for tag in ("", "_LEG"):
    o = bpy.data.objects[f"WPN_{k.upper()}{tag}"].copy()
    o.name = ob + tag
    attach(o, bone, at(best))
    o.hide_render = bool(tag)
  out[sock] = socket(at(best), bone)
if NAME == "Alchemist":
  attach(bpy.data.objects["PREVIEW_Flask"], "hand_l", hand_M("l"))
A.data.pose_position = "POSE"
bpy.context.scene.render.fps = 30
d = ROOT + CFG["dir"] + "/"
os.makedirs(d + "qa", exist_ok=True)
with open(d + "sockets.json", "w") as fh:
  json.dump(out, fh, indent=1)
print("QA", json.dumps(out))
bpy.ops.wm.save_as_mainfile(filepath=d + CFG["dir"] + "_anim.blend")
