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
# Opcionais:
#   Lon, Ld = mão esquerda presa ao cabo da arma da direita: peso 0..1 e distância no cabo (cm, < 0 = atrás)
#   kl, kr = chute: peso 0..1, flexão do pé, e (r,f,u) do tornozelo a partir do quadril do repouso
# Posição dos pés: a partir da base padrão STD (bola a 15,8 cm do centro), igual em todos os rigs.
# O cabo é simétrico no próprio eixo: sem Led, os nós dos dedos seguem o antebraço (pulso mais neutro).
import math

import bpy
from mathutils import Matrix, Quaternion, Vector
from mathutils.bvhtree import BVHTree

import umbra_anim_lib as L

ARM = bpy.data.objects["root"]
for _s, _ob in (("r", "WPN_R"), ("l", "WPN_R")):      # raio do cabo: as duas mãos fecham na mesma arma (o Martial é punho)
  if _ob in bpy.data.objects and "WPN_L" not in bpy.data.objects:
    L.H.measure_handle(_s, _ob, None)
if "WPN_L" in bpy.data.objects and "Cestus" not in bpy.data.objects["WPN_L"].data.name:      # duas armas de cabo, uma por mão
  for _s in "rl":
    _ob = "WPN_" + _s.upper()
    L.H.measure_handle(_s, _ob, None, 4 if "Shield" in bpy.data.objects[_ob].data.name else None)
TWO_WEAPONS = "WPN_L" in bpy.data.objects      # arma (ou escudo, cestus) também na esquerda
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
PUSH_MAX = 40.0
STD = (15.78, -13.9)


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


# ---------------------------------------------------------------- energia do corpo
# Referência: ataques de mocap do projeto (MM_Attack_*, WukongManny). ganho = quanto o corpo exagera em torno da guarda;
# escala = a partir de quanto (cm/graus) o exagero diminui; mola = frequência (Hz) e amortecimento (sobra depois do golpe).
BODY = {"hip": (.30, 22.0, 6.5, .72), "hipR": (.55, 50.0, 5.5, .58), "chest": (.60, 45.0, 4.8, .52)}
# mãos: sem exagero, só a mola (o braço passa um pouco do ponto e volta); peso da mola em ARM_W
ARMS = {"R": (0.0, 30.0, 5.0, .55), "L": (0.0, 30.0, 5.0, .55)}
ARM_W = .7
ENERGY = 1.2          # multiplicador geral do ganho
# tranco no impacto: o quadril afunda (cm) e o tronco segue o próprio movimento (fração da velocidade dos 2 quadros antes)
JOLT_HIP, JOLT_CHEST, JOLT_LEN, JOLT_MAX = 2.4, .7, 6.0, 6.0


def _jolt(f, hits):
  """Peso do tranco no quadro f: sobe rápido logo depois do impacto e some em JOLT_LEN quadros."""
  w = 0.0
  for h in hits:
    d = f - h
    if 0 <= d <= JOLT_LEN:
      w = max(w, math.sin(math.pi * min(1.0, d / 1.5) / 2) * (1 - smooth((d - 1.5) / (JOLT_LEN - 1.5))))
  return w
SUB = 4


def _spring(x, hz, z):
  """Sistema de 2ª ordem (resposta imediata, com sobra e acomodação) sobre uma lista de quadros."""
  w = 2 * math.pi * hz
  k1, k2 = z / (math.pi * hz), 1 / (w * w)
  k3 = 1.0 * z / w          # resposta inicial: não atrasa o impacto
  dt = 1 / (30 * SUB)
  y, yd, xp, out = x[0], 0.0, x[0], []
  for i, v in enumerate(x):
    p = x[max(0, i - 1)]
    for s in range(SUB):
      xi = p + (v - p) * (s + 1) / SUB
      xd, xp = (xi - xp) / dt, xi
      y += dt * yd
      yd += dt * (xi + k3 * xd - y - k1 * yd) / max(k2, 1.1 * (dt * dt / 4 + dt * k1 / 2))
    out.append(y)
  return out


def energize(tr, loop=None):
  """Troca hip, hipR e chest pelas versões exageradas e com mola (uma vez por clipe). Ciclos já vêm na amplitude final."""
  if loop or tr.get("_dyn"):
    return
  end = max(k[-1][0] for n, k in tr.items() if not n.startswith("_"))
  end = int(math.ceil(end))
  src, gain = {}, tr.get("_gain", 1.0) * ENERGY
  tracks = dict(BODY)
  if "_w" not in tr:          # clipes mirados no mundo (soco no queixo, mão no chão) ficam com as mãos como escritas
    tracks.update(ARMS)
  for k, (g, sc, hz, z) in tracks.items():
    wk = ARM_W if k in ARMS else 1.0
    raw = [sample(tr[k], f) for f in range(end + 1)]
    src[k] = list(tr[k])
    rows = []
    for c_ in range(3):
      x = [v[c_] for v in raw]
      a, b = x[0], x[-1]
      if abs(b - a) > 200:          # giro completo (360) fica como foi escrito
        rows.append(x)
        continue
      for f in range(end + 1):
        m = a + (b - a) * smooth(f / end)
        d = x[f] - m
        x[f] = m + d * (1 + g * gain * math.exp(-abs(d) / sc))
      y = _spring(x, hz, z)
      y = [p + (q - p) * min(1.0, gain) * wk for p, q in zip(x, y)]
      for f in range(end + 1):      # sai exatamente na guarda
        w = smooth((f - (end - 6)) / 6)
        y[f] = y[f] * (1 - w) + x[f] * w
      rows.append(y)
    tr[k] = [(f, (rows[0][f], rows[1][f], rows[2][f])) for f in range(end + 1)]
  hits = [h for h in tr.get("_hits", ()) if 2 <= h < end - 3]
  if hits and min(1.0, gain) > 0:       # tranco do impacto (some junto com o ganho quando o clipe precisa de menos)
    k_ = min(1.0, gain)
    ch = {f: v for f, v in tr["chest"]}
    hp = {f: v for f, v in tr["hip"]}
    for h in hits:
      vel = tuple((a - b) * JOLT_CHEST for a, b in zip(ch[h], ch[max(0, h - 2)]))
      m = math.sqrt(sum(x * x for x in vel))
      if m > JOLT_MAX:          # golpe que vem de muito longe não dobra o tronco além do tranco
        vel = tuple(x * JOLT_MAX / m for x in vel)
      for f in range(h, min(end, int(h + JOLT_LEN) + 1)):
        w = _jolt(f, [h]) * k_
        ch[f] = tuple(a + b * w for a, b in zip(ch[f], vel))
        hp[f] = (hp[f][0], hp[f][1], hp[f][2] - JOLT_HIP * w)
    tr["chest"] = sorted(ch.items())
    tr["hip"] = sorted(hp.items())
  tr["_dyn"] = src


def regain(tr, gain):
  """Volta as trilhas ao que foi escrito e troca o exagero do clipe."""
  for k, v in (tr.pop("_dyn", None) or {}).items():
    tr[k] = v
  tr.pop("_phi", None)
  tr["_gain"] = gain


HOLD, CATCH = 2, 3       # quadros de pausa depois do impacto e quadros para recuperar o tempo


def whip(f, hits, end):
  """Tempo da pose no quadro f: segura a preparação, acelera até cada impacto (que cai no mesmo quadro), segura o golpe
  HOLD quadros e recupera o tempo nos CATCH seguintes."""
  hs = sorted(hits)
  for i, h in enumerate(hs):
    nxt = hs[i + 1] if i + 1 < len(hs) else end
    if h < f < h + HOLD + CATCH and h + HOLD + CATCH < min(nxt - 3, end):
      if f <= h + HOLD:
        return h + (f - h) * .2
      a = h + HOLD * .2
      return a + (f - h - HOLD) * (h + HOLD + CATCH - a) / CATCH
  prev = 0
  for h in hits:
    a = max(prev, h - 4.5)
    if a < f < h:
      s = (f - a) / (h - a)
      return a + (h - a) * (.45 * s + .55 * s ** 2.6)
    prev = h
  return f


# ---------------------------------------------------------------- pegadas
def _grips():
  """Por mão: ponto da pegada, eixo do cabo, referencial (inverso) e direção dos nós dos dedos, do próprio rig."""
  out = {}
  for s in "rl":
    F = L._hand_frame(s)
    fd = (POS["middle_01_" + s] - POS["middle_metacarpal_" + s]).normalized()
    out[s] = (L._grip_point(s), F.col[0].copy(), F.inverted(), fd)
  return out


GRIP = _grips()


def object_rest(ob):
  """Matriz (cm, armature em repouso) de um objeto preso a um osso."""
  o = bpy.data.objects[ob]
  b = ARM.data.bones[o.parent_bone]
  return b.matrix_local @ Matrix.Translation((0, b.length, 0)) @ o.matrix_parent_inverse @ o.matrix_basis


def weapon_back(ob="WPN_BACK"):
  """Pegada e eixo da arma guardada, em (r,f,u) do peito em repouso."""
  M = object_rest(ob)
  t, a = M.translation, M.col[0].to_3d().normalized()
  return (-t.x, -t.y, t.z), (-a.x, -a.y, a.z)


def finger_rot(side, fist, idx, free=0.0):
  key = (side, round(fist, 2), round(idx, 2), round(free, 2))
  if key not in FINGER_Q:
    d = L.fist(side, max(0.0, fist), max(0.0, min(1.0, free)))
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
    cloth = {i for i, m in enumerate(o.data.materials) if m and m.name.startswith("Cloth")}      # capa solta não empurra o braço
    skip = {i for f in o.data.polygons if f.material_index in cloth for i in f.vertices}
    for v in o.data.vertices:
      p = inv @ o.matrix_world @ v.co
      if v.index in skip or p.z < 84 or sum(e.weight for e in v.groups if g[e.group] in ok) < .7:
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


def _calm(y):
  """Giro que a cabeça compensa: cresce até 80 graus e volta a zero em 180 (giros completos não travam o pescoço)."""
  y = (y + 180) % 360 - 180
  return y if abs(y) <= 80 else math.copysign(80 * (180 - abs(y)) / 100, y)


def _leg(ps, s, foot_key, kn, info, kick=None):
  r_, f_, u_, heel, yaw = foot_key
  up, lo, ft, bl = "thigh_" + s, "calf_" + s, "foot_" + s, "ball_" + s
  Y = Matrix.Rotation(math.radians(yaw), 3, "Z")
  sg = -1 if s == "l" else 1
  ball = Vector((-sg * STD[0], STD[1], POS[bl].z)) + c((r_, f_, u_))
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
  w = kick[0] if kick else 0.0
  if w > 0:
    foot = foot.lerp(POS[up] + c(kick[2:]), w)
  pole = (Y @ Vector((0, -1, 0))) * .8 + DH @ Vector((0, -.5, 0)) + c((sg * .06, 0, 0)) + c(kn) / 60
  E, T, gap = two_bone(S, foot, a, b, pole, .995)
  # Plano de dobra da pose de referência. Em rig quase reto (A-pose, joelho ~178°) o cruzamento
  # coxa×canela vira ruído e aponta para os lados (±Y): a coxa girava ~90° no próprio eixo e a
  # patela ia para o lado (perna "torta" na Barbarian). Usa o eixo da perna × frente quando o joelho
  # de referência não tem dobra para a frente que se confie.
  n0 = (POS[lo] - POS[up]).cross(POS[ft] - POS[lo])
  if n0.length < 1e-6 or abs(n0.normalized().x) < .9:
    n0 = (POS[ft] - POS[up]).cross(Vector((0, -1, 0)))
  if n0.x < 0:
    n0 = -n0
  n = (E - S).cross(T - E)
  ps.setD(up, frame(E - S, n) @ frame(POS[lo] - POS[up], n0).inverted())
  ps.setD(lo, frame(T - E, n) @ frame(POS[ft] - POS[lo], n0).inverted())
  if w > 0:               # no chute o pé acompanha a canela
    Dk = (ps.D[lo] @ Matrix.Rotation(math.radians(kick[1]), 3, "X")).to_quaternion()
    Df = Db = Df.to_quaternion().slerp(Dk, w).to_matrix()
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
  on = g("Lon")[0] if s == "l" and "Lon" in tr else 0.0
  if on > 0:              # segunda mão no cabo: o eixo e o ponto vêm da mão direita já resolvida
    Gr, axr = info["shaft"]
    G, ax = G.lerp(Gr + axr * g("Ld")[0], on), (ax * (1 - on) + axr * on).normalized()
  wlim = (WRIST + math.radians(22) * on) * (1 - .4 * info["free"][s])      # mão livre: pulso mais alinhado ao antebraço
  cl_n, up_n, lo_n, ha_n = ("clavicle_" + s, "upperarm_" + s, "lowerarm_" + s, "hand_" + s)
  # clavícula acompanha a altura e o alcance da mão
  rel = DC.inverted() @ (G - (PC + DC @ (POS[up_n] - POS["spine_05"])))
  rise = smooth((rel.z + 12) / 66) * 27 - smooth(-(rel.z + 35) / 40) * 4
  cross = smooth((-sg * -rel.x - 4) / 34)      # mão passando para o outro lado do corpo puxa o ombro junto
  fwd = smooth((-rel.y - 6) / 48) * 24 + cross * 7 - smooth((rel.y + 4) / 32) * 20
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
    if pr.length < .6:    # cabo quase alinhado ao antebraço: inclina para cima em vez de virar a mão
      uz = DC @ Vector((0, 0, 1))
      pr = pr + (uz - uz.project(fa)) * (.6 - pr.length)
    if abs(si) > math.sin(wlim) and pr.length > .02:
      ax = pr.normalized() * math.cos(wlim) + fa * math.copysign(math.sin(wlim), si)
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
  info["pull_" + s] = (S - G).normalized() * max(0, gap)
  info["shaft" if s == "r" else "shaft_l"] = (Tc + Rh @ (gp - POS[ha_n]), ax)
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


def solve(tr, f, push=None, loop=None, t=None):
  energize(tr, loop)
  t = f if t is None else t

  def g(k, lag=0.0):
    return sample(tr[k], t - lag, loop)

  ps = Pose()
  info = ps.info = {"gap": {}, "wrist": {}, "pen": {}}
  ps.D["pelvis"], ps.P["pelvis"] = eul(g("hipR")), POS["pelvis"] + c(g("hip"))
  for i, (n, w) in enumerate(zip(SPINE, SPINE_W)):
    ps.fk(n, eul([x * w for x in g("chest", .5 * i)]))
  # cabeça: estabiliza o olhar para a frente e soma a trilha "look"
  lk, hr, ch = g("look", 1.0), g("hipR", .8), g("chest", 1.6)
  fx, sd, yw = [hr[i] + ch[i] for i in range(3)]
  yw = _calm(yw)
  nk = (-.72 * fx + lk[0], -.6 * sd + lk[1], -.85 * yw + lk[2])
  for n, w in (("neck_01", .3), ("neck_02", .25), ("head", .45)):
    ps.fk(n, eul([x * w for x in nk]))
  _leg(ps, "l", g("fl"), g("knL"), info, g("kl") if "kl" in tr else None)
  _leg(ps, "r", g("fr"), g("knR"), info, g("kr") if "kr" in tr else None)
  q = {}
  # mão livre (nada na mão): curva própria dos dedos. freeR/freeL vêm do Rig (arma visível ou não); sem trilha,
  # a esquerda de arma única fica livre quando sai do cabo (Lon = 0)
  fR = g("freeR")[0] if "freeR" in tr else 0.0
  if "freeL" in tr:
    fL = g("freeL")[0]
  elif TWO_WEAPONS:
    fL = fR
  else:
    on = (sum(g("Lon", d)[0] for d in (-1.5, -.75, 0, .75, 1.5)) / 5) if "Lon" in tr else 0.0      # troca em ~3 quadros
    fL = max(fR, 1.0 - on)
  info["free"] = {"r": fR, "l": fL}
  for s in "rl":
    _arm(ps, s, tr, g, f, push, info)
    q.update(finger_rot(s, g("fist" + s.upper())[0], g("idxL")[0] if s == "l" else 0, fR if s == "r" else fL))
  for n in BONES:
    if n not in ps.D and n not in IK_SRC and PARENT[n]:
      ps.fk(n, q.get(n))
  for ik, src in L.IK_MAP:
    ps.D[ik], ps.P[ik] = ps.D[src].copy(), ps.P[src] + ps.D[src] @ (POS[ik] - POS[src])
  info["low"] = {}
  for h, pts in WPN.items():       # ponto mais baixo de cada arma (para não cravar no chão além do permitido)
    R_, P_, P0 = ps.D["hand_" + h], ps.P["hand_" + h], POS["hand_" + h]
    info["low"][h] = min((P_ + R_ @ (q0 - P0)).z for q0, _ in pts)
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


def _clear_push(tr, fr, f_end, loop, tm):
  """Afasta as mãos do tronco onde faltar folga, suavizando no tempo."""
  lp = f_end if loop else None
  allow = tr.get("_solo", 3) - 1.0
  push = {f: {"r": Vector(), "l": Vector()} for f in fr}
  two = "Lon" in tr
  for _ in range(14 if two else 5):
    need = {}
    for f in fr:
      inf = solve(tr, f, push[f], lp, tm[f]).info
      need[f] = {s: (inf["pen"][s][1] if inf["pen"][s][0] < 0 else Vector()) for s in "rl"}
      for h, z in inf.get("low", {}).items():      # arma abaixo do chão permitido: a mão sobe
        if z < -allow:
          need[f][h] = need[f][h] + Vector((0, 0, -allow - z))
      if two:             # com as duas mãos no cabo, tudo vira deslocamento da arma
        on = sample(tr["Lon"], tm[f], lp)[0]
        need[f]["r"] = need[f]["r"] + need[f]["l"] * on + (inf["pull_l"] + inf["pull_r"]) * .8 * on
        need[f]["l"] = need[f]["l"] * (1 - on)
    if all(need[f][s].length < .15 for f in fr for s in "rl"):
      break
    for s in "rl":
      raw = [need[f][s] for f in fr]
      for i, f in enumerate(fr):
        best = Vector()
        for d in range(-4, 5):
          j = (i + d) % f_end if loop else i + d
          if 0 <= j < len(raw):
            v = raw[j] * math.exp(-(d / 2.2) ** 2)
            if v.length > best.length:
              best = v
        v = push[f][s] + best * (.7 if two else 1.05)
        push[f][s] = v if v.length < PUSH_MAX else v.normalized() * PUSH_MAX
  return push


def _despike(loc, hits, lim=62):
  """Braço ou mão que gira demais num quadro só: espalha o giro pelos quadros vizinhos (fora dos impactos)."""
  n = len(loc)
  for b in [x + s for s in ("_l", "_r") for x in ("hand", "lowerarm", "upperarm")]:
    q = []
    for x in loc:
      v = x[b][0].copy()
      q.append(-v if q and q[-1].dot(v) < 0 else v)
    for _ in range(10):
      bad = [i for i in range(n - 1) if math.degrees(2 * math.acos(min(1, abs(q[i].dot(q[i + 1]))))) > lim]
      if not bad:
        break
      new = list(q)
      for j in {k for i in bad for k in (i - 1, i, i + 1, i + 2)}:
        if 0 < j < n - 1 and j not in hits:
          m = q[j - 1] * .25 + q[j] * .5 + q[j + 1] * .25
          new[j] = m.normalized()
      q = new
    for x, v in zip(loc, q):
      x[b] = (v, x[b][1])


def bake(name, tr, f_end, loop=False, hits=()):
  """Resolve todos os quadros, grava as F-curves e devolve (poses, QA)."""
  free_bones()
  fr = list(range(f_end + 1))
  tm = {f: f if loop else whip(f, hits, f_end) for f in fr}
  push = _clear_push(tr, fr, f_end, loop, tm)
  poses = [solve(tr, f, push[f], f_end if loop else None, tm[f]) for f in fr]
  loc = [local_pose(p) for p in poses]
  if not loop:
    _despike(loc, hits)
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


WPN, WPN_T = {}, {}


def load_weapon(hand, ob):
  """Amostra de vértices da arma (espaço de repouso) para medir folga e chão."""
  M, vs = object_rest(ob), [v.co for v in bpy.data.objects[ob].data.vertices]
  lo, hi = [min(v[i] for v in vs) for i in range(3)], [max(v[i] for v in vs) for i in range(3)]
  cell, pick = max(hi[i] - lo[i] for i in range(3)) / 26, {}
  for v in vs:
    pick.setdefault(tuple(int((v[i] - lo[i]) / cell) for i in range(3)), v)
  WPN[hand] = [(M @ v, abs(v.x)) for v in pick.values()]


def shield_check(ps):
  """Quanto da lâmina da direita (cm) atravessa o escudo da esquerda neste quadro (0 = não cruza)."""
  o = bpy.data.objects.get("WPN_L")
  if not o or "Shield" not in o.data.name:
    return 0.0
  if "shield" not in WPN_T:
    vs = [v.co for v in bpy.data.objects["WPN_R"].data.vertices]
    WPN_T["shield"] = (BVHTree.FromPolygons([v.co for v in o.data.vertices], [p.vertices for p in o.data.polygons]), max(v.x for v in vs))
  tree, tip = WPN_T["shield"]
  mr, ml = object_rest("WPN_R"), object_rest("WPN_L")

  def world(h, M, p):
    return ps.P["hand_" + h] + ps.D["hand_" + h] @ (M @ p - POS["hand_" + h])
  Rl, back = ps.D["hand_l"].inverted(), ml.inverted()
  a, b = [back @ (Rl @ (world("r", mr, Vector((x, 0, 0))) - ps.P["hand_l"]) + POS["hand_l"]) for x in (9, tip)]
  hit = tree.ray_cast(a, (b - a).normalized(), (b - a).length)
  return round((b - a).length - hit[3], 1) if hit[0] else 0.0


def weapon_check(ps, two=False):
  """(folga mínima da arma ao corpo, osso) e altura mínima dela no quadro."""
  best, low = (99, ""), 99
  for h, pts in WPN.items():
    o = "l" if h == "r" else "r"
    limbs = [(x + s, y + s, r) for s in "lr" for x, y, r in (("thigh_", "calf_", 8), ("calf_", "foot_", 6))]
    if not two:
      limbs += [("upperarm_" + o, "lowerarm_" + o, 5), ("lowerarm_" + o, "hand_" + o, 4.5)]
    R, P, P0 = ps.D["hand_" + h], ps.P["hand_" + h], POS["hand_" + h]
    for q0, d0 in pts:
      p = P + R @ (q0 - P0)
      low = min(low, p.z)
      if d0 < 9:
        continue
      for n, lo, hi in (("pelvis", 84, 108), ("spine_05", 108, 150), ("head", 150, 300)):
        q = ps.D[n].inverted() @ (p - ps.P[n]) + POS[n]
        if lo <= q.z < hi:
          best = min(best, (round(torso_gap(q)[0], 1), n))
      for a, b, rr in limbs:
        best = min(best, (round(L._seg_dist(p, ps.P[a], ps.P[b]) - rr, 1), a))
  return best, round(low, 1)
