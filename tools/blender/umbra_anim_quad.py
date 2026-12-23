# umbra_anim_quad.py — kit de animações dos quadrúpedes (esqueleto SK_UmbraQuadruped), Blender 5.2 em segundo plano.
#
# O cão, a carcaça e o Grimfang dividem o esqueleto, mas os ângulos de repouso das patas diferem entre os modelos
# (o rig é encaixado na malha) e o UE toca a rotação LOCAL absoluta: um clipe feito no cão afunda o Grimfang.
# Por isso o motor é procedural e gera um conjunto por modelo (A_<Nome>_<Clipe>), resolvendo o IK no próprio rig;
# as amplitudes em cm escalam pela altura da perna. No UE todos ficam no SK_UmbraQuadruped_Skeleton, e a pelvis
# usa translação "Animation" (cada clipe já traz a altura do seu modelo).
#
# Uso (o arquivo do rig não é alterado; o resultado vai para D:/UmbraArt/enemies/_quad_kit/<Nome>/<Nome>_anims.blend):
#   blender.exe -b D:/UmbraArt/enemies/<chave>/<chave>_rig.blend --python tools/blender/umbra_anim_quad.py -- bake [Clipe ...]
#   blender.exe -b D:/UmbraArt/enemies/_quad_kit/<Nome>/<Nome>_anims.blend --python tools/blender/umbra_anim_quad.py -- qa+sheet+export
#   (etapas juntas com "+"; sem clipes = todos; "Trot*" aceita prefixo)
#
# Etapas:
#   bake      grava as actions A_<Nome>_* (30 fps, sem root motion) e salva <Nome>_anims.blend + quad_kit.json
#   qa        relatório por clipe: patas no chão, alcance das pernas, malha abaixo do chão, escorregão
#   sheet     folha de contato (lado e 3/4) em _quad_kit/<Nome>/qa/<Clipe>.png
#   export    _quad_kit/<Nome>/export/A_<Nome>_<Clipe>.fbx (só o esqueleto) + conferência de ida e volta
#   speeds    velocidade de referência de andar/trote do modelo (vai para o anim_states_json do roster)
#
# Convenções (espaço do armature, em cm; o empty pai tem escala 0,01): frente = −Y, esquerda = +X, chão em Z = 0.
#   As amplitudes em cm dos clipes valem para o cão e são multiplicadas por k = perna do modelo / perna do cão.
#   Ângulos no referencial do corpo: X+ = abaixa o focinho (pescoço/cabeça/coluna) ou ergue a cauda; Z+ = vira para
#   a esquerda; Y+ = tomba para a esquerda. Patas: (dx, dy, dz, pitch, curl) em cm/graus a partir da pata em repouso;
#   pitch+ = calcanhar/pulso sobe girando na bola da pata; curl+ = dedos dobram para baixo.
# Guia: docs_main/GUIA_KIT_QUADRUPEDE_UE561.md
import json
import math
import os
import sys

import bpy
import numpy as np
from mathutils import Matrix, Vector

OUT = r"D:/UmbraArt/enemies/_quad_kit"
FPS = 30
M = {"pre": "A_Quad_", "out": OUT, "name": "Quad", "k": 1.0}   # preenchido no main pelo rig aberto
HOUND_LEG_H = 73.3   # altura média de ombro/quadril do cão (cm): referência das amplitudes dos clipes
LEGS = {
  "fl": ("upperarm_l", "lowerarm_l", "hand_l", "finger_l"),
  "fr": ("upperarm_r", "lowerarm_r", "hand_r", "finger_r"),
  "hl": ("thigh_l", "calf_l", "foot_l", "toe_l"),
  "hr": ("thigh_r", "calf_r", "foot_r", "toe_r"),
}
SCAP = {"fl": "scapula_l", "fr": "scapula_r"}
X, Y, Z = Vector((1, 0, 0)), Vector((0, 1, 0)), Vector((0, 0, 1))
REACH = 0.97        # fração máxima de perna esticada aceita na passada
SCAP_K = 0.30       # graus de escápula por cm de pata da frente adiantada/atrasada


def log(*a):
  print("[anim_quad]", *a, flush=True)


# ---------------------------------------------------------------- interpolação

def sm(t):
  t = min(1.0, max(0.0, t))
  return t * t * (3 - 2 * t)


def lerp(a, b, t):
  if isinstance(a, (tuple, list)):
    return tuple(x + (y - x) * t for x, y in zip(a, b))
  return a + (b - a) * t


def tr(f, keys):
  """Trilha por chaves [(quadro, valor)], suavizada entre chaves."""
  if f <= keys[0][0]:
    return keys[0][1]
  for (f0, v0), (f1, v1) in zip(keys, keys[1:]):
    if f <= f1:
      return lerp(v0, v1, sm((f - f0) / (f1 - f0)) if f1 > f0 else 1.0)
  return keys[-1][1]


def K(f, **tracks):
  """Pose a partir de trilhas: valor fixo, lista de chaves ou função f -> valor."""
  p = {}
  for k, v in tracks.items():
    if callable(v):
      p[k] = v(f)
    elif isinstance(v, list):
      p[k] = tr(f, v)
    else:
      p[k] = v
  return p


def rot_about(pt, axis, deg):
  return Matrix.Translation(pt) @ Matrix.Rotation(math.radians(deg), 4, axis) @ Matrix.Translation(-pt)


def align(M, d):
  """Gira M em torno da cabeça para o eixo Y do osso apontar para d."""
  h = M.to_translation()
  q = M.to_3x3().col[1].normalized().rotation_difference(d.normalized())
  return Matrix.Translation(h) @ q.to_matrix().to_4x4() @ Matrix.Translation(-h) @ M


def leg_val(v):
  v = tuple(v) + (0.0,) * (5 - len(v))
  return v[:5]


# ---------------------------------------------------------------- rig

class QRig:
  """Dados de repouso de um armature quadrúpede e o solver de pose (FK + IK das patas)."""

  def __init__(self, arm):
    self.arm = arm
    bones = arm.data.bones
    self.R = {b.name: b.matrix_local.copy() for b in bones}
    self.par = {b.name: (b.parent.name if b.parent else None) for b in bones}
    self.rel = {n: (self.R[p].inverted() @ self.R[n]) if p else self.R[n].copy() for n, p in self.par.items()}
    self.order = []

    def walk(b):
      self.order.append(b.name)
      for c in b.children:
        walk(c)
    for b in bones:
      if b.parent is None:
        walk(b)
    self.head = {n: self.R[n].to_translation() for n in self.R}
    self.tail = {b.name: b.tail_local.copy() for b in bones}
    self.center = (self.head["pelvis"] + self.tail["spine_03"]) / 2
    self.hip = Vector((0, self.head["thigh_l"].y, self.head["thigh_l"].z))
    self.shoulder = Vector((0, self.head["upperarm_l"].y, self.head["upperarm_l"].z))
    self.leg_h = (self.head["upperarm_l"].z + self.head["thigh_l"].z) / 2
    self.k = self.leg_h / HOUND_LEG_H
    self.upper = {c[0]: leg for leg, c in LEGS.items()}
    self.L = {leg: ((self.head[c[1]] - self.head[c[0]]).length, (self.head[c[2]] - self.head[c[1]]).length)
              for leg, c in LEGS.items()}
    self.center_off = {leg: 0.0 for leg in LEGS}   # centro da passada (cm em Y) por pata, preenchido no fit

  # -- solver
  def solve(self, p):
    """Pose -> (matrizes no espaço do armature, info de alcance por pata)."""
    P, info = {}, {}
    k = p.get("_k", self.k)   # _k = 1: valores já em cm do modelo (passada, morte, surgimento)
    loc = Vector(p.get("pel", (0, 0, 0))) * k
    pv = p.get("pv", "center")
    # pivô no repouso; a translação entra depois da rotação (vale também com o corpo tombado na morte)
    pivot = Vector(pv) if isinstance(pv, (tuple, list)) else \
      {"center": self.center, "hip": self.hip, "shoulder": self.shoulder}[pv]
    Rb = Matrix.Identity(4)
    for ax, key in ((Z, "yaw"), (X, "pitch"), (Y, "roll")):
      if p.get(key):
        Rb = Matrix.Rotation(math.radians(p[key]), 4, ax) @ Rb
    body3 = Rb.to_3x3()
    extra = self._extra(p)
    for n in self.order:
      if n in P:
        continue
      par = self.par[n]
      M = (P[par] @ self.rel[n]) if par else self.rel[n].copy()
      if n == "pelvis":
        M = Matrix.Translation(loc) @ Matrix.Translation(pivot) @ Rb @ Matrix.Translation(-pivot) @ M
      if n in SCAP.values():
        leg = "fl" if n.endswith("_l") else "fr"
        lv = p.get(leg)
        if lv is not None and not isinstance(lv, dict):
          dy = leg_val(lv)[1] * k / self.k + self.center_off[leg]
          M = rot_about(M.to_translation(), body3 @ X, SCAP_K * dy) @ M
      for ax, deg in extra.get(n, ()):
        if deg:
          M = rot_about(M.to_translation(), body3 @ ax, deg) @ M
      P[n] = M
      if n in self.upper:
        leg = self.upper[n]
        spec = p.get(leg)
        if isinstance(spec, dict):        # FK (morte): dobras no referencial do corpo, com mistura a partir do IK
          w = spec.get("w", 1.0)
          fk = self._leg_fk(P, leg, spec.get("fk", (0, 0, 0, 0)), body3)
          if w < 1.0:
            ik, info[leg] = self._leg_ik(P, leg, leg_val(spec.get("ik", (0,))), k)
            self._blend(P, leg, ik, fk, w)
          else:
            P.update(fk)
        else:
          ik, info[leg] = self._leg_ik(P, leg, leg_val(spec or (0,)), k)
          P.update(ik)
    return P, info

  def _extra(self, p):
    e = {}

    def add(b, ax, deg):
      e.setdefault(b, []).append((ax, deg))
    for i, b in enumerate(("spine_01", "spine_02", "spine_03")):
      add(b, X, p.get("sp", 0) / 3)
      add(b, Z, p.get("spY", 0) / 3)
      add(b, Y, p.get("spR", 0) / 3)
    for b in ("neck_01", "neck_02"):
      add(b, X, p.get("nk", 0) / 2)
      add(b, Z, p.get("nkY", 0) / 2)
    add("head", X, p.get("hd", 0))
    add("head", Z, p.get("hdY", 0))
    add("head", Y, p.get("hdR", 0))
    add("jaw", X, p.get("jaw", 0))
    amp, ph = p.get("tw", (0, 0))
    ampP, phP = p.get("twp", (0, 0))
    for i in range(5):
      b = f"tail_0{i + 1}"
      add(b, X, p.get("tl", 0) / 5 + ampP * math.sin(phP - i * 0.7))
      add(b, Z, p.get("tlY", 0) / 5 + amp * math.sin(ph - i * 0.7))
    for b, rots in p.get("rot", {}).items():
      for ax, deg in rots:
        add(b, ax, deg)
    return e

  def _leg_ik(self, P0, leg, v, k=1.0):
    c = LEGS[leg]
    dx, dy, dz, pitch, curl = v
    dx, dy, dz = dx * k, dy * k, dz * k
    dy += self.center_off[leg]
    B = self.head[c[3]] + Vector((dx, dy, dz))
    vm = self.head[c[2]] - self.head[c[3]]
    Hm = B + Matrix.Rotation(math.radians(pitch), 3, X) @ vm
    Mu0 = P0[c[0]]
    A = Mu0.to_translation()
    L1, L2 = self.L[leg]
    D = Hm - A
    draw = D.length
    d = min(max(draw, abs(L1 - L2) * 1.05 + 0.1), (L1 + L2) * 0.999)
    u = D.normalized()
    pr = self.head[c[1]] - self.head[c[0]]
    line = (self.head[c[2]] - self.head[c[0]]).normalized()
    pr = pr - line * pr.dot(line)
    pp = pr - u * pr.dot(u)
    pp = pp.normalized() if pp.length > 1e-6 else Vector((0, -1, 0))
    a = (L1 * L1 - L2 * L2 + d * d) / (2 * d)
    h = math.sqrt(max(L1 * L1 - a * a, 0.0))
    Kn = A + u * a + pp * h
    T = A + u * d
    out = {}
    Mu = align(Mu0, Kn - A)
    out[c[0]] = Mu
    Ml = align(Mu @ self.rel[c[1]], T - Kn)
    out[c[1]] = Ml
    Mm = align(Ml @ self.rel[c[2]], B - (Ml @ self.rel[c[2]]).to_translation())
    out[c[2]] = Mm
    Md = Mm @ self.rel[c[3]]
    hd = Md.to_translation()
    Md = Matrix.Translation(hd) @ Matrix.Rotation(math.radians(curl), 4, X) @ self.R[c[3]].to_3x3().to_4x4()
    out[c[3]] = Md
    return out, {"reach": draw / (L1 + L2)}

  def _leg_fk(self, P0, leg, bends, body3):
    c, out = LEGS[leg], {}
    M = P0[c[0]]
    for i, b in enumerate(c):
      if i:
        M = out[c[i - 1]] @ self.rel[b]
      if bends[i]:
        M = rot_about(M.to_translation(), body3 @ X, bends[i]) @ M
      out[b] = M
    return out

  def _blend(self, P, leg, ik, fk, w):
    c = LEGS[leg]
    parent = P[self.par[c[0]]]
    for i, b in enumerate(c):
      pm = parent if i == 0 else ik[c[i - 1]]
      pf = parent if i == 0 else fk[c[i - 1]]
      bi = (pm @ self.rel[b]).inverted() @ ik[b]
      bf = (pf @ self.rel[b]).inverted() @ fk[b]
      q = bi.to_quaternion().slerp(bf.to_quaternion(), w)
      t = bi.to_translation().lerp(bf.to_translation(), w)
      prev = parent if i == 0 else P[c[i - 1]]
      P[b] = prev @ self.rel[b] @ (Matrix.Translation(t) @ q.to_matrix().to_4x4())

  def basis(self, P):
    out = {}
    for n in self.order:
      par = self.par[n]
      ref = (P[par] @ self.rel[n]) if par else self.rel[n]
      out[n] = ref.inverted() @ P[n]
    return out

  # -- passada: maior intervalo de Y da bola da pata em que a perna alcança o chão (pata plantada, pitch 0)
  def fit_stride(self, crouch=0.0):
    res = {}
    for leg in LEGS:
      self.center_off[leg] = 0.0
      ok = []
      for y in range(-70, 71, 1):
        p = {"_k": 1.0, "pel": (0, 0, -crouch), leg: (0, y, 0, 0, 0)}
        _, info = self.solve(p)
        if info[leg]["reach"] <= REACH:
          ok.append(y)
      if not ok:
        raise RuntimeError(f"pata {leg} não alcança o chão")
      res[leg] = (min(ok), max(ok))
    return res


# ---------------------------------------------------------------- clipes

def gait(f, n, rig, g):
  """Locomoção no lugar: na fase de apoio a bola da pata corre para trás em linha reta (sem escorregar)."""
  t = f / n
  p = {"_k": 1.0}   # passada já no tamanho do modelo; as amplitudes abaixo escalam por k
  S = g["S"]
  kk = rig.k
  for leg, ph in g["phase"].items():
    q = (t - ph) % 1.0
    front = leg[0] == "f"
    duty = g["duty"]
    if q < duty:
      s = q / duty
      y, z = -S / 2 + S * s, 0.0
      pitch = g["push"] * sm((s - 0.7) / 0.3)
      curl = 0.0
    else:
      s = (q - duty) / (1 - duty)
      y = S / 2 - S * sm(s)
      z = (g["liftF"] if front else g["liftH"]) * kk * math.sin(math.pi * s) ** 0.9
      fold = g["foldF"] if front else g["foldH"]
      pitch = g["push"] * (1 - sm(s / 0.25)) + fold * math.sin(math.pi * min(1.0, s * 1.15))
      curl = g["curl"] * math.sin(math.pi * s)
    p[leg] = (0.0, y + g["centers"][leg], z, pitch, curl)
  w = 2 * math.pi * t
  k = g["bobK"]
  p["pel"] = (kk * g["sway"] * math.sin(w), 0.0,
              -kk * (g["crouch"] + g["bob"] * math.cos(k * (w - 2 * math.pi * g["bobPh"]))))
  p["roll"] = g["roll"] * math.sin(w)
  p["pitch"] = g["rock"] * math.sin(k * w)
  p["spY"] = g["spY"] * math.sin(w)
  p["sp"] = g["flex"] * math.cos(k * w)
  p["nk"] = g["nk"] + g["nkBob"] * math.cos(k * w + 0.6)
  p["nkY"] = -g["spY"] * 0.6 * math.sin(w)
  p["hd"] = g["hd"] - g["nkBob"] * 0.6 * math.cos(k * w + 0.6)
  p["tl"] = g["tl"]
  p["tw"] = (g["tailW"], w + 0.5)
  p["twp"] = (g["tailW"] * 0.3, k * w)
  p["jaw"] = g.get("jaw", 0.0)
  return p


def gait_cfg(rig, kind):
  """Passada pelo alcance real das pernas do cão; S = menor intervalo entre as 4 patas."""
  if kind == "walk":
    g = dict(n=22, duty=0.56, phase={"hl": 0.0, "fl": 0.25, "hr": 0.5, "fr": 0.75}, liftF=9, liftH=8, foldF=55,
             foldH=28, push=14, curl=18, bob=0.9, bobK=2, bobPh=0.06, sway=0.8, roll=1.6, rock=0.6, spY=5,
             flex=0.8, nk=2, nkBob=1.5, hd=0, tl=6, tailW=9, crouch=1.0, frac=0.9)
  else:   # trote em diagonal, com um pouco de voo
    g = dict(n=14, duty=0.42, phase={"fl": 0.0, "hr": 0.0, "fr": 0.5, "hl": 0.5}, liftF=15, liftH=12, foldF=80,
             foldH=38, push=18, curl=25, bob=2.0, bobK=2, bobPh=0.21, sway=0.0, roll=0.8, rock=1.2, spY=2,
             flex=1.8, nk=6, nkBob=2.5, hd=2, tl=14, tailW=7, crouch=3.0, frac=0.92, jaw=6)
  rng = rig.fit_stride((g["crouch"] + g["bob"]) * rig.k)
  S = min(b - a for a, b in rng.values()) * g["frac"]
  g["S"] = S
  g["centers"] = {leg: (a + b) / 2 for leg, (a, b) in rng.items()}
  g["speed"] = S / (g["duty"] * g["n"] / FPS)       # cm/s em que a pata não escorrega
  return g


def clip_idle(f, n):
  t = f / n
  w = 2 * math.pi * t
  br = math.sin(2 * w)
  return {"pel": (1.2 * math.sin(w), 1.0 * math.sin(w + 1.0), 0.5 * br), "roll": 1.2 * math.sin(w),
          "sp": 1.2 * br, "nk": 3 + 3 * math.sin(w + 0.4), "nkY": 7 * math.sin(w + 0.3), "hdY": 9 * math.sin(w),
          "hd": 2 * math.sin(2 * w + 1), "jaw": 2 + 2.5 * max(0.0, math.sin(6 * w)), "tl": 4,
          "tw": (8, 2 * w), "twp": (2, w)}


def clip_bite(f, n):
  return K(f, pel=[(0, (0, 0, 0)), (6, (0, 6, -3)), (11, (0, -12, -2)), (16, (0, -8, -1)), (24, (0, 0, 0))],
           pitch=[(0, 0), (6, -2), (11, 4), (16, 2), (24, 0)],
           nk=[(0, 0), (6, -12), (11, 14), (16, 8), (24, 0)], hd=[(0, 0), (6, -6), (11, 10), (24, 0)],
           jaw=[(0, 0), (7, 32), (10, 34), (12, 2), (15, 6), (24, 0)], tl=[(0, 0), (6, 15), (11, 5), (24, 0)])


def clip_claw(f, n):
  return K(f, pel=[(0, (0, 0, 0)), (5, (4, 5, -2)), (13, (1, -6, -3)), (20, (0, -2, -1)), (27, (0, 0, 0))],
           roll=[(0, 0), (5, 3), (13, 1), (27, 0)], spY=[(0, 0), (5, 3), (13, -6), (27, 0)],
           fr=[(0, (0, 0, 0, 0, 0)), (5, (0, 10, 16, 60, 20)), (9, (0, -10, 30, 20, -10)),
               (13, (2, -26, 2, 0, 8)), (18, (1, -24, 0, 0, 0)), (22, (0, -12, 9, 35, 0)), (27, (0, 0, 0, 0, 0))],
           nk=[(0, 0), (5, -5), (13, 10), (27, 0)], hd=[(0, 0), (13, 6), (27, 0)],
           jaw=[(0, 0), (9, 18), (13, 10), (27, 0)], tl=[(0, 0), (5, 10), (27, 0)])


def clip_maul(f, n):
  env = sm((f - 13) / 3) * (1 - sm((f - 27) / 4))
  sh = math.sin(2 * math.pi * (f - 13) / 8.5)
  p = K(f, pel=[(0, (0, 0, 0)), (5, (0, 5, -3)), (12, (0, -10, -3)), (30, (0, -4, -2)), (36, (0, 0, 0))],
        pitch=[(0, 0), (5, -2), (12, 4), (30, 2), (36, 0)],
        nk=[(0, 0), (5, -10), (12, 14), (30, 10), (36, 0)], hd=[(0, 0), (5, -5), (12, 8), (36, 0)],
        jaw=[(0, 0), (6, 34), (11, 34), (13, 6), (30, 6), (34, 0)], tl=[(0, 0), (5, 12), (36, 0)])
  p["hdY"] = 22 * sh * env
  p["nkY"] = 12 * math.sin(2 * math.pi * (f - 13) / 8.5 - 0.5) * env
  p["hdR"] = 10 * sh * env
  p["spY"] = -4 * sh * env
  x, y, z = p["pel"]
  p["pel"] = (x + 3 * sh * env, y, z)
  p["tw"] = (6 * env, f * 0.7)
  return p


def clip_pounce(f, n):
  return K(f, pel=[(0, (0, 0, 0)), (9, (0, 8, -12)), (13, (0, -8, 16)), (17, (0, -6, 22)), (22, (0, -4, 6)),
                   (25, (0, 0, -6)), (30, (0, 0, 0))],
           pitch=[(0, 0), (9, 4), (13, -14), (18, -4), (22, 6), (26, 2), (30, 0)],
           fl=[(0, (0, 0, 0, 0, 0)), (9, (0, 0, 0, 10, 0)), (11, (0, -5, 10, 70, 20)), (15, (0, -34, 38, 10, -15)),
               (20, (0, -38, 20, 0, -10)), (24, (0, -14, 0, 0, 0)), (27, (0, -6, 4, 25, 0)), (30, (0, 0, 0, 0, 0))],
           fr=[(0, (0, 0, 0, 0, 0)), (9, (0, 0, 0, 10, 0)), (11, (0, -3, 10, 70, 20)), (15, (0, -32, 38, 10, -15)),
               (20, (0, -36, 20, 0, -10)), (24, (0, -12, 0, 0, 0)), (27, (0, -5, 4, 25, 0)), (30, (0, 0, 0, 0, 0))],
           hl=[(0, (0, 0, 0, 0, 0)), (10, (0, 0, 0, 25, 0)), (13, (0, 18, 6, 45, 0)), (17, (0, 12, 22, 50, 20)),
               (22, (0, -4, 10, 20, 0)), (26, (0, 0, 0, 0, 0))],
           hr=[(0, (0, 0, 0, 0, 0)), (10, (0, 0, 0, 25, 0)), (13, (0, 16, 6, 45, 0)), (17, (0, 10, 22, 50, 20)),
               (22, (0, -3, 10, 20, 0)), (26, (0, 0, 0, 0, 0))],
           nk=[(0, 0), (9, 8), (14, -8), (22, 10), (30, 0)], hd=[(0, 0), (9, 4), (14, -4), (30, 0)],
           jaw=[(0, 0), (13, 26), (20, 30), (23, 4), (30, 0)], tl=[(0, 0), (9, -5), (14, 22), (22, 10), (30, 0)])


def clip_ram(f, n):
  return K(f, pel=[(0, (0, 0, 0)), (7, (0, 8, -6)), (13, (0, -14, -4)), (20, (0, -10, -3)), (30, (0, 0, 0))],
           pitch=[(0, 0), (7, 3), (13, 7), (20, 5), (30, 0)],
           nk=[(0, 0), (7, 18), (13, 24), (22, 14), (30, 0)], hd=[(0, 0), (13, 10), (30, 0)],
           hl=[(0, (0, 0, 0, 0, 0)), (13, (0, 0, 0, 22, 0)), (22, (0, 0, 0, 8, 0)), (30, (0, 0, 0, 0, 0))],
           hr=[(0, (0, 0, 0, 0, 0)), (13, (0, 0, 0, 22, 0)), (22, (0, 0, 0, 8, 0)), (30, (0, 0, 0, 0, 0))],
           tl=[(0, 0), (7, 8), (13, 18), (30, 0)], jaw=[(0, 0), (13, 8), (30, 0)])


def clip_stomp(f, n):
  up = [(0, (0, 0, 0, 0, 0)), (4, (0, 5, 10, 60, 15)), (10, (0, -10, 45, 30, 0)), (14, (0, -12, 46, 25, 0)),
        (17, (0, -14, 0, 0, 10)), (22, (0, -14, 0, 0, 0)), (26, (0, -6, 6, 30, 0)), (30, (0, 0, 0, 0, 0))]
  return K(f, pv="hip", pel=[(0, (0, 0, 0)), (10, (0, 4, -2)), (14, (0, 3, -1)), (17, (0, -6, -8)),
                             (22, (0, -2, -3)), (30, (0, 0, 0))],
           pitch=[(0, 0), (10, -18), (14, -20), (17, 3), (21, 2), (30, 0)], fl=up, fr=up,
           nk=[(0, 0), (10, -14), (17, 16), (30, 0)], hd=[(0, 0), (10, -6), (17, 8), (30, 0)],
           jaw=[(0, 0), (10, 24), (17, 10), (24, 0)], tl=[(0, 0), (10, 15), (17, -5), (30, 0)])


def clip_howl(f, n):
  trem = 2.0 * math.sin(f * 2.1) * sm((f - 10) / 4) * (1 - sm((f - 36) / 4))
  p = K(f, pv="hip", pel=[(0, (0, 0, 0)), (9, (0, 4, -6)), (38, (0, 4, -6)), (45, (0, 0, 0))],
        pitch=[(0, 0), (9, -4), (38, -4), (45, 0)],
        nk=[(0, 0), (9, -34), (38, -36), (45, 0)], hd=[(0, 0), (9, -16), (38, -18), (45, 0)],
        jaw=[(0, 0), (8, 6), (12, 30), (36, 32), (41, 4), (45, 0)], tl=[(0, 0), (9, -10), (38, -10), (45, 0)])
  p["hdR"] = trem
  p["jaw"] += trem * 0.8
  p["tw"] = (3, f * 0.3)
  return p


def clip_breath(f, n):
  trem = 1.6 * math.sin(f * 2.6) * sm((f - 11) / 3) * (1 - sm((f - 29) / 3))
  p = K(f, pel=[(0, (0, 0, 0)), (8, (0, 6, 0)), (12, (0, -6, -3)), (30, (0, -6, -3)), (36, (0, 0, 0))],
        pitch=[(0, 0), (8, -2), (12, 3), (30, 3), (36, 0)],
        nk=[(0, 0), (8, -15), (12, 12), (30, 12), (36, 0)], hd=[(0, 0), (8, -8), (12, 6), (30, 6), (36, 0)],
        jaw=[(0, 0), (8, 10), (12, 36), (30, 36), (34, 4), (36, 0)], tl=[(0, 0), (8, 10), (30, 6), (36, 0)])
  p["hdR"] = trem
  p["nkY"] = trem
  return p


def clip_hit(f, n):
  return K(f, pel=[(0, (0, 0, 0)), (3, (0, 7, -2)), (12, (0, 0, 0))], pitch=[(0, 0), (3, -3), (12, 0)],
           nk=[(0, 0), (3, -10), (12, 0)], hd=[(0, 0), (3, -8), (12, 0)], jaw=[(0, 0), (3, 12), (12, 0)],
           tl=[(0, 0), (3, 10), (12, 0)], spY=[(0, 0), (3, 4), (12, 0)])


DEATH = {"w": 30.0, "dz": 0.0}   # meia-largura do flanco (cm) e ajuste de altura no chão, medidos no bake


def clip_death(f, n):
  w, k = DEATH["w"], M["k"]
  pel = tr(f, [(0, (0, 0, 0)), (6, (0, 4, -6)), (10, (0, 3, -18)), (18, (0, 3, -8)), (22, (0, 3, -9)), (26, (0, 3, -18)),
               (30, (0, 3, -19)), (45, (0, 3, -19))])
  dz = DEATH["dz"] * sm((f - 22) / 4) + DEATH.get("lift", {}).get(str(f), 0.0)   # medido na malha (cm do modelo)
  pel = (pel[0] * k, pel[1] * k, pel[2] * k + dz)
  roll = tr(f, [(0, 0), (10, 0), (24, 88), (28, 84), (45, 85)])
  bl = sm((f - 9) / 9)
  p = {"_k": 1.0, "pel": pel, "roll": roll, "pv": (w, 0.0, 0.0) if roll else "center",
       "nk": tr(f, [(0, 0), (8, 8), (24, 4), (45, 4)]), "nkY": tr(f, [(0, 0), (12, 0), (26, -18), (45, -20)]),
       "hd": tr(f, [(0, 0), (10, 6), (45, 6)]), "hdY": tr(f, [(0, 0), (12, 0), (26, -12), (45, -14)]),
       "jaw": tr(f, [(0, 0), (6, 20), (24, 14), (45, 12)]), "tl": tr(f, [(0, 0), (10, -12), (45, -16)]),
       "tlY": tr(f, [(0, 0), (20, 0), (30, -15), (45, -15)])}
  if bl <= 0:
    return p
  for leg in LEGS:
    fr = leg[0] == "f"
    bends = (8, -30, 18, 10) if fr else (-12, 26, -14, 10)
    p[leg] = {"fk": bends, "w": bl, "ik": (0, 0, 0, 0, 0)}
  return p


def clip_spawn(f, n, rig=None):
  D, k = DEATH.get("spawn_depth", 90.0), M["k"]
  dz = tr(f, [(0, -D), (10, -0.62 * D), (30, 0.0), (36, 2.0), (45, 0.0)])
  p = {"_k": 1.0, "pel": (0, 0, dz), "pv": "hip", "pitch": tr(f, [(0, -6), (10, -15), (24, -10), (32, 0), (45, 0)]),
       "nk": tr(f, [(0, -10), (12, -16), (30, 4), (45, 0)]), "hd": tr(f, [(0, -6), (30, 2), (45, 0)]),
       "jaw": tr(f, [(0, 6), (14, 22), (24, 8), (45, 0)]), "tl": tr(f, [(0, -10), (30, 6), (45, 0)])}
  shake = math.sin((f - 36) * 1.9) * sm((f - 35) / 2) * (1 - sm((f - 43) / 2)) if f > 34 else 0.0
  p["hdR"] = 12 * shake
  p["spR"] = 5 * shake
  front = [(0, (0, -6 * k, -D, 40, 20)), (10, (0, -22 * k, 0, 0, 0)), (31, (0, -22 * k, 0, 0, 0)),
           (35, (0, -10 * k, 7 * k, 35, 0)), (39, (0, 0, 0, 0, 0))]
  for leg in ("fl", "fr"):
    p[leg] = tr(f, front)   # as patas da frente chegam ao chão antes do corpo e puxam
  for leg in ("hl", "hr"):
    p[leg] = (0, 0, min(0.0, dz), 30 * (1 - sm((f - 26) / 6)), 0)
  return p


# nome: (quadros, loop, função, quadros-chave para a folha)
def clips(rig):
  wk, tt = gait_cfg(rig, "walk"), gait_cfg(rig, "trot")
  return {
    "Idle": (72, True, clip_idle),
    "Walk": (wk["n"], True, lambda f, n: gait(f, n, rig, wk)),
    "Trot": (tt["n"], True, lambda f, n: gait(f, n, rig, tt)),
    "Bite": (24, False, clip_bite),
    "Claw": (27, False, clip_claw),
    "Maul": (36, False, clip_maul),
    "Pounce": (30, False, clip_pounce),
    "Ram": (30, False, clip_ram),
    "Stomp": (30, False, clip_stomp),
    "Howl": (45, False, clip_howl),
    "Breath": (36, False, clip_breath),
    "Hit": (12, False, clip_hit),
    "Death": (45, False, clip_death),
    "Spawn": (45, False, clip_spawn),
  }, {"walk": wk, "trot": tt}


# ---------------------------------------------------------------- cena

def find_arm(skip=()):
  return next(o for o in bpy.data.objects if o.type == 'ARMATURE' and o not in skip and not o.name.startswith("REF"))


def find_body(arm):
  return next(o for o in bpy.data.objects if o.type == 'MESH' and o.parent == arm)


def mesh_min_z(body):
  dg = bpy.context.evaluated_depsgraph_get()
  ev = body.evaluated_get(dg)
  me = ev.to_mesh()
  co = np.empty(len(me.vertices) * 3)
  me.vertices.foreach_get("co", co)
  co = co.reshape(-1, 3)
  mw = np.array(ev.matrix_world)
  z = (co @ mw[:3, :3].T + mw[:3, 3])[:, 2]
  ev.to_mesh_clear()
  return float(z.min()) * 100.0


def flank_half_width(body):
  co = np.empty(len(body.data.vertices) * 3)
  body.data.vertices.foreach_get("co", co)
  co = co.reshape(-1, 3)
  mw = np.array(body.matrix_world)
  V = (co @ mw[:3, :3].T + mw[:3, 3]) * 100.0
  hmax = V[:, 2].max()
  torso = V[V[:, 2] > 0.45 * hmax]
  return float(np.percentile(np.abs(torso[:, 0]), 97)), float(hmax)


def key_pose(rig, P, f, prev):
  bas = rig.basis(P)
  for n in rig.order:
    pb = rig.arm.pose.bones[n]
    pb.rotation_mode = 'QUATERNION'
    q = bas[n].to_quaternion()
    if n in prev:
      q.make_compatible(prev[n])
    prev[n] = q
    pb.rotation_quaternion = q
    pb.location = bas[n].to_translation()
    pb.scale = (1, 1, 1)
    pb.keyframe_insert("rotation_quaternion", frame=f, group=n)
    pb.keyframe_insert("location", frame=f, group=n)


def new_action(arm, name):
  old = bpy.data.actions.get(name)
  if old:
    bpy.data.actions.remove(old)
  act = bpy.data.actions.new(name)
  act.use_fake_user = True
  arm.animation_data_create()
  arm.animation_data.action = act
  return act


def set_action(arm, act):
  arm.animation_data_create()
  arm.animation_data.action = act
  ad = arm.animation_data
  if hasattr(ad, "action_slot") and ad.action_slot is None and getattr(ad, "action_suitable_slots", None):
    ad.action_slot = ad.action_suitable_slots[0]


def setup_scene():
  r = bpy.context.scene.render
  r.fps, r.fps_base = FPS, 1.0     # o FBX grava o tempo em segundos


# ---------------------------------------------------------------- etapas

def stage_bake(rig, names):
  arm, body = rig.arm, find_body(rig.arm)
  w, hmax = flank_half_width(body)
  DEATH["w"] = w
  DEATH["spawn_depth"] = hmax * 1.02
  C, gaits = clips(rig)
  if not bpy.data.filepath.endswith("_anims.blend"):
    names = list(C)   # partindo do rig o arquivo de saída é novo: grava todos os clipes
  rep = {}
  for nm in names:
    n, loop, fn = C[nm]
    for attempt in range(3):
      act = new_action(arm, M["pre"] + nm)
      prev = {}
      for f in range(n + 1):
        P, _ = rig.solve(fn(f, n))
        key_pose(rig, P, f, prev)
      if nm != "Death" or attempt == 2:
        break
      if attempt == 0:
        # morte: assenta o corpo no chão pela malha deformada no fim (sem afundar nem flutuar)
        bpy.context.scene.frame_set(n)
        DEATH["dz"] -= mesh_min_z(body)
        continue
      # na rolagem o flanco passa pelo chão: sobe o corpo onde a malha afunda (janela de ±2 quadros, suave)
      sink = {}
      for f in range(8, n + 1):
        bpy.context.scene.frame_set(f)
        sink[f] = max(0.0, -1.0 - mesh_min_z(body))
      lift = {f: max(sink.get(g, 0.0) for g in range(f - 2, f + 3)) for f in sink}
      if not any(v > 0 for v in lift.values()):
        break
      DEATH["lift"] = {str(f): round(v + 0.5, 2) for f, v in lift.items() if v > 0}
    act.frame_range = (0, n)
    rep[nm] = {"quadros": n + 1, "loop": loop}
    log("bake", nm, n + 1, "quadros")
  bpy.context.scene.frame_set(0)
  os.makedirs(M["out"], exist_ok=True)
  bpy.ops.wm.save_as_mainfile(filepath=os.path.join(M["out"], M["name"] + "_anims.blend"), copy=False)
  sp = speeds(rig, gaits)
  with open(os.path.join(M["out"], "quad_kit.json"), "w", encoding="utf-8") as fh:
    json.dump({"clipes": rep, "velocidades": sp, "morte": DEATH}, fh, ensure_ascii=False, indent=2)
  log("speeds", json.dumps(sp, ensure_ascii=False))


def speeds(rig, gaits):
  return {M["name"]: {"walk_speed": round(gaits["walk"]["speed"]), "run_speed": round(gaits["trot"]["speed"]),
                     "leg_h_cm": round(rig.leg_h, 1), "k": round(rig.k, 3),
                     "passada_cm": {n: round(g["S"], 1) for n, g in gaits.items()}}}


def stage_qa(rig, names):
  arm, body = rig.arm, find_body(rig.arm)
  C, _ = clips(rig)
  rep = {}
  for nm in names:
    n, loop, fn = C[nm]
    set_action(arm, bpy.data.actions[M["pre"] + nm])
    reach, ball, mz, slip = 0.0, 1e9, 1e9, 0.0
    prevB = {}
    for f in range(n + 1):
      p = fn(f, n)
      P, info = rig.solve(p)
      for leg, i in info.items():   # só pata apoiada: no ar a perna estica de propósito (o IK limita)
        if P[LEGS[leg][3]].to_translation().z < 1.5:
          reach = max(reach, i["reach"])
      for leg, c in LEGS.items():
        b = P[c[3]].to_translation()
        tip = (P[c[3]] @ Vector((0, (rig.tail[c[3]] - rig.head[c[3]]).length, 0))).z
        ball = min(ball, b.z, tip)
        # escorregão: pata com z ~ 0 nos dois quadros deveria andar só o esperado da passada
        if leg in prevB and b.z < 0.5 and prevB[leg].z < 0.5 and not loop:
          slip = max(slip, (b - prevB[leg]).length)
        prevB[leg] = b
      if f % 2 == 0 or f == n:
        bpy.context.scene.frame_set(f)
        mz = min(mz, mesh_min_z(body))
    skip_ground = nm in ("Spawn",)
    bad = []
    if reach > 1.0 and not skip_ground:
      bad.append(f"alcance={reach:.2f}")
    if not skip_ground and ball < -1.5:
      bad.append(f"pata_abaixo={ball:.1f}cm")
    if not skip_ground and mz < -4.0:
      bad.append(f"malha_abaixo={mz:.1f}cm")
    if slip > 3.0 and not skip_ground:
      bad.append(f"escorrega={slip:.1f}cm/quadro")
    rep[nm] = {"alcance_max": round(reach, 3), "pata_min_cm": round(ball, 1), "malha_min_cm": round(mz, 1),
               "escorregao_cm": round(slip, 2), "ok": not bad}
    log("QA", nm, json.dumps(rep[nm], ensure_ascii=False), "OK" if not bad else "!! " + " ".join(bad))
  bpy.context.scene.frame_set(0)
  os.makedirs(os.path.join(M["out"], "qa"), exist_ok=True)
  with open(os.path.join(M["out"], "qa", "qa_report.json"), "w", encoding="utf-8") as fh:
    json.dump(rep, fh, ensure_ascii=False, indent=2)


VIEWS = {"left": (90, 3), "3q": (-38, 12), "front": (0, 5)}


def _render_scene():
  sc = bpy.context.scene
  sc.render.engine = "BLENDER_WORKBENCH"
  sh = sc.display.shading
  sh.light, sh.color_type, sh.show_cavity, sh.show_shadows = "STUDIO", "MATERIAL", True, True
  sc.world = sc.world or bpy.data.worlds.new("W")
  sc.world.color = (.22, .23, .26)
  cam = bpy.data.objects.get("QA_Cam")
  if not cam:
    cam = bpy.data.objects.new("QA_Cam", bpy.data.cameras.new("QA_Cam"))
    sc.collection.objects.link(cam)
  cam.data.type, sc.camera = "ORTHO", cam
  fl = bpy.data.objects.get("QA_Floor")
  if not fl:
    me = bpy.data.meshes.new("QA_Floor")
    me.from_pydata([(-6, -6, 0), (6, -6, 0), (6, 6, 0), (-6, 6, 0)], [], [(0, 1, 2, 3)])
    fl = bpy.data.objects.new("QA_Floor", me)
    sc.collection.objects.link(fl)
  return sc, cam


def render_sheet(arm, body, act, frames, path, key=(), cell=300):
  sc, cam = _render_scene()
  set_action(arm, act)
  xs = np.empty(len(body.data.vertices) * 3)
  body.data.vertices.foreach_get("co", xs)
  V = (xs.reshape(-1, 3) @ np.array(body.matrix_world)[:3, :3].T + np.array(body.matrix_world)[:3, 3])
  ctr = Vector(((V[:, 0].min() + V[:, 0].max()) / 2, (V[:, 1].min() + V[:, 1].max()) / 2, V[:, 2].max() * 0.5))
  span = max(V[:, 1].max() - V[:, 1].min(), V[:, 2].max() * 1.6) * 1.25
  sc.render.resolution_x, sc.render.resolution_y = int(cell * 1.2), cell
  sc.render.resolution_percentage = 100
  tmp = os.path.join(M["out"], "qa", "_t.png")
  os.makedirs(os.path.dirname(tmp), exist_ok=True)
  rows = []
  for v in ("left", "3q"):
    a, e = [math.radians(x) for x in VIEWS[v]]
    d = Vector((math.sin(a) * math.cos(e), -math.cos(a) * math.cos(e), math.sin(e)))
    cam.location = ctr + d * 8
    cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
    cam.data.ortho_scale = span
    row = []
    for f in frames:
      sc.frame_set(f)
      sc.render.filepath = tmp
      bpy.ops.render.render(write_still=True)
      im = bpy.data.images.load(tmp, check_existing=False)
      px = np.array(im.pixels[:], dtype=np.float32).reshape(im.size[1], im.size[0], 4)
      bpy.data.images.remove(im)
      if f in key:
        px[:6] = (1, .5, 0, 1)
      row.append(px)
    rows.append(np.concatenate(row, 1))
  big = np.concatenate(rows[::-1], 0)
  out = bpy.data.images.new("sheet", big.shape[1], big.shape[0])
  out.pixels[:] = big.ravel()
  out.filepath_raw, out.file_format = path, "PNG"
  out.save()
  bpy.data.images.remove(out)
  return path


HITS = {"Bite": (11,), "Claw": (13,), "Maul": (14, 24), "Stomp": (17,), "Pounce": (13,), "Ram": (13,)}


def sheet_frames(n, count=8):
  return sorted({round(i * n / (count - 1)) for i in range(count)})


def stage_sheet(rig, names):
  arm, body = rig.arm, find_body(rig.arm)
  C, _ = clips(rig)
  for nm in names:
    n = C[nm][0]
    fr = sorted(set(sheet_frames(n)) | set(HITS.get(nm, ())))
    p = render_sheet(arm, body, bpy.data.actions[M["pre"] + nm], fr, os.path.join(M["out"], "qa", f"{nm}.png"),
                     key=HITS.get(nm, ()))
    log("SHEET", nm, p)
  bpy.context.scene.frame_set(0)


def stage_export(rig, names):
  arm = rig.arm
  sc = bpy.context.scene
  d = os.path.join(M["out"], "export")
  os.makedirs(d, exist_ok=True)
  for nm in names:
    act = bpy.data.actions[M["pre"] + nm]
    set_action(arm, act)
    n = int(act.frame_range[1])
    sc.frame_start, sc.frame_end = 0, n
    for o in bpy.context.view_layer.objects:
      o.select_set(False)
    arm.select_set(True)
    bpy.context.view_layer.objects.active = arm
    path = os.path.join(d, M["pre"] + nm + ".fbx")
    bpy.ops.export_scene.fbx(
      filepath=path, use_selection=True, object_types={'ARMATURE'},
      apply_unit_scale=True, apply_scale_options='FBX_SCALE_NONE', global_scale=1.0,
      axis_forward='-Z', axis_up='Y', primary_bone_axis='Y', secondary_bone_axis='X',
      add_leaf_bones=False, use_armature_deform_only=False, armature_nodetype='NULL',
      bake_anim=True, bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False,
      bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True,
      bake_anim_step=1.0, bake_anim_simplify_factor=0.0)
    err = roundtrip(arm, path, n)
    log("EXPORT", nm, n + 1, "quadros", "erro_ida_volta_cm", err, path)


def roundtrip(arm, path, n):
  sc = bpy.context.window.scene if bpy.context.window else bpy.context.scene
  bones = ("pelvis", "head", "hand_l", "foot_r", "tail_05", "jaw")
  ref = {}
  for f in range(0, n + 1, max(1, n // 6)):
    sc.frame_set(f)
    ref[f] = {b: (arm.matrix_world @ arm.pose.bones[b].head).copy() for b in bones}
  bo, ba, bm = set(bpy.data.objects), set(bpy.data.actions), set(bpy.data.armatures)
  bpy.ops.import_scene.fbx(filepath=path, primary_bone_axis='Y', secondary_bone_axis='X')
  arm2 = next((o for o in bpy.data.objects if o not in bo and o.type == 'ARMATURE'), None)
  err = -1.0
  if arm2:
    errs = []
    for shift in (0, 1, -1):
      e = 0.0
      for f in ref:
        sc.frame_set(f + shift)
        e = max(e, max((arm2.matrix_world @ arm2.pose.bones[b].head - ref[f][b]).length for b in bones))
      errs.append(e)
    err = round(min(errs) * 100, 3)
  for o in set(bpy.data.objects) - bo:
    bpy.data.objects.remove(o, do_unlink=True)
  for a in set(bpy.data.actions) - ba:
    bpy.data.actions.remove(a)
  for a in set(bpy.data.armatures) - bm:
    bpy.data.armatures.remove(a)
  sc.frame_set(0)
  return err


def main():
  setup_scene()
  arg = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
  if not arg:
    log("uso: -- bake|qa|sheet|export|speeds [Clipe ...]")
    return
  arm = find_arm()
  arm.animation_data_create()
  name = arm.parent.name[3:] if arm.parent and arm.parent.name.startswith("SK_") else "Quad"
  M.update(pre=f"A_{name}_", out=os.path.join(OUT, name), name=name)
  rig = QRig(arm)
  M["k"] = rig.k
  kit = os.path.join(M["out"], "quad_kit.json")
  if "bake" not in arg[0] and os.path.exists(kit):   # qa/sheet/export: mesmos ajustes medidos no bake
    with open(kit, encoding="utf-8") as fh:
      DEATH.update(json.load(fh).get("morte", {}))
  C, gaits = clips(rig)
  for leg in LEGS:   # o centro da passada vale para todos os clipes (patas paradas ficam no repouso)
    rig.center_off[leg] = 0.0
  names = [n for n in C if len(arg) < 2 or any(n == a or (a.endswith("*") and n.startswith(a[:-1])) for a in arg[1:])]
  for step in arg[0].split("+"):
    if step == "speeds":
      log("speeds", json.dumps(speeds(rig, gaits), ensure_ascii=False))
      continue
    {"bake": stage_bake, "qa": stage_qa, "sheet": stage_sheet, "export": stage_export,
     }[step](rig, names)
    if step in ("qa", "sheet", "export") and bpy.data.filepath.endswith("_anims.blend"):
      bpy.ops.wm.save_mainfile()


if __name__ == "__main__":
  main()
