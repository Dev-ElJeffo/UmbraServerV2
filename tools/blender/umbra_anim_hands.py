# umbra_anim_hands.py — mãos medidas no próprio personagem: lado da palma, ponto da pegada e dedos que fecham no cabo
#
# O lado da palma vale para a mão inteira (antes era calculado dedo a dedo e errava nos corpos V2: dedos dobravam para
# trás e o cabo ficava nas costas da mão). A pegada usa a espessura real da palma e o raio do cabo da arma; cada dedo e
# o polegar fecham até encostar nele. Espaço: armature em repouso, cm.
import math
import random

import bpy
from mathutils import Matrix, Quaternion, Vector
from mathutils.bvhtree import BVHTree

ARM = bpy.data.objects["root"]
FINGERS = ("index", "middle", "ring", "pinky")
RF = {"index": .85, "middle": .9, "ring": .85, "pinky": .72}      # raio de cada dedo
RT = 1.0
HANDLE = {}          # raio do cabo por mão (cm); preenchido por measure_handle
_C = {}


def head(n):
  return ARM.data.bones[n].head_local.copy()


def rot(axis, deg):
  return Quaternion(axis.normalized(), math.radians(deg))


def palm(side):
  """Normal que sai da palma: perpendicular à mão, para o lado em que o polegar se opõe."""
  k = ("palm", side)
  if k not in _C:
    lat = head("index_01_" + side) - head("pinky_01_" + side)
    fd = head("middle_01_" + side) - head("hand_" + side)
    n = fd.cross(lat).normalized()
    ctr = (head("index_01_" + side) + head("pinky_01_" + side) + head("hand_" + side)) / 3
    s = (head("thumb_02_" + side) - ctr).dot(n) + (head("thumb_03_" + side) - ctr).dot(n)
    s += sum((head(f + "_03_" + side) - head(f + "_01_" + side)).normalized().dot(n) for f in FINGERS) * 1.5
    _C[k] = n if s > 0 else -n
  return _C[k]


def _tree():
  if "tree" not in _C:
    vs, fs, inv = [], [], ARM.matrix_world.inverted()
    for o in bpy.data.objects:
      if o.type == "MESH" and o.parent is ARM and o.name.endswith(("_Body", "_Gloves")):
        b, M = len(vs), inv @ o.matrix_world
        vs += [M @ v.co for v in o.data.vertices]
        fs += [[b + i for i in p.vertices] for p in o.data.polygons]
    _C["tree"] = BVHTree.FromPolygons(vs, fs)
  return _C["tree"]


def thickness(side):
  """Menor medida das duas mãos: a malha solta de uma luva não engana a outra."""
  return max(.3, min(_thick("r"), _thick("l")))


def _thick(side):
  """Distância do osso até a superfície da palma (com luva), na base dos dedos."""
  k = ("thick", side)
  if k not in _C:
    p, out = palm(side), []
    for f in ("index", "middle", "ring"):
      o, d = head(f + "_01_" + side).lerp(head(f + "_metacarpal_" + side), .12), 0.0
      while True:
        h = _tree().ray_cast(o + p * (d + .01), p, 4.0 - d)
        if h[0] is None:
          break
        d = (h[0] - o).dot(p)
      out.append(d or 1.2)
    _C[k] = min(2.6, sorted(out)[1])
  return _C[k]


def frame(side):
  hd = head("index_metacarpal_" + side) - head("pinky_metacarpal_" + side)
  fd = head("middle_01_" + side) - head("middle_metacarpal_" + side)
  a = hd.normalized()
  b = (fd - fd.project(a)).normalized()
  return Matrix((a, b, a.cross(b))).transposed()


def grip_point(side):
  """Centro do cabo: encostado na palma, logo atrás da base dos dedos."""
  base = head("middle_01_" + side)
  fd = (base - head("middle_metacarpal_" + side)).normalized()
  p = palm(side)
  p = (p - p.project(fd)).normalized()
  if side not in HANDLE:      # punho fechado (cestus): o ponto usado na modelagem
    return base + p * 3.2 - fd * 1.0
  return base + p * (thickness(side) + HANDLE[side] - .15) - fd * .6


def measure_handle(side, ob, M, lim=None):
  """Raio do cabo na região da mão (M = matriz da arma em repouso; lim = ignora o que passa desse raio, como a placa do escudo)."""
  vs = [v.co for v in bpy.data.objects[ob].data.vertices if abs(v.co.x) < 7 and (not lim or math.hypot(v.co.y, v.co.z) < lim)]
  HANDLE[side] = max(1.0, min(2.4, sorted(math.hypot(v.y, v.z) for v in vs)[int(len(vs) * .6)])) if vs else 1.6


def _chain(names, qs):
  """FK de uma cadeia em repouso: juntas e ponta estimada."""
  P = [head(n) for n in names]
  P.append(P[-1] + (P[-1] - P[-2]) * .85)
  D, out = Matrix.Identity(3), [P[0].copy()]
  for i, q in enumerate(qs):
    D = D @ q.to_matrix()
    out.append(out[-1] + D @ (P[i + 1] - P[i]))
  return out


def _axis_dist(p, G, a):
  d = p - G
  return (d - d.project(a)).length


def _finger(side, f, r):
  names = [f"{f}_0{i}_{side}" for i in (1, 2, 3)]
  p, G, a = palm(side), grip_point(side), frame(side).col[0]
  d0 = (head(names[2]) - head(names[0])).normalized()
  ax = d0.cross(p).normalized()
  best = (1e9, None)
  for a1 in range(15, 96, 5):
    for a2 in range(25, 116, 5):
      a3 = a2 * .62
      pts = _chain(names, [rot(ax, a1), rot(ax, a2), rot(ax, a3)])
      cost = (a1 - 62) ** 2 * 2e-4 + (a2 - 80) ** 2 * 1e-4
      for i in (0, 1, 2):
        for t in (.35, .7, 1.0):
          g = _axis_dist(pts[i].lerp(pts[i + 1], t), G, a) - r - RF[f]
          cost += g * g * (6 if g < 0 else .5 if i else .15)
      if cost < best[0]:
        best = (cost, (a1, a2, a3))
  a1, a2, a3 = best[1]
  return ax, (a1, a2, a3)


def _thumb(side, fingers, r):
  """Polegar por cima do indicador/médio, sem entrar no cabo nem nos dedos."""
  names = [f"thumb_0{i}_{side}" for i in (1, 2, 3)]
  p, G, a = palm(side), grip_point(side), frame(side).col[0]
  ip, mp = fingers["index"], fingers["middle"]
  rest = [head(n) for n in names]
  T = ip[2].lerp(ip[3], .35).lerp(mp[2].lerp(mp[3], .3), .35)
  out = T - G
  out = (out - out.project(a)).normalized()
  T = T + out * (RF["index"] + RT * .75)
  segs = [(q[i], q[i + 1], RF[f]) for f, q in fingers.items() for i in (0, 1, 2)]
  td = (rest[2] - rest[0]).normalized()
  flex = td.cross(T - rest[1]).normalized()
  e1, e2, e3 = td, flex, td.cross(flex).normalized()

  def seg_pt(x, A, B):
    u = B - A
    return (x - (A + u * max(0, min(1, (x - A).dot(u) / u.length_squared)))).length

  def cost(v):
    q = [rot(e1, v[0]) @ rot(e2, v[1]) @ rot(e3, v[2]), rot(flex, v[3]), rot(flex, v[4])]
    pts = _chain(names, q)
    c = (pts[3] - T).length_squared * .5 + (v[0] / 40) ** 2 + (v[1] / 60) ** 2 + (v[2] / 45) ** 2 + ((v[3] - 25) / 40) ** 2 + ((v[4] - 30) / 45) ** 2
    for i in (0, 1, 2):
      for t in (.5, 1.0):
        x = pts[i].lerp(pts[i + 1], t)
        g = _axis_dist(x, G, a) - r - RT * .9
        c += 4 * g * g if g < 0 and i else 0
        if i:
          for A, B, rf in segs:
            g = seg_pt(x, A, B) - rf - RT * .8
            c += 3 * g * g if g < 0 else 0
    return c, q

  lim = ((-35, 35), (-25, 60), (-35, 35), (0, 65), (0, 75))
  rnd, best = random.Random(7), (1e9, None, None)
  for _ in range(5):
    v = [rnd.uniform(*x) * .5 for x in lim]
    c, q = cost(v)
    s = 18.0
    for k in range(700):
      w = [max(l, min(h, x + rnd.gauss(0, s))) for x, (l, h) in zip(v, lim)]
      c2, q2 = cost(w)
      if c2 < c:
        v, c, q = w, c2, q2
      if k % 100 == 99:
        s *= .6
    if c < best[0]:
      best = (c, q, v)
  return best[1]


OPEN = {"index": (4, 6, 4), "middle": (7, 9, 6), "ring": (10, 12, 8), "pinky": (12, 14, 9)}           # mão aberta, com vida
LOOSE = {"index": (18, 26, 16), "middle": (24, 34, 20), "ring": (30, 40, 24), "pinky": (34, 42, 26)}   # mão solta


def grasp(side):
  """(aberta, solta, fechada): três dicionários osso -> quaternion."""
  k = ("grasp", side)
  if k in _C:
    return _C[k]
  p, r = palm(side), HANDLE.get(side, .75)
  o, l, g, ch = {}, {}, {}, {}
  for f in FINGERS:
    names = [f"{f}_0{i}_{side}" for i in (1, 2, 3)]
    ax, an = _finger(side, f, r)
    if side not in HANDLE:    # punho fechado de verdade
      an = {"index": (78, 100, 62), "middle": (82, 102, 62), "ring": (85, 102, 62), "pinky": (87, 100, 60)}[f]
    for i, n in enumerate(names):
      o[n], l[n], g[n] = rot(ax, OPEN[f][i]), rot(ax, LOOSE[f][i]), rot(ax, an[i])
    ch[f] = _chain(names, [g[n] for n in names])
  tq = _thumb(side, ch, r)
  I = Quaternion()
  for i, n in enumerate(f"thumb_0{j}_{side}" for j in (1, 2, 3)):
    g[n], l[n], o[n] = tq[i], I.slerp(tq[i], .35), I.slerp(tq[i], .08)
  _C[k] = (o, l, g)
  return _C[k]


def fist(side, amount=1.0):
  """0 = aberta, 0,4 = solta, 1 = fechada no cabo (ou punho)."""
  o, l, g = grasp(side)
  a = max(0.0, min(1.0, amount))
  if a <= .4:
    return {n: o[n].slerp(l[n], a / .4) for n in o}
  return {n: l[n].slerp(g[n], (a - .4) / .6) for n in o}
