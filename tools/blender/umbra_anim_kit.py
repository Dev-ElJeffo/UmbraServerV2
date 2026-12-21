# umbra_anim_kit.py — parte comum dos geradores de animação por classe
#
# Cada classe tem um arquivo umbra_anim_<classe>.py com a guarda (G), as trilhas dos clipes e a configuração;
# daqui vêm: montagem de clipe, locomoção em 4 direções, gravação com QA, folhas de contato e exportação.
# Motor e significado das trilhas: umbra_anim_solver.py. Roteiro: docs_main/ANIMACOES_SKILLS_POR_CLASSE.md.
import math
import os
import sys

import bpy
from mathutils import Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import umbra_anim_lib as L  # noqa: E402
import umbra_anim_solver as S  # noqa: E402

OPT = {"Lon": (0,), "Ld": (-23,), "kl": (0, 0, 0, 0, 0), "kr": (0, 0, 0, 0, 0)}


def add(a, b):
  return tuple(x + y for x, y in zip(a, b))


def si(f, n, k=1, ph=0.0):
  return math.sin(2 * math.pi * k * f / n + ph)


def tup(v):
  return tuple(v) if isinstance(v, (tuple, list)) else (v,)


class Kit:
  """Guarda de uma classe e os montadores de clipe que partem dela."""

  def __init__(self, G):
    self.G = G

  def clip(self, end, start=None, stop=None, **tr):
    """Completa as trilhas com a guarda (ou start/stop) no primeiro e no último quadro."""
    a, b, out = start or self.G, stop or self.G, {}
    if "gain" in tr:          # quanto o corpo exagera neste clipe (1 = padrão do motor)
      out["_gain"] = tr.pop("gain")
    if "solo" in tr:          # golpe no chão de propósito: quanto (cm) a arma pode entrar no solo
      out["_solo"] = tr.pop("solo")
    if "floor" in tr:         # menor fração do ganho que o QA pode usar (contato pequeno não zera a dinâmica)
      out["_floor"] = tr.pop("floor")
    for k in set(self.G) | set(tr):
      ks = sorted(((f, tup(v)) for f, v in tr.get(k, [])), key=lambda x: x[0])
      if not ks or ks[0][0] > 0:
        ks.insert(0, (0, tup(a.get(k, OPT.get(k)))))
      if ks[-1][0] < end:
        ks.append((end, tup(b.get(k, OPT.get(k)))))
      out[k] = ks
    return out

  def func(self, end, fn, live=1.0):
    """Clipe por função: fn(f) devolve só o que muda em relação à guarda. live amplia a vida do ciclo em torno da média."""
    vals = [fn(f) for f in range(end + 1)]
    if live != 1.0:
      for k in set(vals[0]) & {"hip", "hipR", "chest", "look", "R", "L"}:
        m = [sum(v[k][i] for v in vals[:-1]) / end for i in range(3)]
        for v in vals:
          v[k] = tuple(a + (b - a) * live for a, b in zip(m, v[k]))
    keys = set(self.G) | set(vals[0])
    return {k: [(f, tup(v.get(k, self.G.get(k, OPT.get(k))))) for f, v in enumerate(vals)] for k in keys}

  def amp(self, tr, hip=1.0, hipR=1.0, chest=1.0, base=None):
    """Amplia o movimento do corpo em torno da guarda, sem mexer nas mãos, nos pés nem nos tempos."""
    b = base or self.G
    for k, g in (("hip", hip), ("hipR", hipR), ("chest", chest)):
      tr[k] = [(f, tuple(y + (x - y) * g for x, y in zip(v, b[k]))) for f, v in tr[k]]
    return tr

  def spin(self, end, keys, lift=3.0, ctr=(0, 0)):
    """Pés e quadril num giro do corpo inteiro: keys = [(frame, graus a mais)]; termina em 360. ctr = eixo (r, f)."""
    out = {"hipR": [], "fl": [], "fr": []}
    ang = [(a, (b,)) for a, b in keys]
    for f in range(keys[0][0], end + 1):
      d = S.sample(ang, f)[0]
      a = math.radians(d)
      out["hipR"].append((f, d))
      mv = min(1.0, abs(S.sample(ang, f + .5)[0] - S.sample(ang, f - .5)[0]) / 14)
      for k, sg in (("fl", -1), ("fr", 1)):
        r, q, _, h, y = self.G[k]
        x, z = sg * S.STD[0] + r - ctr[0], q - S.STD[1] - ctr[1]
        nx, nz = x * math.cos(a) - z * math.sin(a) + ctr[0], x * math.sin(a) + z * math.cos(a) + ctr[1]
        up = lift * mv * max(0, math.sin(a * 1.5 + (0 if k == "fl" else math.pi)))
        out[k].append((f, (nx - sg * S.STD[0], nz + S.STD[1], up, h * (1 - mv) + 16 * mv, y + d)))
    return out

  def spun(self, end, keys, hipR, lift=3.0, ctr=(0, 0), **tr):
    """Clipe com giro completo: soma o giro às trilhas de quadril e gira os pés em volta do eixo."""
    t = self.clip(end, hipR=hipR, **tr)
    sp = self.spin(end, keys, lift, ctr)
    yaw = dict(sp["hipR"])
    t["hipR"] = [(f, add(S.sample(t["hipR"], f), (0, 0, yaw.get(f, 0)))) for f in range(end + 1)]
    for k in ("fl", "fr"):
      t[k] = [(f, self.G[k]) for f in range(keys[0][0])] + sp[k]
    return t

  def world(self, t, **tr):
    """Alvos de mão dados no espaço do personagem (não do peito): converte com a pose do tronco no quadro e junta às trilhas.

    R, L = posição, ou ("c", r, f, u) = a partir da base do pescoço (guarda no queixo); Rup, Lup, Red, Led = direção. Servem para mirar socos e encostar a mão no chão."""
    for k, keys in tr.items():
      new = {}
      for f, v in keys:
        ps = S.solve(t, f)
        D, P = ps.D["spine_05"].inverted(), ps.P["spine_05"]
        if len(k) == 1:
          w = ps.P["neck_01"] + S.c(v[1:]) if v[0] == "c" else S.c(v)
          p = D @ (w - P) + S.POS["spine_05"]
        else:
          p = D @ S.c(v)
        new[f] = (-p.x, -p.y, p.z)
      a, b = min(new), max(new)
      t[k] = sorted([x for x in t[k] if x[0] not in new and (not a <= x[0] <= b or x[0] in (0, t[k][-1][0]))] + list(new.items()), key=lambda x: x[0])
    t.pop("_phi", None)
    t["_w"] = True
    return t


# ---------------------------------------------------------------- locomoção (in place; pé esquerdo no chão no f0)
DIRS = {"F": (0, 1), "B": (0, -1), "L": (-1, 0), "R": (1, 0)}
STYLE = dict(track_w=8.5, track_r=6, lift=1.0, bob=1.0, lean_w=5, lean_r=15, sway=2.8, tw_w=10, tw_r=15, drop=0.0, drop_c=2.5,
             width_c=2.0, arm=1.0, toe=5, roll=4.5)


def _foot(p, run, d, n, speed, lift):
  """Deslocamento na direção do passo, altura e calcanhar do pé na fase p (0 = contato)."""
  st = {"F": .30, "B": .30}.get(d, .27) if run else {"F": .58, "B": .56}.get(d, .52)
  A, bias = speed * st * n / 30, ({"F": -2, "B": -5} if run else {"F": 4, "B": -3}).get(d, 0)
  fwd, back = d == "F", d == "B"
  top, toe = (62, -6) if run else (48, -17)      # calcanhar na saída e ponta erguida no contato
  if back:
    top, toe = (4, 26 if run else 20)
  elif not fwd:
    top, toe = (34 if run else 26, 8)
  if p < st:
    q = p / st
    return A * (.5 - q) + bias, 0.0, toe * (1 - S.smooth(q / .22)) + top * S.smooth((q - .5) / .5)
  q = (p - st) / (1 - st)
  T = (1 - st) * n / 30
  a, b, m = -A / 2, A / 2, -speed * T * .35
  x = (2 * q**3 - 3 * q**2 + 1) * a + (q**3 - 2 * q**2 + q) * m + (3 * q**2 - 2 * q**3) * b + (q**3 - q**2) * m
  u = (24 if run and fwd else 13 if run else 7) * lift * math.sin(math.pi * q) ** 1.2
  return x + bias, u, top * (1 - S.smooth(q / .65)) + toe * S.smooth((q - .45) / .55)


def loco(f, n, run, d, combat, carry, style=None):
  """Um quadro de andar/correr. carry(c1, s1, w, run, k, combat) devolve mãos e arma."""
  st = {**STYLE, **(style or {})}
  speed, p = (500 if run else 180), f / n
  dx, dy = DIRS[d]
  w = 2 * math.pi * p
  strafe = {"L": 1, "R": -1}.get(d, 0)
  yaw = strafe * (42 if run else 36)
  ya = math.radians(yaw)
  b = (st["track_r"] if run else st["track_w"]) + (st["width_c"] if combat else 0)
  out = {}
  for s, ph, sg in (("fl", 0.0, -1), ("fr", .5, 1)):
    x, u, heel = _foot((p + ph) % 1, run, d, n, speed, st["lift"])
    r0, f0 = sg * b * math.cos(ya), sg * b * math.sin(ya)
    out[s] = (r0 - sg * S.STD[0] + dx * x, f0 + S.STD[1] + dy * x, u, heel, yaw * .85 + sg * (2 if run else 0) - sg * st["toe"] * (0 if run else .4))
  c1, s1 = math.cos(w), math.sin(w)
  if run:
    bob = -6 - 4.6 * st["bob"] * math.cos(2 * (w - 2 * math.pi * .16))
    flex, sway, tw = (st["lean_r"] - 4 if d == "B" else st["lean_r"] + (2 if combat else 0)), st["sway"] * .7, st["tw_r"]
  else:
    bob = -4.8 - 2.1 * st["bob"] * math.cos(2 * (w - .5))
    flex, sway, tw = (st["lean_w"] + 1 if d == "B" else st["lean_w"] + (6 if combat else 0)), st["sway"], st["tw_w"]
  if run and strafe:
    bob -= 3.5          # passada lateral larga: quadril mais baixo, para a perna alcançar
  bob -= st["drop"] + (st["drop_c"] if combat else 0)
  back = -1 if d == "B" else 1
  half = .5 if strafe else 1
  sw = math.cos(w - 2 * math.pi * .28)
  out["hip"] = (-sway * sw, (2 if run and d == "F" else 0), bob)
  out["hipR"] = (3 + (4 if run and d == "F" else 0), st["roll"] * sw + strafe * 2, yaw - back * tw * c1 * half)
  out["chest"] = (flex + (3.2 if run else 2.0) * math.cos(2 * w - .5), -st["roll"] * 1.15 * sw + strafe * (4 if run else 2), -yaw * .92 + back * tw * 1.75 * c1 * half)
  out["look"] = (-1.2 * math.cos(2 * w), 0, 0)
  out.update(carry(c1, s1, w, run, back * (.45 if strafe else 1) * st["arm"], combat))
  return out


def swing(c1, s1, w, run, k, combat):
  """Braços livres (arma guardada): pêndulo ao andar, cotovelo dobrado e amplo ao correr."""
  o = dict(Rb=(.15,), Lb=(.15,), fistL=(.38,), fistR=(.38,), Lpole=(0, -4, 0), Rpole=(0, -4, 0), Led=(0, 1, 0), Lew=(0,),
           Lon=(0,), Ld=(-23,))
  if run:
    fr, fl = k * c1, -k * c1                       # à frente sobe até o peito; atrás fica na altura do quadril, dobrado
    o.update(R=(27 - 8 * fr, 10 + 27 * fr, 108 + (20 if fr > 0 else 7) * fr), L=(-27 + 8 * fl, 10 + 27 * fl, 108 + (20 if fl > 0 else 7) * fl),
             Rup=(-.15, .58 - .36 * k * c1, .62 + .36 * k * c1), Lup=(.15, .58 + .36 * k * c1, .62 - .36 * k * c1),
             fistL=(.7,), fistR=(.7,))
  else:
    cr, cl = max(0, k * c1), max(0, -k * c1)       # o braço que vai à frente dobra e cruza um pouco
    o.update(R=(28 - 7 * cr, 5 + 27 * k * c1, 93 + 9 * cr + 3 * cl), L=(-28 + 7 * cl, 5 - 27 * k * c1, 93 + 9 * cl + 3 * cr),
             Rup=(-.15, .95, .25 + .25 * k * c1), Lup=(.15, .95, .25 - .25 * k * c1))
  return o


def loco_clips(kit, carry, style=None, style_c=None, free=swing):
  out = {}
  for pre, run, combat in (("Walk_", 0, 0), ("Run_", 1, 0), ("CombatWalk_", 0, 1), ("CombatRun_", 1, 1)):
    n = 18 if run else 28
    stl = {**(style or {}), **((style_c or {}) if combat else {})}
    for d in "FBLR":
      out[pre + d] = (n, True, kit.func(n, lambda f: loco(f, n, run, d, combat, carry if combat else free, stl)), 0,
                      tuple(round(i * n / 8) for i in range(8)))
  return out


# ---------------------------------------------------------------- gravação, folhas e exportação
VIEWS = {"3q": (-38, 10), "front": (0, 5), "right": (-90, 4), "left": (90, 4), "back": (180, 8)}


class Rig:
  """Configuração da classe: root (pasta), pre (prefixo), torso (malhas), clips {nome: (fim, loop, trilhas, chave, quadros)}.

  hand / back = objetos da arma na mão e guardada; vis(nome, f) -> (mão, costas); props(nome, f) -> {objeto: visível}."""

  def __init__(self, root, pre, torso, clips, hand, back=(), vis=None, props=None, two=False, views=("3q", "left"), hits=None):
    self.root, self.pre, self.torso, self.clips, self.hand, self.back = root, pre, torso, clips, hand, back
    self.vis = vis or (lambda n, f: (True, False))
    self.props, self.two, self.views, self.hits = props, two, views, hits or {}

  def bake(self, names):
    S.build_torso(self.torso)
    for ob in self.hand:
      S.load_weapon(bpy.data.objects[ob].parent_bone[-1], ob)
    for n in names:
      end, loop, tr, key = self.clips[n][:4]
      if "freeR" not in tr:     # mão direita sem arma visível = mão livre (dedos relaxados, não em volta de um cabo)
        tr["freeR"] = [(f, (0.0 if self.vis(n, f)[0] else 1.0,)) for f in range(end + 1)]
      # impactos do clipe: o 6º campo, ou o quadro-chave; sacar/guardar não acelera (a troca de socket tem quadro fixo)
      hits = self.hits.get(n, () if loop or n.endswith("Weapon") or n.startswith("Dash_") else (key,))
      tr["_hits"] = tuple(hits)
      g0, best = tr.get("_gain", 1.0), None
      # exagero do corpo: o maior que não crava a arma no chão nem no corpo (clipes mirados no mundo têm o ganho fixo)
      for g in ((g0,) if loop or "_w" in tr else [x for x in (g0, g0 * .65, g0 * .35, 0.0) if x >= g0 * tr.get("_floor", 0.0) - 1e-6]):
        if best:
          S.regain(tr, g)
        poses, bad, cost, txt = self._try(n, tr, end, loop, hits)
        cost += (g0 - g) * 1.2
        if os.environ.get("UMBRA_GAINDBG"):   # diagnóstico: o que cada ganho testado violou
          print("  ganho", f"{g:.2f}", f"custo={cost:.2f}", " ".join(bad) or "OK")
        if best is None or cost < best[0]:
          best = (cost, g, bad, txt)
        if not bad:
          break
      if best[1] != tr.get("_gain", 1.0) and not loop:
        S.regain(tr, best[1])
        self._try(n, tr, end, loop, hits)
      print("QA", n, f"ganho={best[1]:.2f}", best[3], "OK" if not best[2] else "!! " + " ".join(best[2]))

  def _try(self, n, tr, end, loop, hits):
    poses, q = S.bake(self.pre + n, tr, end, loop, hits)
    m = [S.weapon_check(p, self.two) if self.vis(n, f)[0] else ((99, ""), 99) for f, p in enumerate(poses)]
    foot = min((min(p.P["ball_" + s].z - S.POS["ball_" + s].z for s in "lr"), f) for f, p in enumerate(poses))
    bad, cost = [], 0.0

    def over(txt, v, lim, unit):
      nonlocal cost
      if v > lim:
        bad.append(txt)
        cost += (v - lim) / unit

    for k, lim, unit in (("gapR", 2, 8), ("gapL", 2, 8), ("leg", 1.5, 3), ("wR", 64, 20), ("wL", 64, 20), ("penR", 2, 4), ("penL", 2, 4)):
      if "_w" in tr and k[:3] == "gap":
        continue                # soco mirado além do alcance de propósito: braço esticado
      over(f"{k}={q[k][0]}@{q[k][1]}", q[k][0], lim, unit)
    cl, gz = min((x[0][0], f, x[0][1]) for f, x in enumerate(m)), min((x[1], f) for f, x in enumerate(m))
    over(f"arma={cl}", -cl[0], 2, 5)
    cut = max((S.shield_check(p) if self.vis(n, f)[0] else 0.0, f) for f, p in enumerate(poses))
    over(f"escudo={cut}", cut[0], .5, 10)
    over(f"solo={gz}", -gz[0], tr.get("_solo", 3), 4)
    over(f"salto={q['jump']}", q["jump"][0], 80, 25)
    over(f"pe={foot}", -foot[0], .5, 1)
    v = [max((b_.P["hand_" + s] - a_.P["hand_" + s]).length * 30 for a_, b_ in zip(poses, poses[1:])) for s in "rl"]
    ext = [max((p.P["hand_" + s] - p.P["upperarm_" + s]).length for p in poses)
           / ((S.POS["lowerarm_" + s] - S.POS["upperarm_" + s]).length + (S.POS["hand_" + s] - S.POS["lowerarm_" + s]).length) for s in "rl"]
    return poses, bad, cost, f"mao={v[0]:.0f}/{v[1]:.0f} ext={ext[0]:.2f}/{ext[1]:.2f}"

  def _scene(self):
    sc = bpy.context.scene
    sc.render.engine = "BLENDER_WORKBENCH"
    sh = sc.display.shading
    sh.light, sh.color_type, sh.show_cavity, sh.show_shadows = "STUDIO", "TEXTURE", True, True
    sc.world = sc.world or bpy.data.worlds.new("W")
    sc.world.color = (.22, .23, .26)
    cam = bpy.data.objects.get("QA_Cam")
    if not cam:
      cam = bpy.data.objects.new("QA_Cam", bpy.data.cameras.new("QA_Cam"))
      sc.collection.objects.link(cam)
    cam.data.type, sc.camera = "ORTHO", cam
    if not bpy.data.objects.get("QA_Floor"):
      bpy.ops.mesh.primitive_plane_add(size=6)
      bpy.context.object.name = "QA_Floor"
    bpy.data.objects["QA_Floor"].location = (0, 0, 0)
    return sc, cam

  def sheet(self, names, cell=300):
    import numpy as np
    sc, cam = self._scene()
    sc.render.resolution_x, sc.render.resolution_y = int(cell * .9), cell
    sc.render.resolution_percentage = 100
    os.makedirs(self.root + "qa", exist_ok=True)
    tmp = self.root + "qa/_t.png"
    for n in names:
      key, frames = self.clips[n][3:5]
      S.ARM.animation_data.action = bpy.data.actions[self.pre + n]
      rows = []
      for v in self.views:
        a, e = [math.radians(x) for x in VIEWS[v]]
        d = Vector((math.sin(a) * math.cos(e), -math.cos(a) * math.cos(e), math.sin(e)))
        cam.location = Vector((0, 0, 1.02)) + d * 5
        cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
        cam.data.ortho_scale = 2.6
        row = []
        for f in frames:
          sc.frame_set(f)
          h, b = self.vis(n, f)
          for o in self.hand:
            bpy.data.objects[o].hide_render = not h
          for o in self.back:
            bpy.data.objects[o].hide_render = not b
          for o, on in (self.props(n, f) if self.props else {}).items():
            bpy.data.objects[o].hide_render = not on
          sc.render.filepath = tmp
          bpy.ops.render.render(write_still=True)
          im = bpy.data.images.load(tmp, check_existing=False)
          px = np.array(im.pixels[:], dtype=np.float32).reshape(im.size[1], im.size[0], 4)
          bpy.data.images.remove(im)
          if f == key:
            px[:5] = (1, .5, 0, 1)
          row.append(px)
        rows.append(np.concatenate(row, 1))
      big = np.concatenate(rows[::-1], 0)
      out = bpy.data.images.new("sheet", big.shape[1], big.shape[0])
      out.pixels[:] = big.ravel()
      out.filepath_raw, out.file_format = f"{self.root}qa/{n}.png", "PNG"
      out.save()
      bpy.data.images.remove(out)
      print("SHEET", n)

  def export(self, names):
    for n in names:
      r = L.export_action_fbx(self.pre + n)
      print("EXPORT", n, r["frames_exportados"], "erro", r["erro_ida_volta_cm"])

  def main(self):
    r = bpy.context.scene.render
    r.fps, r.fps_base = 30, 1.0     # o FBX grava o tempo em segundos: cena a 25 fps esticaria o clipe no UE
    arg = sys.argv[sys.argv.index("--") + 1:]
    names = [n for n in self.clips if not arg[1:] or any(n == a or (a.endswith("*") and n.startswith(a[:-1])) for a in arg[1:])]
    for step in arg[0].split("+"):
      getattr(self, step)(names)
      if step == "bake":
        bpy.ops.wm.save_mainfile()
