# umbra_anim_solver.py — motor de animação por trilhas para o SK_Mannequin (sem depsgraph; roda em background)
#
# Cada clipe é um dict de trilhas {nome: [(frame, valores), ...]}. O corpo é FK; pernas e braços são IK
# analítico, então a pose descreve ONDE a mão, a arma e o pé estão. Unidades: cm e graus.
# Espaço do personagem: (r, f, u) = direita, frente, cima. Armature: (-r, -f, u).
#
# Trilhas: hip (r,f,u) | hipR, chest, look (flexão p/ frente, inclina p/ esquerda, gira p/ esquerda)
#   R, L = posição da pegada; Rup, Lup = eixo do cabo/frasco (mindinho -> indicador)
#   Rpole, Lpole = desvio do cotovelo | Led + Lew = direção dos nós dos dedos e peso (0 = automático)
#   Rb, Lb = espaço da mão: 0 = peito, 1 = quadril | fistR, fistL, idxL (indicador esticado 0..1)
#   fl, fr = pé (r, f, u, calcanhar, giro): calcanhar > 0 sobe girando na bola; < 0 ergue a ponta
#   knL, knR = desvio do joelho (r,f,u)
# O cabo é simétrico no próprio eixo: sem Led, os nós dos dedos seguem o antebraço (pulso mais neutro).
import math

import bpy
from mathutils import Matrix, Quaternion, Vector

import umbra_anim_lib as L

ARM = bpy.data.objects["root"]
BONES = [b.name for b in ARM.data.bones]
PARENT = {b.name: (b.parent.name if b.parent else None) for b in ARM.data.bones}
REST = {b.name: b.matrix_local.to_3x3() for b in ARM.data.bones}
POS = {b.name: b.head_local.copy() for b in ARM.data.bones}
SPINE = ("spine_01", "spine_02", "spine_03", "spine_04", "spine_05")
SPINE_W = (.22, .20, .20, .20, .18)
IK_SRC = dict(L.IK_MAP)
MOVES = ("pelvis",) + tuple(IK_SRC)
WRIST = math.radians(52)
MARGIN = {"fore": 5.2, "hand": 5.0}
FINGER_Q = {}


def c(v):
  return Vector((-v[0], -v[1], v[2]))


def free_bones():
  """Osso conectado ao pai ignora a posição: solta o pelvis e os ik_* (o importador de FBX conecta alguns)."""
  if not any(ARM.data.bones[n].use_connect for n in MOVES):
    return
  bpy.context.view_layer.objects.active = ARM
  bpy.ops.object.mode_set(mode="EDIT")
  for n in MOVES:
    ARM.data.edit_bones[n].use_connect = False
  bpy.ops.object.mode_set(mode="OBJECT")


def eul(v):
  """(flexão, inclina esq., gira esq.) -> rotação no espaço do armature."""
  return (Matrix.Rotation(math.radians(v[2]), 3, "Z") @ Matrix.Rotation(math.radians(v[1]), 3, "Y")
          @ Matrix.Rotation(math.radians(v[0]), 3, "X"))


def frame(a, b):
  a = a.normalized()
  b = (b - b.project(a)).normalized()
  return Matrix((a, b, a.cross(b))).transposed()


def smooth(x):
  x = min(1.0, max(0.0, x))
  return x * x * (3 - 2 * x)


def sample(keys, f, loop=None):
  """Hermite monotônica: sem overshoot entre chaves (o overshoot é escrito nas chaves)."""
  n = len(keys)
  if loop:
    f %= loop
  if n == 1 or f <= keys[0][0]:
    return keys[0][1]
  if f >= keys[-1][0]:
    return keys[-1][1]
  i = max(j for j in range(n - 1) if keys[j][0] <= f)
  t0, v0 = keys[i]
  t1, v1 = keys[i + 1]
  h, s = t1 - t0, (f - t0) / (t1 - t0)

  def slope(j, k):
    return (keys[j + 1][1][k] - keys[j][1][k]) / (keys[j + 1][0] - keys[j][0])

  def tan(j, k):
    if j == 0 or j == n - 1:
      if not loop:
        return 0.0
      a, b = slope(n - 2, k), slope(0, k)
    else:
      a, b = slope(j - 1, k), slope(j, k)
    return 0.0 if a * b <= 0 else 2 * a * b / (a + b)

  out = []
  for k in range(len(v0)):
    m0, m1 = tan(i, k), tan(i + 1, k)
    out.append((2 * s**3 - 3 * s**2 + 1) * v0[k] + (s**3 - 2 * s**2 + s) * h * m0
               + (-2 * s**3 + 3 * s**2) * v1[k] + (s**3 - s**2) * h * m1)
  return tuple(out)


# ---------------------------------------------------------------- pegadas
def _preview(ob, bone):
  o, b = bpy.data.objects[ob], ARM.data.bones[bone]
  return b.matrix_local @ Matrix.Translation((0, b.length, 0)) @ o.matrix_parent_inverse @ o.matrix_basis


def _grips():
  out = {}
  for s, ob in (("r", "PREVIEW_Mace"), ("l", "PREVIEW_Flask")):
    M = _preview(ob, "hand_" + s)
    fd = POS["middle_01_" + s] - POS["middle_metacarpal_" + s]
    ax = M.col[0].to_3d().normalized()
    out[s] = (M.translation.copy(), ax, frame(ax, fd).inverted(), fd.normalized())
  return out


GRIP = _grips()


def mace_back():
  """Pegada e eixo da arma nas costas, em (r,f,u) do peito em repouso."""
  M = _preview("PREVIEW_MaceBack", "spine_05")
  t, a = M.translation, M.col[0].to_3d().normalized()
  return (-t.x, -t.y, t.z), (-a.x, -a.y, a.z)


def finger_rot(side, fist, idx):
  key = (side, round(fist, 2), round(idx, 2))
  if key not in FINGER_Q:
    d = L.fist(side, max(0.0, fist))
    if idx > 0:
      for k in d:
        if k.startswith("index"):
          d[k] = d[k].slerp(Quaternion(), min(1.0, idx))
    FINGER_Q[key] = {k: q.to_matrix() for k, q in d.items()}
  return FINGER_Q[key]


# ---------------------------------------------------------------- tronco para folga (raio por altura e ângulo)
TORSO = {}
ZS, NA = 3.0, 48


def axis_y(z):
  return 0.0 if z < 150 else -2.0


def _sector(x, y):
  return int((math.atan2(y, x) + math.pi) / (2 * math.pi) * NA) % NA


def build_torso(names):
  """Raio externo do tronco/cabeça em repouso, por fatia de 3 cm e setor de 7,5 graus."""
  ok = {"pelvis", "neck_01", "neck_02", "head"} | set(SPINE)
  inv = ARM.matrix_world.inverted()
  t = {}
  for n in names:
    o = bpy.data.objects[n]
    g = {x.index: x.name for x in o.vertex_groups}
    for v in o.data.vertices:
      p = inv @ o.matrix_world @ v.co
      if p.z < 84 or sum(e.weight for e in v.groups if g[e.group] in ok) < .7:
        continue
      y = p.y - axis_y(p.z)
      k = (int(p.z // ZS), _sector(p.x, y))
      t[k] = max(t.get(k, 0), math.hypot(p.x, y))
  TORSO.clear()
  for z in {k[0] for k in t}:
    for a in range(NA):
      TORSO[z, a] = max(t.get((z, (a + d) % NA), 0) for d in (-1, 0, 1))


def torso_gap(p):
  """Distância radial (cm) de um ponto (espaço de repouso) à superfície do tronco; negativo = dentro."""
  y = p.y - axis_y(p.z)
  a, z = _sector(p.x, y), int(p.z // ZS)
  m = max(TORSO.get((z + d, a), 0) for d in (-1, 0, 1))
  return (math.hypot(p.x, y) - m if m else 99.0), Vector((p.x, y, 0)).normalized()


# ---------------------------------------------------------------- pose
class Pose:
  """Rotação acumulada (D, relativa ao repouso) e posição (P) de cada osso, no espaço do armature."""

  def __init__(self):
    self.D = {"root": Matrix.Identity(3)}
    self.P = {"root": POS["root"].copy()} if "root" in POS else {"root": Vector()}
    self.info = {}

  def fk(self, name, local=None):
    """local = rotação relativa ao pai, expressa no espaço do armature em repouso."""
    Dp = self.D[PARENT[name]]
    self.setD(name, Dp @ local if local is not None else Dp.copy())

  def setD(self, name, D):
    par = PARENT[name]
    self.P[name] = self.P[par] + self.D[par] @ (POS[name] - POS[par])
    self.D[name] = D


def two_bone(S, T, a, b, pole, lim=.985):
  dist = (T - S).length
  d = max(min(dist, (a + b) * lim), abs(a - b) + 2.0)
  u = (T - S).normalized()
  v = (pole - pole.project(u)).normalized()
  x = (a * a - b * b + d * d) / (2 * d)
  return S + u * x + v * math.sqrt(max(a * a - x * x, 0)), S + u * d, dist - d


def _leg(ps, s, foot_key, kn, info):
  r_, f_, u_, heel, yaw = foot_key
  up, lo, ft, bl = "thigh_" + s, "calf_" + s, "foot_" + s, "ball_" + s
  Y = Matrix.Rotation(math.radians(yaw), 3, "Z")
  ball = POS[bl] + c((r_, f_, u_))
  lat = Y @ Vector((1, 0, 0))
  DH = ps.D["pelvis"]
  S = ps.P["pelvis"] + DH @ (POS[up] - POS["pelvis"])
  a, b = (POS[lo] - POS[up]).length, (POS[ft] - POS[lo]).length
  for _ in range(40):
    R = Matrix.Rotation(math.radians(heel), 3, lat)
    if heel >= 0:
      Df, Db, foot = R @ Y, Y, ball + R @ (Y @ (POS[ft] - POS[bl]))
    else:   # ponta erguida: gira no calcanhar
      hp0 = Vector((POS[ft].x, POS[ft].y + 5, 0))
      Df = Db = R @ Y
      foot = ball + Y @ (hp0 - POS[bl]) + R @ (Y @ (POS[ft] - hp0))
    if heel < 0 or (foot - S).length <= (a + b) * .995:
      break
    heel += 1.5   # perna não alcança: o calcanhar sobe
  sg = -1 if s == "l" else 1
  pole = (Y @ Vector((0, -1, 0))) * .8 + DH @ Vector((0, -.5, 0)) + c((sg * .12, 0, 0)) + c(kn) / 60
  E, T, gap = two_bone(S, foot, a, b, pole, .995)
  n0 = (POS[lo] - POS[up]).cross(POS[ft] - POS[lo])
  if n0.x < 0:
    n0 = -n0
  n = (E - S).cross(T - E)
  ps.setD(up, frame(E - S, n) @ frame(POS[lo] - POS[up], n0).inverted())
  ps.setD(lo, frame(T - E, n) @ frame(POS[ft] - POS[lo], n0).inverted())
  ps.setD(ft, Df)
  ps.setD(bl, Db)
  info["gap"]["leg_" + s] = gap
  info["knee_" + s] = math.degrees((E - S).angle(T - E))


def _arm(ps, s, tr, g, f, push, info):
  K, sg = s.upper(), (1 if s == "r" else -1)
  DC, PC, DH, PH = ps.D["spine_05"], ps.P["spine_05"], ps.D["pelvis"], ps.P["pelvis"]
  w, pos, up = g(K + "b")[0], c(g(K)), c(g(K + "up")).normalized()
  G = (PC + DC @ (pos - POS["spine_05"])).lerp(PH + DH @ (pos - POS["pelvis"]), w)
  ax = ((DC @ up) * (1 - w) + (DH @ up) * w).normalized()
  if push:
    G = G + push[s]
  cl_n, up_n, lo_n, ha_n = ("clavicle_" + s, "upperarm_" + s, "lowerarm_" + s, "hand_" + s)
  # clavícula acompanha a altura e o alcance da mão
  rel = DC.inverted() @ (G - (PC + DC @ (POS[up_n] - POS["spine_05"])))
  rise = smooth((rel.z + 5) / 60) * 16 - smooth(-(rel.z + 35) / 40) * 2
  fwd = smooth((-rel.y - 15) / 50) * 9 - smooth((rel.y - 5) / 25) * 9
  ps.fk(cl_n, Matrix.Rotation(math.radians(sg * fwd), 3, "Z") @ Matrix.Rotation(math.radians(sg * rise), 3, "Y"))
  S = ps.P[cl_n] + ps.D[cl_n] @ (POS[up_n] - POS[cl_n])
  a, b = (POS[lo_n] - POS[up_n]).length, (POS[ha_n] - POS[lo_n]).length
  hi = smooth((rel.z + 10) / 50)
  pole = DC @ (c((sg * (.55 + .5 * hi), -.45 + .35 * hi, -1 + .55 * hi)) + c(g(K + "pole")) / 30)
  gp, _, Finv, fd0 = GRIP[s]
  lew = g(K + "ew")[0] if K + "ew" in tr else 0.0
  fa = (G - S).normalized()
  ax0 = ax
  for _ in range(16):
    # pulso: o cabo inclina até WRIST graus; passou disso, a mão segue o antebraço
    si, pr = ax0.dot(fa), ax0 - ax0.project(fa)
    if abs(si) > math.sin(WRIST) and pr.length > .02:
      ax = pr.normalized() * math.cos(WRIST) + fa * math.copysign(math.sin(WRIST), si)
    else:
      ax = ax0
    ed = fa - fa.project(ax)
    ed = ed.normalized() if ed.length > 1e-3 else DC @ Vector((0, -1, 0))
    if lew > 0:
      e2 = DC @ c(g(K + "ed"))
      ed = (ed * (1 - lew) + (e2 - e2.project(ax)).normalized() * lew).normalized()
    Rh = frame(ax, ed) @ Finv
    E, Tc, gap = two_bone(S, G - Rh @ (gp - POS[ha_n]), a, b, pole)
    fa = (fa + (Tc - E).normalized()).normalized()
  fa = (Tc - E).normalized()
  n0 = (POS[lo_n] - POS[up_n]).cross(POS[ha_n] - POS[lo_n])
  n = (E - S).cross(Tc - E)
  ps.setD(up_n, frame(E - S, n) @ frame(POS[lo_n] - POS[up_n], n0).inverted())
  Dl = frame(Tc - E, n) @ frame(POS[ha_n] - POS[lo_n], n0).inverted()
  # torção do antebraço: parte no osso e o resto nos ossos twist, contínua de um quadro para o outro
  b0, b1 = Dl @ n0, Rh @ n0
  b1 = b1 - b1.project(fa)
  phi = math.atan2(b0.cross(b1).dot(fa), b0.dot(b1)) if b1.length > 1e-4 else 0.0
  mem = tr.setdefault("_phi", {})
  pv = mem.get((s, f - 1))
  if pv is not None:
    while phi - pv > math.pi:
      phi -= 2 * math.pi
    while phi - pv < -math.pi:
      phi += 2 * math.pi
  mem[s, f] = phi
  ps.setD(lo_n, Matrix.Rotation(phi * .35, 3, fa) @ Dl)
  for tw, k in (("lowerarm_twist_02_" + s, .55), ("lowerarm_twist_01_" + s, .8)):
    ps.setD(tw, Matrix.Rotation(phi * k, 3, fa) @ Dl)
  ps.setD(ha_n, Rh)
  info["gap"]["arm_" + s] = gap
  info["wrist"][s] = math.degrees(fa.angle(Rh @ fd0))
  info["twist_" + s] = math.degrees(phi)
  # folga antebraço/mão x tronco, medida no espaço de repouso
  worst = (99, Vector())
  kn = Tc + Rh @ (POS["middle_02_" + s] - POS[ha_n])
  for t_, A_, B_, mg in ((.45, E, Tc, "fore"), (.75, E, Tc, "fore"), (1, E, Tc, "fore"),
                         (.5, Tc, kn, "hand"), (1, Tc, kn, "hand")):
    p = A_.lerp(B_, t_)
    for D_, P_, n_ in ((DC, PC, "spine_05"), (DH, PH, "pelvis")):
      q = D_.inverted() @ (p - P_) + POS[n_]
      if (n_ == "pelvis") != (q.z < 108):
        continue
      d, nr = torso_gap(q)
      d -= MARGIN[mg]
      if d < worst[0]:
        worst = (d, (D_ @ nr) * max(0, -d))
  info["pen"][s] = worst


def solve(tr, f, push=None, loop=None):
  def g(k, lag=0.0):
    return sample(tr[k], f - lag, loop)

  ps = Pose()
  info = ps.info = {"gap": {}, "wrist": {}, "pen": {}}
  ps.D["pelvis"], ps.P["pelvis"] = eul(g("hipR")), POS["pelvis"] + c(g("hip"))
  for i, (n, w) in enumerate(zip(SPINE, SPINE_W)):
    ps.fk(n, eul([x * w for x in g("chest", .35 * i)]))
  # cabeça: estabiliza o olhar para a frente e soma a trilha "look"
  lk, hr, ch = g("look", 1.0), g("hipR", .8), g("chest", 1.6)
  fx, sd, yw = [hr[i] + ch[i] for i in range(3)]
  nk = (-.72 * fx + lk[0], -.6 * sd + lk[1], -.85 * yw + lk[2])
  for n, w in (("neck_01", .3), ("neck_02", .25), ("head", .45)):
    ps.fk(n, eul([x * w for x in nk]))
  _leg(ps, "l", g("fl"), g("knL"), info)
  _leg(ps, "r", g("fr"), g("knR"), info)
  q = {}
  for s in "rl":
    _arm(ps, s, tr, g, f, push, info)
    q.update(finger_rot(s, g("fist" + s.upper())[0], g("idxL")[0] if s == "l" else 0))
  for n in BONES:
    if n not in ps.D and n not in IK_SRC and PARENT[n]:
      ps.fk(n, q.get(n))
  for ik, src in L.IK_MAP:
    ps.D[ik], ps.P[ik] = ps.D[src].copy(), ps.P[src] + ps.D[src] @ (POS[ik] - POS[src])
  return ps


def local_pose(ps):
  """Rotação e posição locais (matrix_basis) de cada osso."""
  out = {}
  for n, D in ps.D.items():
    if n not in REST:
      continue
    par = PARENT[n]               # sem pai (pelvis, ik_foot_root...): o espaço é o do armature
    Dp, Pp = (ps.D[par], ps.P[par]) if par in ps.D else (Matrix.Identity(3), POS[par] if par else Vector())
    R = REST[n].inverted()
    q = (R @ (Dp.inverted() @ D) @ REST[n]).to_quaternion()
    out[n] = (q, R @ (Dp.inverted() @ (ps.P[n] - Pp) - (POS[n] - (POS[par] if par else Vector()))))
  return out


def _clear_push(tr, fr, f_end, loop):
  """Afasta as mãos do tronco onde faltar folga, suavizando no tempo."""
  lp = f_end if loop else None
  push = {f: {"r": Vector(), "l": Vector()} for f in fr}
  for _ in range(5):
    need = {f: solve(tr, f, push[f], lp).info["pen"] for f in fr}
    if all(need[f][s][0] >= -.15 for f in fr for s in "rl"):
      break
    for s in "rl":
      raw = [need[f][s][1] if need[f][s][0] < 0 else Vector() for f in fr]
      for i, f in enumerate(fr):
        best = Vector()
        for d in range(-4, 5):
          j = (i + d) % f_end if loop else i + d
          if 0 <= j < len(raw):
            v = raw[j] * math.exp(-(d / 2.2) ** 2)
            if v.length > best.length:
              best = v
        push[f][s] = push[f][s] + best * 1.05
  return push


def bake(name, tr, f_end, loop=False):
  """Resolve todos os quadros, grava as F-curves e devolve (poses, QA)."""
  free_bones()
  fr = list(range(f_end + 1))
  push = _clear_push(tr, fr, f_end, loop)
  poses = [solve(tr, f, push[f], f_end if loop else None) for f in fr]
  loc = [local_pose(p) for p in poses]
  old = bpy.data.actions.get(name)
  if old:
    bpy.data.actions.remove(old)
  act = bpy.data.actions.new(name)
  act.use_fake_user = True
  ARM.animation_data_create()
  ARM.animation_data.action = act

  def write(path, i, grp, vals):
    fc = act.fcurve_ensure_for_datablock(ARM, path, index=i, group_name=grp)
    fc.keyframe_points.clear()
    fc.keyframe_points.add(len(vals))
    for kp, f, v in zip(fc.keyframe_points, fr, vals):
      kp.co, kp.interpolation = (f, v), "LINEAR"
    fc.update()

  jump = (0, "")
  for n in loc[0]:
    ARM.pose.bones[n].rotation_mode = "QUATERNION"
    qs = []
    for x in loc:
      q = x[n][0]
      qs.append(-q if qs and qs[-1].dot(q) < 0 else q)
    if n not in IK_SRC:
      for i, (a, b) in enumerate(zip(qs, qs[1:])):
        d = math.degrees(2 * math.acos(min(1.0, abs(a.dot(b)))))
        if d > jump[0]:
          jump = (round(d), f"{n}@{i + 1}")
    for i in range(4):
      write(f'pose.bones["{n}"].rotation_quaternion', i, n, [q[i] for q in qs])
    if n in MOVES:
      for i in range(3):
        write(f'pose.bones["{n}"].location', i, n, [x[n][1][i] for x in loc])
  act.frame_range = (0, f_end)
  act.use_frame_range = True
  inf = [p.info for p in poses]

  def top(fn):
    return max((round(fn(x), 1), i) for i, x in enumerate(inf))

  return poses, {
    "gapR": top(lambda x: x["gap"]["arm_r"]), "gapL": top(lambda x: x["gap"]["arm_l"]),
    "leg": top(lambda x: max(x["gap"]["leg_l"], x["gap"]["leg_r"])),
    "wR": top(lambda x: x["wrist"]["r"]), "wL": top(lambda x: x["wrist"]["l"]),
    "twR": top(lambda x: abs(x["twist_r"])), "twL": top(lambda x: abs(x["twist_l"])),
    "penR": top(lambda x: -x["pen"]["r"][0]), "penL": top(lambda x: -x["pen"]["l"][0]),
    "push": max((round(push[f][s].length, 1), s, f) for f in fr for s in "rl"),
    "knee": top(lambda x: max(x["knee_l"], x["knee_r"])), "jump": jump,
  }


def mace_points(ps, shaft=((-15, 2), (12, 2), (20, 2), (30, 5), (37, 6.5), (44, 6), (50, 1))):
  """Folga mínima da arma (tronco, cabeça, pernas, braço esquerdo) e altura mínima do chão no quadro."""
  gp, ax, _, _ = GRIP["r"]
  Rh = ps.D["hand_r"]
  G, A = ps.P["hand_r"] + Rh @ (gp - POS["hand_r"]), Rh @ ax
  pts = [(G + A * x, r) for x, r in shaft]
  best = (99, "")
  limbs = [(x + s, y + s, r) for s in "lr" for x, y, r in (("thigh_", "calf_", 9), ("calf_", "foot_", 7))]
  limbs += [("upperarm_l", "lowerarm_l", 5), ("lowerarm_l", "hand_l", 4.5)]
  for p, r in pts:
    for n, lo, hi in (("pelvis", 84, 108), ("spine_05", 108, 150), ("head", 150, 300)):
      q = ps.D[n].inverted() @ (p - ps.P[n]) + POS[n]
      if lo <= q.z < hi:
        best = min(best, (round(torso_gap(q)[0] - r, 1), n))
    for a, b, rr in limbs:
      best = min(best, (round(L._seg_dist(p, ps.P[a], ps.P[b]) - rr - r, 1), a))
  return best, round(min(p.z - r for p, r in pts), 1)
