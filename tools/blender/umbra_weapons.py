# umbra_weapons.py — modela as armas das 6 classes (modelo base + lendário nível 50) e exporta em FBX
#
# Uso: blender.exe -b --python tools/blender/umbra_weapons.py -- [sheet] [export]
# Convenção (GUIA_MODO_COMBATE_UE561.md §2.0): pivô na pegada, +X do cabo para a cabeça, fio da lâmina para
# +Y no Blender (= -Y no UE), Z na face chata. Malha em cm. Cestus: X = mindinho->indicador, Y = nós dos
# dedos, dorso em -Z (direita) / +Z (esquerda).
# Slots: Metal, Trim (ornamento), Grip (couro/madeira), Glow (pedra/runa). Cor de vértice:
# R = desgaste de quina, G = oclusão, B = fio de corte. Quem usa isso é o M_Umbra_Weapon no UE.
import json
import math
import os
import sys

import bmesh
import bpy
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

OUT = "D:/UmbraArt/weapons/"
METAL, TRIM, GRIP, GLOW = range(4)
COLORS = {"Metal": (.42, .43, .46), "Trim": (.50, .33, .14), "Grip": (.12, .065, .035), "Glow": (.1, .45, 1.0)}


# ---------------------------------------------------------------- primitivas
def spl(pts, n):
  """Catmull-Rom por todos os pontos, n amostras."""
  p = [Vector(x) for x in pts]
  p = [2 * p[0] - p[1]] + p + [2 * p[-1] - p[-2]]
  out = []
  for i in range(n):
    u = i / (n - 1) * (len(p) - 3)
    k = min(int(u), len(p) - 4)
    t = u - k
    a, b, c_, d = p[k:k + 4]
    out.append(.5 * (2 * b + (c_ - a) * t + (2 * a - 5 * b + 4 * c_ - d) * t**2 + (3 * b - a - 3 * c_ + d) * t**3))
  return out


def put(bm, v, M):
  return bm.verts.new(M @ v if M else v)


def skin(bm, rings, mi, caps=True, closed=False):
  """Costura anéis de mesmo tamanho."""
  fs = []
  n = len(rings[0])
  for a, b in zip(rings, rings[1:]):
    for k in range(n):
      fs.append(bm.faces.new((a[k], a[(k + 1) % n], b[(k + 1) % n], b[k])))
  if closed:
    a, b = rings[-1], rings[0]
    of = min(range(n), key=lambda o: sum((a[k].co - b[(k + o) % n].co).length for k in range(n)))
    fs += [bm.faces.new((a[k], a[(k + 1) % n], b[(k + 1 + of) % n], b[(k + of) % n])) for k in range(n)]
  elif caps:
    fs += [bm.faces.new(rings[0][::-1]), bm.faces.new(rings[-1])]
  for f in fs:
    f.material_index = mi


def lathe(bm, prof, seg=14, mi=GRIP, sy=1.0, sz=1.0, tilt=0.0, M=None):
  """prof = [(x, raio)] no eixo X; sy/sz achatam; tilt inclina os anéis (couro enrolado)."""
  ang = [2 * math.pi * k / seg for k in range(seg)]
  skin(bm, [[put(bm, Vector((x + tilt * math.cos(a), r * sy * math.cos(a), r * sz * math.sin(a))), M) for a in ang]
            for x, r in prof], mi)


def wrap(bm, x0, x1, r, pitch=2.1, h=.22, seg=14, sy=1.0, sz=1.0):
  """Cabo enrolado em couro: cada volta sobrepõe a anterior."""
  n = max(2, round((x1 - x0) / pitch))
  p = (x1 - x0) / n
  prof = [(x0, r)]
  for i in range(n):
    a = x0 + p * i
    prof += [(a + .12 * p, r + h), (a + .80 * p, r + h * .75), (a + .97 * p, r + h * .05)]
  lathe(bm, prof + [(x1, r)], seg, GRIP, sy, sz, tilt=.55)


def tube(bm, path, r, seg=6, mi=TRIM, closed=False, M=None):
  """Tubo ao longo de pontos 3D (r fixo ou função de 0..1)."""
  p = [Vector(x) for x in path]
  n = len(p)
  rings, nrm = [], None
  for i in range(n):
    t = (p[(i + 1) % n] - p[i - 1] if closed else p[min(i + 1, n - 1)] - p[max(i - 1, 0)]).normalized()
    nrm = t.orthogonal() if nrm is None else nrm
    nrm = (nrm - nrm.project(t)).normalized()
    b = t.cross(nrm)
    rr = r(i / (n - 1)) if callable(r) else r
    rings.append([put(bm, p[i] + (nrm * math.cos(2 * math.pi * k / seg) + b * math.sin(2 * math.pi * k / seg)) * rr, M)
                  for k in range(seg)])
  skin(bm, rings, mi, closed=closed)


def prism(bm, outline, z0, z1, mi=METAL, M=None, top=1.0):
  """Polígono (x, y) extrudado em Z; top < 1 afina as faces (almofadado)."""
  o = [Vector((*p, 0)) for p in outline]
  c_ = sum(o, Vector()) / len(o)
  q = (z1 - z0) / 4
  skin(bm, [[put(bm, c_ + (p - c_) * s + Vector((0, 0, z)), M) for p in o]
            for z, s in ((z0, top), (z0 + q, 1), (z1 - q, 1), (z1, top))], mi)


def gem(bm, ctr, rx, ry, rz, seg=8, mi=GLOW, M=None):
  """Pedra lapidada (bicone facetado), eixo X."""
  T = Matrix.Translation(ctr) @ Matrix.Diagonal((rx, ry, rz, 1))
  lathe(bm, [(-1, .02), (-.45, .8), (0, 1), (.45, .8), (1, .02)], seg, mi, M=(M @ T if M else T))


def upz(x, y, z, s=1):
  """Eixo X local apontando para +Z (s = 1) ou -Z."""
  return Matrix.Translation((x, y, z)) @ Matrix.Rotation(-math.pi / 2 * s, 4, "Y")


def rivet(bm, x, y, z, r=.5, h=.35, mi=TRIM, side=1):
  lathe(bm, [(-.1, r), (h * .5, r * .9), (h, r * .35)], 8, mi, M=upz(x, y, z, side))


# seção da lâmina: (posição dorso->fio, meia espessura relativa)
PLAIN = ((0, .55), (.05, .95), (.30, 1), (.74, .92), (1, .03))
FULLER = ((0, .5), (.05, .95), (.16, 1), (.21, .5), (.40, .5), (.45, .95), (.74, .90), (1, .03))
FLANGE = ((0, .9), (.25, 1), (.62, .7), (1, .08))


def blade(bm, spine, edge, thick, n=22, prof=PLAIN, mi=METAL, M=None, pull=None, glow=None):
  """Lâmina em fita: dorso e fio são curvas e a seção segue `prof`. pull = (x, k) estreita o pescoço;
  glow = (coluna inicial, coluna final, t0, t1) acende uma faixa da lâmina."""
  S, E = spl([(*p, 0) for p in spine], n), spl([(*p, 0) for p in edge], n)
  B = bm.verts.layers.float.get("edge") or bm.verts.layers.float.new("edge")
  RD = bm.verts.layers.float.get("ridge") or bm.verts.layers.float.new("ridge")
  grid, m, s0 = [], len(prof), prof[-2][0]
  for i in range(n):
    t = i / (n - 1)
    h = thick(t) if callable(thick) else thick
    row, mid = [], (S[i] + E[i]) / 2
    if pull:
      mid = Vector((pull[0] + (mid.x - pull[0]) * pull[1], mid.y, 0))
    for c_, (s, k) in enumerate(prof):
      p = S[i] * (1 - s)**2 + mid * 2 * s * (1 - s) + E[i] * s * s
      for sg in (1, -1):
        v = put(bm, p + Vector((0, 0, sg * h * k)), M)
        v[B], v[RD] = max(0.0, (s - s0) / (1 - s0)), float(c_ == m - 2)
        row.append(v)
    grid.append(row)
  for ri, (a, b) in enumerate(zip(grid, grid[1:])):
    for c_ in range(m - 1):
      for sg in (0, 1):
        q = (a[2 * c_ + sg], b[2 * c_ + sg], b[2 * c_ + 2 + sg], a[2 * c_ + 2 + sg])
        lit = glow and glow[0] <= c_ < glow[1] and glow[2] <= ri / (n - 1) <= glow[3]
        bm.faces.new(q if sg else q[::-1]).material_index = GLOW if lit else mi
    for c_ in (0, m - 1):
      bm.faces.new((a[2 * c_], a[2 * c_ + 1], b[2 * c_ + 1], b[2 * c_])).material_index = mi
  for row in (grid[0], grid[-1]):
    lo = [row[2 * k] for k in range(m)] + [row[2 * k + 1] for k in reversed(range(m))]
    bm.faces.new(lo).material_index = mi


def mir(y=-1):
  return Matrix.Diagonal((1, y, 1, 1))


# ---------------------------------------------------------------- Barbarian: machado de duas mãos
def axe_common(bm, x0=-50, x1=66):
  lathe(bm, [(x0 + 4, 1.55), (-38, 1.6), (-20, 1.75), (14, 1.75), (30, 1.6), (x1, 1.7)], 12, GRIP, 1.15, .95)
  wrap(bm, -40, 12, 1.75, 2.6, .26, 12, 1.15, .95)
  for x in (-41.2, 12.4, 33):
    lathe(bm, [(x - .9, 1.9), (x - .6, 2.35), (x + .6, 2.35), (x + .9, 1.9)], 12, TRIM, 1.12, .98)
  lathe(bm, [(x0 - 3.5, .25), (x0, 1.5), (x0 + 1.2, 2.5), (x0 + 3.2, 2.6), (x0 + 4.6, 1.7)], 10, METAL, 1.1, 1)


def shift(bm, dx):
  """Leva a pegada para perto do pomo: nos golpes de frente o cabo não entra na barriga."""
  bmesh.ops.translate(bm, verts=bm.verts, vec=(dx, 0, 0))
  return bm


def axe_base():
  bm = bmesh.new()
  axe_common(bm)
  prism(bm, [(45, -3.2), (63, -3.2), (64, 0), (63, 3.4), (45, 3.4), (44, 0)], -2.7, 2.7, METAL, top=.86)
  blade(bm, [(62, 2.6), (54, 2.6), (46, 2.6)], [(72, 18), (66.5, 25), (54, 28), (40, 25), (27, 15)], 1.75, 20, pull=(54, .38))
  blade(bm, [(60, -2.6), (54, -2.6), (48, -2.6)], [(57, -17), (55, -18.2), (53, -17)], 1.6, 7, pull=(54, .6))
  for s in (1, -1):
    for x in (49, 59):
      rivet(bm, x, 0, 2.65 * s, .75, .5, TRIM, s)
    prism(bm, [(34, -1.1), (45, -1.5), (45, 1.5), (34, 1.1), (32.6, 0)], 1.5 * s - .45, 1.5 * s + .45, METAL, top=.85)
    rivet(bm, 37.5, 0, 1.95 * s, .45, .3, TRIM, s)
  lathe(bm, [(63, 1.9), (65, 1.9), (67.5, 1.2), (71, .15)], 8, METAL)
  return shift(bm, 20)


def axe_legend():
  bm = bmesh.new()
  axe_common(bm, -52, 70)
  prism(bm, [(43, -3.6), (65, -3.6), (68, 0), (65, 3.6), (43, 3.6), (40, 0)], -3, 3, TRIM, top=.84)
  for sy in (1, -1):
    M = mir(sy)
    blade(bm, [(63, 3), (54, 3), (45, 3)], [(82, 15), (76, 25), (66, 30.5), (54, 32), (42, 30), (31, 23), (22, 11)],
          1.9, 26, FULLER, pull=(54, .30), M=M, glow=(3, 4, .30, .70))
    blade(bm, [(66, 3), (63.5, 3)], [(78, 11.5), (76.5, 12)], .9, 5, M=M, pull=(66, .8), mi=TRIM)
    blade(bm, [(44.5, 3), (42, 3)], [(30, 11.5), (29, 11)], .9, 5, M=M, pull=(42, .8), mi=TRIM)
  for s in (1, -1):
    gem(bm, (54, 0, 3.1 * s), 4.2, 2.3, 1.6)
    lathe(bm, [(-.3, 3.3), (.5, 3.4), (.9, 2.8)], 10, METAL, M=upz(54, 0, 2.7 * s, s))
    prism(bm, [(24, 0), (30, -1.5), (41, -2), (41, 2), (30, 1.5)], 1.6 * s - .5, 1.6 * s + .5, TRIM, top=.85)
    for x in (30, 36):
      rivet(bm, x, 0, 2.1 * s, .5, .35, METAL, s)
  blade(bm, [(66, -2.2), (74, -1.6), (84, 0)], [(66, 2.2), (74, 1.6), (84, .05)], lambda t: 1.6 * (1 - t) + .08, 9,
        ((0, .05), (.5, 1), (1, .05)))
  return shift(bm, 20)


# ---------------------------------------------------------------- DarkMage: foice
def scythe_common(bm):
  lathe(bm, [(-74, 1.25), (-40, 1.45), (0, 1.5), (40, 1.4), (58, 1.6)], 10, GRIP)
  wrap(bm, -43, -17, 1.45, 2.2, .2, 10)
  wrap(bm, 0, 18, 1.5, 2.2, .2, 10)
  for x in (-62, -44, -16, -1, 19, 34):
    lathe(bm, [(x - .9, 1.6), (x - .5, 2.05), (x + .5, 2.05), (x + .9, 1.6)], 10, TRIM)
  lathe(bm, [(-84, .1), (-78, 1.1), (-75.5, 2.1), (-73.5, 2.2), (-72, 1.4)], 8, METAL)


def scythe_base():
  bm = bmesh.new()
  scythe_common(bm)
  blade(bm, [(63, -5), (67, 12), (66, 34), (58, 55), (41, 73)], [(50, -3), (54.5, 12), (53.5, 32), (48, 52), (40.6, 73.2)],
        lambda t: .95 * (1 - .75 * t), 26)
  prism(bm, [(48, -3.4), (64, -5.6), (67, 0), (65, 5.5), (50, 4), (46, 0)], -2.1, 2.1, TRIM, top=.84)
  for x in (52, 60):
    for s in (1, -1):
      rivet(bm, x, 0, 2.05 * s, .7, .45, METAL, s)
  blade(bm, [(65, -4), (58, -4)], [(69, -17), (67.5, -17)], .9, 6, pull=(62, .8))
  return shift(bm, 30)


def scythe_legend():
  bm = bmesh.new()
  scythe_common(bm)
  blade(bm, [(66, -7), (72, 10), (72, 34), (64, 58), (44, 80)], [(49, -3), (55, 11), (55, 33), (49, 56), (43.6, 80.2)],
        lambda t: 1.1 * (1 - .75 * t), 30, FULLER, glow=(3, 4, .12, .80))
  for a, b, tip in (((71.5, 18), (72.5, 25), (79, 16)), ((71.5, 32), (70, 39), (79, 32)), ((67.5, 46), (64.5, 52), (75, 49))):
    blade(bm, [a, b], [tip, (tip[0] - .4, tip[1] + .6)], .55, 5)
  blade(bm, [(66, -5), (53, -5)], [(75, -22), (60, -14)], 1.0, 8, pull=(60, .7))
  lathe(bm, [(43, 1.5), (46, 2.6), (50, 3), (52, 2.2)], 10, TRIM)
  gem(bm, (59, 0, 0), 7, 3.6, 3.6, 8)
  for k in range(4):      # garra que prende a pedra na junção
    a = math.pi / 4 + k * math.pi / 2
    tube(bm, [(x, r * math.cos(a), r * math.sin(a)) for x, r in ((49, 2.4), (53, 4.1), (59, 4.7), (65, 3.4), (69, .9))],
         lambda t: .75 * (1 - .5 * t))
  lathe(bm, [(66, 1.2), (69, 1.5), (72, .9), (78, .08)], 8, METAL)
  for k in range(3):
    a = k * 2 * math.pi / 3
    tube(bm, spl([(41, 1.6 * math.cos(a), 1.6 * math.sin(a)), (37, 2.6 * math.cos(a + .5), 2.6 * math.sin(a + .5)),
                  (32, 1.7 * math.cos(a + 1), 1.7 * math.sin(a + 1))], 7), .35, 5)
  return shift(bm, 30)


# ---------------------------------------------------------------- Alchemist: maça
def mace_common(bm, x1):
  lathe(bm, [(-13, 1.25), (-8, 1.35), (8, 1.35), (x1, 1.3)], 12, GRIP)
  wrap(bm, -9.5, 9.5, 1.4, 1.9, .2, 12)
  for x in (-10.2, 10.2):
    lathe(bm, [(x - .7, 1.5), (x - .4, 1.95), (x + .4, 1.95), (x + .7, 1.5)], 12, TRIM)
  lathe(bm, [(-17.5, .2), (-16.5, 1.4), (-14.5, 2.2), (-12.5, 2.1), (-11.2, 1.4)], 8, METAL)


def mace_base():
  bm = bmesh.new()
  mace_common(bm, 34)
  lathe(bm, [(25, 1.4), (27, 2.3), (29, 2.5), (30, 2.9), (44, 2.9), (45.5, 2.2), (47, 1.3), (51, .1)], 12, METAL)
  for k in range(7):
    blade(bm, [(30, 2.5), (37.2, 2.5), (44.5, 2.5)], [(31.5, 4.1), (38.7, 7.1), (44.3, 3.9)], .75, 9, FLANGE,
          M=Matrix.Rotation(2 * math.pi * k / 7, 4, "X"))
  for x in (28.2, 44.4):
    lathe(bm, [(x, 2.6), (x + .4, 3.1), (x + 1.2, 3.1), (x + 1.6, 2.4)], 12, TRIM)
  return bm


def mace_legend():
  bm = bmesh.new()
  mace_common(bm, 28)
  # serpentina de cobre subindo do cabo ao reservatório
  tube(bm, [(11.5 + 14 * i / 60, 1.75 * math.cos(9 * math.pi * i / 60), 1.75 * math.sin(9 * math.pi * i / 60)) for i in range(61)],
       .36)
  lathe(bm, [(24, 1.4), (26, 2.8), (28, 3.2), (29.2, 2.6)], 12, TRIM)
  lathe(bm, [(28.4, 1.2), (30, 3), (33.5, 4.1), (37.5, 4.1), (41, 3), (42.6, 1.2)], 12, GLOW)
  for k in range(6):
    blade(bm, [(27.5, 2.4), (32, 4.2), (39, 4.2), (44, 2.2)], [(28.5, 3.4), (33, 7.4), (39.5, 8.6), (46.5, 3)], .6, 12, FLANGE,
          M=Matrix.Rotation(2 * math.pi * k / 6, 4, "X"))
  lathe(bm, [(41.6, 1.4), (43, 2.9), (45, 2.6), (47, 1.4), (54, .1)], 8, METAL)
  return bm


# ---------------------------------------------------------------- Assassin: adaga
def dagger_common(bm):
  lathe(bm, [(-6, 1.15), (0, 1.3), (5.4, 1.15)], 10, GRIP, 1.1, .85)
  wrap(bm, -5.4, 5.2, 1.18, 1.5, .18, 10, 1.1, .85)


def dagger_base():
  bm = bmesh.new()
  dagger_common(bm)
  lathe(bm, [(-9, .2), (-8, 1.4), (-6.6, 1.6), (-5.6, 1.2)], 8, METAL)
  prism(bm, [(5.2, -4), (6, -4.6), (7, -2), (7, 2.2), (6, 5), (5, 4.4), (5, 0)], -.85, .85, TRIM, top=.8)
  blade(bm, [(6.6, -1.5), (14, -1.7), (23, -1.2), (32, 1.9)], [(6.6, 1.5), (14, 1.9), (23, 2.5), (32.2, 2)],
        lambda t: .42 * (1 - .7 * t), 16)
  return bm


def dagger_legend():
  bm = bmesh.new()
  dagger_common(bm)
  tube(bm, [(-8.4 + 2.2 * math.cos(2 * math.pi * i / 14), 0, 2.2 * math.sin(2 * math.pi * i / 14)) for i in range(14)], .5, closed=True)
  prism(bm, [(4.6, -2), (7.4, -6.5), (7.6, -2), (7.8, 2.4), (9.6, 7), (5, 3.2)], -1, 1, TRIM, top=.75)
  blade(bm, [(7, -1.9), (15, -2.4), (24, -1.4), (36, 4)], [(7, 1.9), (15, 2.0), (24, 3.4), (36.2, 4.2)],
        lambda t: .5 * (1 - .7 * t), 20, FULLER, glow=(3, 4, .05, .7))
  for x, y in ((11, -2.2), (15.5, -2.4), (20, -2)):
    blade(bm, [(x, y), (x + 2.4, y)], [(x - 1.4, y - 2.2), (x - 1, y - 2.3)], .28, 4)
  for s in (1, -1):
    gem(bm, (6.4, 0, .95 * s), 1.7, 1.2, .8)
  return bm


# ---------------------------------------------------------------- Templar: espada e escudo
def sword_common(bm):
  lathe(bm, [(-9, 1.2), (0, 1.35), (8, 1.2)], 10, GRIP, 1.1, .9)
  wrap(bm, -8.2, 7.6, 1.22, 1.7, .18, 10, 1.1, .9)


def sword_blade(bm, w, L, glow=None, h=.62):
  for sy in (1, -1):       # dois gumes: meia lâmina espelhada com o sulco no meio
    blade(bm, [(9, 0), (L * .6, 0), (L, 0)], [(9, w), (L * .6, w * .86), (L - 7, w * .62), (L, .02)],
          lambda t: h * (1 - .45 * t), 22, ((0, .45), (.20, .45), (.28, .95), (.62, .85), (1, .03)), M=mir(sy), glow=glow)


def sword_base():
  bm = bmesh.new()
  sword_common(bm)
  lathe(bm, [(-13.6, .9), (-13, 2.3), (-11, 2.7), (-9.4, 2.2), (-8.8, 1.3)], 10, TRIM, 1, .7)
  prism(bm, [(8, -10), (9.4, -11), (10.4, -9.6), (10.2, -2), (11, 0), (10.2, 2), (10.4, 9.6), (9.4, 11), (8, 10), (7.6, 0)],
        -1.2, 1.2, TRIM, top=.8)
  sword_blade(bm, 2.7, 88)
  return bm


def sword_legend():
  bm = bmesh.new()
  sword_common(bm)
  lathe(bm, [(-9.8, 1.6), (-9, 1.9), (-8.4, 1.3)], 10, TRIM)
  gem(bm, (-12.2, 0, 0), 3, 2, 1.8)
  for s in (1, -1):
    tube(bm, spl([(-9.4, 1.6 * s, 0), (-12, 2.7 * s, 0), (-15.2, .3 * s, 0)], 7), .55)
    M = mir(s)
    for a, b, c_ in (((8, 9), (10, 12), (19, 14)), ((8, 6), (10, 8), (17, 9.6)), ((8, 3), (10, 4.6), (15, 5.4))):   # asas
      blade(bm, [a, b], [(c_[0] - 1, c_[1]), c_], .8, 6, mi=TRIM, M=M)
    prism(bm, [(7.4, 0), (8, 11), (10.2, 11), (11.6, 4), (12, 0)], -1.3, 1.3, TRIM, M, top=.82)
    gem(bm, (9.8, 0, 1.2 * s), 2.2, 1.7, 1)
  sword_blade(bm, 3.1, 94, glow=(0, 1, .03, .62), h=.7)
  return bm


def shield(legend):
  """Escudo no referencial da pegada: topo em +X e face externa em −Z (o socket HandGrip_L_Templar espera assim), pegada atrás do centro."""
  bm = bmesh.new()
  W, HT, HB = 23, 30, 42

  def pt(u, v, d=0.0):
    half = W * (1 - max(0, -v) ** 2.1) if v < 0 else W * (1 - .05 * v)
    y = v * (HT if v > 0 else HB)
    if v > 0:
      y += -3.5 * (1 - abs(u)) ** 1.5 * v + 1.5 * abs(u) * v
    x = u * half
    return Vector((x, y, 8 - 6.5 * (x / W) ** 2 - 2.2 * (y / 40) ** 2 + d))

  nu, nv = 12, 18
  edges = []
  for d, mi in ((0, METAL), (-1.1, GRIP)):
    g = [[bm.verts.new(pt(-1 + 2 * i / nu, -.97 + 1.97 * j / nv, d)) for i in range(nu + 1)] for j in range(nv + 1)]
    for a, b in zip(g, g[1:]):
      for i in range(nu):
        q = (a[i], a[i + 1], b[i + 1], b[i])
        bm.faces.new(q if mi == METAL else q[::-1]).material_index = mi
    edges.append(g[0] + [row[-1] for row in g[1:]] + g[-1][-2::-1] + [row[0] for row in g[-2:0:-1]])
  # fecha a chapa: folha aberta fica invisível por um dos lados no UE
  for i in range(len(edges[0])):
    k = (i + 1) % len(edges[0])
    bm.faces.new((edges[1][i], edges[1][k], edges[0][k], edges[0][i])).material_index = TRIM
  side = [1 - 1.97 * j / 22 for j in range(1, 23)]
  tube(bm, [pt(-1 + 2 * i / 12, 1, -.5) for i in range(13)] + [pt(1, v, -.5) for v in side]
       + [pt(-1, v, -.5) for v in reversed(side)], 1.35 if legend else 1.1, 8, TRIM, True)
  for a, b in (((-1, .22), (1, .22)), ((0, -.93), (0, .97))):      # cruz em relevo
    tube(bm, [pt(a[0] + (b[0] - a[0]) * i / 15, a[1] + (b[1] - a[1]) * i / 15, .25) for i in range(16)], 1.5 if legend else 1.2)
  lathe(bm, [(-.5, 7), (1, 7), (1.8, 5.8), (4, 4), (5.2, 1.5), (5.4, .2)], 16, METAL, M=upz(*pt(0, .22)))
  if legend:
    gem(bm, pt(0, .22, 5.2), 4.5, 3.2, 2)
    for s in (1, -1):
      for k in range(3):
        blade(bm, [(2 + k, 14 - 6 * k), (2 + k, 9 - 6 * k)], [(18 - 2 * k, 22 - 7 * k), (17 - 2 * k, 20 - 7 * k)], .7, 6, mi=TRIM,
              M=Matrix.Diagonal((s, 1, 1, 1)) @ Matrix.Translation((0, 0, 8.2)) @ Matrix.Rotation(.18, 4, "Y"))
  for v in (.95, .55, -.05, -.4, -.7):
    for u in (-.83, .83):
      rivet(bm, *pt(u, v, .1), .7, .5, METAL)
  # convenção do UE: topo em +X; a alça fica no eixo do punho (X), então só o corpo gira
  bmesh.ops.rotate(bm, cent=(0, 0, 0), matrix=Matrix.Rotation(-math.pi / 2, 3, "Z"), verts=bm.verts[:])
  lathe(bm, [(-6, 1.2), (0, 1.4), (6, 1.2)], 8, GRIP)
  for s in (1, -1):
    tube(bm, [(6 * s, 0, 0), (8 * s, 0, 2), (9 * s, 0, 6.4)], .9)
  bmesh.ops.rotate(bm, cent=(0, 0, 0), matrix=Matrix.Rotation(math.pi, 3, "X"), verts=bm.verts[:])   # face para −Z
  return bm


# ---------------------------------------------------------------- Martial: cestus (molde = mão e luva do rig)
def cestus(side, legend, hand):
  """hand = pontos da mão enluvada no referencial da pegada. Placa no dorso, barra nos nós, tiras na palma e no punho."""
  bm = bmesh.new()
  d = -1.0 if side == "r" else 1.0

  def ring(y0, clr, win=1.1):
    pts = [p for p in hand if abs(p.y - y0) < win]
    xs, zs = sorted(p.x for p in pts), sorted(p.z for p in pts)
    k = max(1, len(xs) // 50)
    x0, x1, z0, z1 = xs[k], xs[-1 - k], zs[k], zs[-1 - k]
    return (x0 + x1) / 2, (z0 + z1) / 2, (x1 - x0) / 2 + clr, (z1 - z0) / 2 + clr

  def shell(ys, clr, th0, th1, mi, thick=.5, seg=20, ex=2.6):
    """Casca em volta da mão entre os ângulos th0..th1 (90 = dorso)."""
    full = th1 - th0 >= 359
    cols = []
    for y0 in ys:
      cx, cz, rx, rz = ring(y0, clr)
      rows = []
      for e in (0, thick):
        r = []
        for k in range(seg + (0 if full else 1)):
          a = math.radians(th0 + (th1 - th0) * k / seg)
          ca, sa = math.cos(a), math.sin(a) * d
          r.append(bm.verts.new((cx + (rx + e) * math.copysign(abs(ca) ** (2 / ex), ca), y0,
                                 cz + (rz + e) * math.copysign(abs(sa) ** (2 / ex), sa))))
        rows.append(r)
      cols.append(rows)
    m = len(cols[0][0])
    rng = [(k, (k + 1) % m) for k in range(m if full else m - 1)]
    fs = []
    for a, b in zip(cols, cols[1:]):
      for k, j in rng:
        fs += [bm.faces.new((a[1][k], a[1][j], b[1][j], b[1][k])), bm.faces.new((a[0][k], b[0][k], b[0][j], a[0][j]))]
      if not full:
        fs += [bm.faces.new((a[0][k], a[1][k], b[1][k], b[0][k])) for k in (0, m - 1)]
    for c_ in (cols[0], cols[-1]):
      fs += [bm.faces.new((c_[0][k], c_[0][j], c_[1][j], c_[1][k])) for k, j in rng]
    for f in fs:
      f.material_index = mi

  shell([-13.2, -12, -10.2], .5, 0, 360, GRIP, .6)                       # munhequeira
  shell([-12.6, -12.2], 1.0, 0, 360, TRIM)
  shell([-7.4, -6.2, -5], .25, 0, 360, GRIP, .45)                        # tira na palma
  shell([-9.8, -8, -6, -4, -2, -.4], .55, 25, 155, METAL, .75, 12)       # placa do dorso
  shell([-1.2, 0, 1.1], .75, 12, 168, TRIM, 1.0, 14)                     # barra dos nós dos dedos
  cx, cz, rx, rz = ring(0, .75)
  for k in range(4):
    x = cx + rx * .72 * (2 * k / 3 - 1)
    z = cz + d * (rz + 1.0) - d * (.9 if k in (0, 3) else .25)
    R = Vector((1, 0, 0)).rotation_difference(Vector((0, .8, d * .6)).normalized()).to_matrix().to_4x4()
    lathe(bm, [(-.6, 1.05), (.4, 1.0), (3.2 if legend else 1.5, .06 if legend else .55)], 6 if legend else 8, METAL,
          M=Matrix.Translation((x, .5, z)) @ R)
  _, cz2, _, rz2 = ring(-5, .55)
  zt = cz2 + d * (rz2 + .75)
  if legend:
    gem(bm, (cx, -5, zt), 2.6, 1.9, 1.1)
    for s in (1, -1):
      blade(bm, [(cx + 2.4 * s, -8.6), (cx + 2.4 * s, -3)], [(cx + 4.9 * s, -12.5), (cx + 4.5 * s, -7)], .5, 6, mi=TRIM,
            M=Matrix.Translation((0, 0, zt - d * .5)))
  else:
    for x, y in ((-2.2, -8), (2.2, -8), (-2.2, -3.6), (2.2, -3.6)):
      _, c0, _, r0 = ring(y, .55)
      rivet(bm, cx + x, y, c0 + d * (r0 + .55), .6, .45, TRIM, d)
  return bm


# ---------------------------------------------------------------- acabamento
def outward(bm, name):
  """Cada peça solta tem de ser fechada e ter volume positivo; o recalc às vezes vira peças finas do avesso."""
  todo = set(bm.faces)
  while todo:
    stack, isl = [todo.pop()], []
    while stack:
      f = stack.pop()
      isl.append(f)
      for e in f.edges:
        if len(e.link_faces) == 1:
          raise RuntimeError(f"{name}: peça aberta")
        for o in e.link_faces:
          if o in todo:
            todo.remove(o)
            stack.append(o)
    vol = 0.0
    for f in isl:
      c = [v.co for v in f.verts]
      vol += sum(c[0].dot(c[i].cross(c[i + 1])) for i in range(1, len(c) - 1))
    if vol < 0:
      bmesh.ops.reverse_faces(bm, faces=isl)


def finish(name, bm):
  bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=.002)
  bmesh.ops.dissolve_degenerate(bm, edges=bm.edges, dist=.002)
  bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
  outward(bm, name)
  me = bpy.data.meshes.new(name)
  bm.to_mesh(me)
  bm.free()
  for n, col in COLORS.items():
    m = bpy.data.materials.get("MW_" + n) or bpy.data.materials.new("MW_" + n)
    m.diffuse_color = (*col, 1)
    m.use_nodes = True
    b = m.node_tree.nodes.get("Principled BSDF")
    b.inputs["Base Color"].default_value = (*col, 1)
    b.inputs["Metallic"].default_value, b.inputs["Roughness"].default_value = (0, .75) if n == "Grip" else (1, .36)
    if n == "Glow":
      b.inputs["Emission Color"].default_value, b.inputs["Emission Strength"].default_value = (*col, 1), 2.5
    me.materials.append(m)
  ob = bpy.data.objects.new(name, me)
  bpy.context.scene.collection.objects.link(ob)
  bpy.context.view_layer.objects.active = ob
  for o in bpy.data.objects:
    o.select_set(o is ob)
  bv = ob.modifiers.new("Bevel", "BEVEL")
  bv.width, bv.segments, bv.limit_method, bv.angle_limit, bv.use_clamp_overlap = .12, 1, "ANGLE", math.radians(38), True
  bpy.ops.object.modifier_apply(modifier="Bevel")
  me.shade_smooth()
  me.set_sharp_from_angle(angle=math.radians(50))
  rd, sh = me.attributes.get("ridge"), me.attributes.get("sharp_edge")
  if rd:                  # vinco do chanfro: quina viva mesmo com ângulo pequeno
    rd = [x.value for x in rd.data]
    sh = sh or me.attributes.new("sharp_edge", "BOOLEAN", "EDGE")
    for e in me.edges:
      if rd[e.vertices[0]] > .9 and rd[e.vertices[1]] > .9:
        sh.data[e.index].value = True
    me.attributes.remove(me.attributes["ridge"])
  bpy.ops.object.mode_set(mode="EDIT")
  bpy.ops.mesh.select_all(action="SELECT")
  bpy.ops.uv.smart_project(angle_limit=math.radians(60), island_margin=.004)
  bpy.ops.object.mode_set(mode="OBJECT")
  paint(ob)
  return ob


def paint(ob):
  """Grava desgaste (quina convexa), oclusão (48 raios) e fio de corte na cor de vértice."""
  me = ob.data
  bm = bmesh.new()
  bm.from_mesh(me)
  wear, ao, tree = {}, {}, BVHTree.FromBMesh(bm)
  golden = math.pi * (3 - math.sqrt(5))
  dirs = []
  for i in range(48):
    z = 1 - 2 * (i + .5) / 48
    dirs.append(Vector((math.cos(golden * i) * math.sqrt(1 - z * z), math.sin(golden * i) * math.sqrt(1 - z * z), z)))
  for v in bm.verts:
    an = [e.calc_face_angle_signed(0) for e in v.link_edges if len(e.link_faces) == 2]
    wear[v.index] = min(1.0, max(0.0, max(an, default=0)) / 1.1)
    hit = tot = 0
    for d in dirs:
      k = d.dot(v.normal)
      if k > .05:
        tot += k
        r = tree.ray_cast(v.co + v.normal * .03, d, 7)
        if r[0]:
          hit += k * (1 - r[3] / 7)
    ao[v.index] = max(.15, 1 - 1.15 * hit / max(tot, 1e-6))
  bm.free()
  ed = me.attributes.get("edge")
  ev = [x.value for x in ed.data] if ed else [0] * len(me.vertices)
  ca = me.color_attributes.new("Col", "BYTE_COLOR", "CORNER")
  for lp in me.loops:
    i = lp.vertex_index
    ca.data[lp.index].color_srgb = (wear[i], ao[i], min(1, ev[i]), 1)
  if ed:
    me.attributes.remove(me.attributes["edge"])


def glove_points(side):
  """Pontos da mão + luva do Martial no referencial da pegada (lidos do rig)."""
  import umbra_anim_lib as L
  F, g = L._hand_frame(side), L._grip_point(side)
  ok = {"hand_" + side, "lowerarm_" + side, "lowerarm_twist_01_" + side, "thumb_01_" + side} | {
    f + "_metacarpal_" + side for f in L.FINGERS} | {f + "_01_" + side for f in L.FINGERS}
  inv, out = L.ARM.matrix_world.inverted(), []
  for n in ("Martial_Body", "Martial_Gloves"):
    o = bpy.data.objects[n]
    names = {x.index: x.name for x in o.vertex_groups}
    for v in o.data.vertices:
      if sum(e.weight for e in v.groups if names[e.group] in ok) > .6:
        out.append(F.transposed() @ (inv @ o.matrix_world @ v.co - g))
  return out


ALL = {
  "SM_Barbarian_Axe": axe_base, "SM_Barbarian_Axe_Legend": axe_legend,
  "SM_DarkMage_Scythe": scythe_base, "SM_DarkMage_Scythe_Legend": scythe_legend,
  "SM_Alchemist_Mace": mace_base, "SM_Alchemist_Mace_Legend": mace_legend,
  "SM_Assassin_Dagger": dagger_base, "SM_Assassin_Dagger_Legend": dagger_legend,
  "SM_Templar_Sword": sword_base, "SM_Templar_Sword_Legend": sword_legend,
  "SM_Templar_Shield": lambda: shield(False), "SM_Templar_Shield_Legend": lambda: shield(True),
}


def build(hands):
  for n, fn in ALL.items():
    finish(n, fn())
  for s in "rl":
    for leg in (False, True):
      finish("SM_Martial_Cestus_" + s.upper() + ("_Legend" if leg else ""), cestus(s, leg, [Vector(p) for p in hands[s]]))


def sheet():
  sc = bpy.context.scene
  sc.render.engine = "CYCLES"
  sc.cycles.samples, sc.cycles.use_denoising = 24, True
  sc.render.resolution_x, sc.render.resolution_y = 1500, 1150
  sc.world = bpy.data.worlds.new("W")
  sc.world.use_nodes = True
  sc.world.node_tree.nodes["Background"].inputs[0].default_value = (.35, .38, .42, 1)
  for rot, e in (((.7, .3, .4), 3.5), ((-.6, .8, 0), 2)):
    li = bpy.data.objects.new("L", bpy.data.lights.new("L", "SUN"))
    li.data.energy, li.rotation_euler = e, rot
    sc.collection.objects.link(li)
  cam = bpy.data.objects.new("C", bpy.data.cameras.new("C"))
  sc.collection.objects.link(cam)
  cam.data.type, cam.data.clip_end, sc.camera = "ORTHO", 2000, cam
  obs = [o for o in bpy.data.objects if o.name.startswith("SM_")]
  deg = math.radians
  for grp, keys, sp, size in (("grandes", ("Axe", "Scythe"), (185, 100), 380), ("medias", ("Mace", "Sword", "Dagger"), (125, 34), 250),
                              ("escudo_cestus", ("Shield", "Cestus"), None, 235)):
    sel = [o for o in obs if any(k in o.name for k in keys)]
    for o in obs:
      o.hide_render = o not in sel
    if sp:
      for i, o in enumerate(sel):
        o.location, o.rotation_euler = ((i % 2) * sp[0], -(i // 2) * sp[1], 0), (deg(-18), 0, 0)
      cam.location = (sp[0] / 2, -((len(sel) - 1) // 2) * sp[1] / 2 + 8, 500)
    else:
      for i, o in enumerate(x for x in sel if "Cestus" in x.name):
        o.scale, o.location = (2.4,) * 3, ((i % 2) * 62 - 95, 28 - (i // 2) * 62, 0)
        o.rotation_euler = (deg(150 if "_R" in o.name else -30), 0, 0)
      for i, o in enumerate(x for x in sel if "Shield" in x.name):
        o.location, o.rotation_euler = (28 + i * 60, 5, 0), (deg(-15), deg(15), 0)
      cam.location = (0, 0, 500)
    cam.data.ortho_scale = size
    sc.render.filepath = f"{OUT}qa/{grp}.png"
    bpy.ops.render.render(write_still=True)
    print("SHEET", grp)
  for o in obs:
    o.location, o.rotation_euler, o.scale, o.hide_render = (0, 0, 0), (0, 0, 0), (1, 1, 1), False


def export():
  os.makedirs(OUT + "export", exist_ok=True)
  for o in [o for o in bpy.data.objects if o.name.startswith("SM_")]:
    o.scale = (.01,) * 3
    for x in bpy.data.objects:
      x.select_set(x is o)
    bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=f"{OUT}export/{o.name}.fbx", use_selection=True, object_types={"MESH"},
                             mesh_smooth_type="FACE", colors_type="SRGB", add_leaf_bones=False, bake_anim=False)
    o.scale = (1, 1, 1)
    print("EXPORT", o.name)


def main():
  arg = sys.argv[sys.argv.index("--") + 1:]
  sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
  hf = OUT + "martial_hands.json"
  if "hands" in arg:      # rodar com o martial_rig.blend aberto: grava o molde das mãos
    with open(hf, "w") as fh:
      json.dump({s: [[round(x, 3) for x in p] for p in glove_points(s)] for s in "rl"}, fh)
    print("SHEET hands")
    return
  bpy.ops.wm.read_factory_settings(use_empty=True)
  with open(hf) as fh:
    build(json.load(fh))
  for o in bpy.data.objects:
    if o.type == "MESH":
      bb = [[round(f(v[i] for v in o.bound_box), 1) for f in (min, max)] for i in range(3)]
      print("QA", o.name, "tris", sum(len(p.vertices) - 2 for p in o.data.polygons), bb)
  if "sheet" in arg:
    sheet()
  if "export" in arg:
    export()
  bpy.ops.wm.save_as_mainfile(filepath=OUT + "umbra_weapons.blend")


if __name__ == "__main__":
  main()
