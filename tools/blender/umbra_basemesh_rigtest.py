# umbra_basemesh_rigtest.py — rig + teste de deformacao de uma basemesh refinada (Blender 5.2, background)
#
# Uso:
#   blender.exe -b --factory-startup --python tools/blender/umbra_basemesh_rigtest.py -- <obj> <pasta_png> [male|female] [--manny] [--classe Martial]
#     --classe: separa a cabeca, aplica slots e exporta FBX (corpo + cabeca) em D:/UmbraArt/characters/<classe>/export.
#     <obj>: objeto no Quinn_Base_to_animate.blend (ex.: BM_Male_Base), saido do umbra_basemesh_lib.
#
# Monta a cena do pipeline (manequim de referencia + BODY_<genero>), roda umbra_char_lib.rig_body e
# aplica poses extremas (cotovelo/joelho 120, braco 90/160, flexao do ombro, agachamento, punho e mao
# fechada). Por junta mede a razao (raio ate o osso na pose / raio em repouso) dos vertices perto da
# junta: p5 < 0,75 indica afinamento/colapso. Salva a cena em D:/UmbraArt/characters/_base/.

import json
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import umbra_char_lib as L  # noqa: E402

bpy = L.bpy
from mathutils import Matrix, Vector  # noqa: E402
import numpy as np  # noqa: E402


def build_scene(obj_name, gender):
  g = L.GENDERS[gender]
  bpy.ops.wm.read_factory_settings(use_empty=True)
  sc = bpy.context.scene
  sc.unit_settings.system = 'METRIC'
  sc.unit_settings.scale_length = 1.0
  ref_col = L.ensure_collection("REF_Mannequin")
  body_col = L.ensure_collection("BODY")
  if gender == "female":
    for o in L.append_objects(L.QUINN_BLEND, [g["rig_empty"], "SKM_Quinn_Simple_LodGroup", "root", g["ref_mesh"]]):
      ref_col.objects.link(o)
  else:
    bpy.ops.import_scene.fbx(filepath=L.MANNY_FBX)
    for o in list(bpy.context.selected_objects):
      L.move_to_collection(o, ref_col)
    for n in ("SKM_Manny_Simple_LOD0", "SKM_Manny_Simple_LOD2"):
      o = bpy.data.objects.get(n)
      if o:
        bpy.data.objects.remove(o, do_unlink=True)
  arm = L.armature_of(gender)
  arm.animation_data_clear()
  for pb in arm.pose.bones:
    pb.matrix_basis = Matrix.Identity(4)
  body = L.append_objects(L.QUINN_BLEND, [obj_name])[0]
  body_col.objects.link(body)
  body.name = "BODY_" + gender
  body.data.name = body.name
  for p in body.data.polygons:
    p.use_smooth = True
  bpy.context.view_layer.update()
  pelvis = L.bone_world(arm, "pelvis")
  cy = L.slice_center(body, pelvis.z)
  if cy is not None:
    body.location.y += pelvis.y - cy.y
  bpy.ops.object.select_all(action='DESELECT')
  body.select_set(True)
  bpy.context.view_layer.objects.active = body
  bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
  return body


# ---------------------------------------------------------------- poses
def W(arm, n):
  return arm.matrix_world @ arm.pose.bones[n].head


def rot_bone(arm, name, axis_w, deg):
  """Gira o osso (e filhos) em torno do eixo de mundo passando pela cabeca."""
  bpy.context.view_layer.update()
  pb = arm.pose.bones[name]
  M = arm.matrix_world
  h = M @ pb.head
  R = Matrix.Translation(h) @ Matrix.Rotation(math.radians(deg), 4, Vector(axis_w).normalized()) @ Matrix.Translation(-h)
  pb.matrix = M.inverted() @ R @ M @ pb.matrix
  bpy.context.view_layer.update()


def swing(arm, name, child, target_dir, deg):
  d = (W(arm, child) - W(arm, name)).normalized()
  ax = d.cross(Vector(target_dir).normalized())
  rot_bone(arm, name, ax, deg)


def angle_from_down(arm, a, b):
  d = (W(arm, b) - W(arm, a)).normalized()
  return math.degrees(d.angle(Vector((0, 0, -1))))


def reset(arm):
  for pb in arm.pose.bones:
    pb.matrix_basis = Matrix.Identity(4)
  bpy.context.view_layer.update()


def pose_elbow(arm):
  swing(arm, "lowerarm_r", "hand_r", (0, -1, 0.3), 120)


def pose_knee(arm):
  swing(arm, "calf_r", "foot_r", (0, 1, 0), 120)


def pose_abduct(arm, target):
  a = angle_from_down(arm, "upperarm_r", "lowerarm_r")
  d = (W(arm, "lowerarm_r") - W(arm, "upperarm_r")).normalized()
  rot_bone(arm, "upperarm_r", d.cross(Vector((0, 0, 1))), target - a)


def pose_flex_shoulder(arm):
  a = angle_from_down(arm, "upperarm_r", "lowerarm_r")
  # primeiro traz o braco para o plano sagital (ao lado do corpo), depois levanta para a frente
  d = (W(arm, "lowerarm_r") - W(arm, "upperarm_r")).normalized()
  rot_bone(arm, "upperarm_r", d.cross(Vector((0, 0, -1))), a - 8)
  swing(arm, "upperarm_r", "lowerarm_r", (0, -1, 0), 90)


def pose_squat(arm):
  for s in ("r", "l"):
    swing(arm, "thigh_" + s, "calf_" + s, (0, -1, 0), 95)
    swing(arm, "calf_" + s, "foot_" + s, (0, 1, 0), 115)


def _palm_normal(arm):
  hd = W(arm, "index_metacarpal_r") - W(arm, "pinky_metacarpal_r")
  fd = W(arm, "middle_01_r") - W(arm, "hand_r")
  n = hd.cross(fd).normalized()
  if n.dot(W(arm, "thumb_02_r") - W(arm, "middle_metacarpal_r")) < 0:
    n = -n
  return n, fd.normalized()


def pose_fist(arm):
  n, fd = _palm_normal(arm)
  for f in ("index", "middle", "ring", "pinky"):
    for i, deg in ((1, 75), (2, 90), (3, 60)):
      b = f"{f}_0{i}_r"
      nxt = f"{f}_0{i + 1}_r" if i < 3 else None
      tip = W(arm, nxt) if nxt else (arm.matrix_world @ arm.pose.bones[b].tail)
      d = (tip - W(arm, b)).normalized()
      ax = d.cross(n)
      rot_bone(arm, b, ax, deg)
  for i, deg in ((2, 30), (3, 45)):
    b = f"thumb_0{i}_r"
    tip = W(arm, f"thumb_0{i + 1}_r") if i < 3 else (arm.matrix_world @ arm.pose.bones[b].tail)
    d = (tip - W(arm, b)).normalized()
    rot_bone(arm, b, d.cross(n), deg)


def pose_wrist(arm):
  n, fd = _palm_normal(arm)
  rot_bone(arm, "hand_r", fd.cross(n), 65)


# ---------------------------------------------------------------- medidas
def _seg_dist(P, a, b):
  ab = b - a
  t = np.clip(((P - a) @ ab) / max(ab @ ab, 1e-12), 0, 1)
  return np.linalg.norm(P - (a + t[:, None] * ab), axis=1)


def _bone_pts(arm, names):
  return [np.array(W(arm, n)) for n in names]


def _eval_V(body):
  dg = bpy.context.evaluated_depsgraph_get()
  ev = body.evaluated_get(dg)
  me = ev.to_mesh()
  V = np.array([tuple(ev.matrix_world @ v.co) for v in me.vertices])
  ev.to_mesh_clear()
  return V


def measure(body, arm, chain, radius, V0, B0):
  """chain = ossos (pai, junta, filho). Razao do raio ate os dois segmentos (pose/repouso)."""
  a0, j0, c0 = B0
  a1, j1, c1 = _bone_pts(arm, chain)
  V1 = _eval_V(body)
  near = np.linalg.norm(V0 - j0, axis=1) < radius
  d0 = np.minimum(_seg_dist(V0[near], a0, j0), _seg_dist(V0[near], j0, c0))
  d1 = np.minimum(_seg_dist(V1[near], a1, j1), _seg_dist(V1[near], j1, c1))
  ok = d0 > 0.01
  r = d1[ok] / d0[ok]
  return {"n": int(ok.sum()), "p5": round(float(np.percentile(r, 5)), 3), "p50": round(float(np.median(r)), 3),
          "min": round(float(r.min()), 3)}, V1


# ---------------------------------------------------------------- limpeza dos pesos braco x tronco
ARM_KEYS = ("upperarm", "lowerarm", "hand", "thumb", "index", "middle", "ring", "pinky")


def _adj(me):
  nb = [[] for _ in me.vertices]
  for e in me.edges:
    a, b = e.vertices
    nb[a].append(b)
    nb[b].append(a)
  return nb


def _arm_seed(V, arm, sfx, r_max=0.065, t_min=0.33):
  """Vertices do braco limpo: perto do eixo do braco (umero a partir de t_min, antebraco e mao)."""
  P = lambda n: np.array(arm.matrix_world @ arm.data.bones[n].head_local)
  ua, la, ha = P("upperarm" + sfx), P("lowerarm" + sfx), P("hand" + sfx)
  tip = P("middle_03" + sfx)
  d_up = _seg_dist(V, ua + (la - ua) * t_min, la)
  d_lo = _seg_dist(V, la, ha)
  d_ha = _seg_dist(V, ha, tip)
  return set(np.nonzero((np.minimum(np.minimum(d_up, d_lo), d_ha + 0.0) < r_max))[0].tolist())


def clean_arm_weights(body, arm, iters=400, band=(0.15, 0.65), smooth_iters=4):
  me = body.data
  nb = _adj(me)
  V = np.array([tuple(v.co) for v in me.vertices])
  names = [g.name for g in body.vertex_groups]
  Wt = np.zeros((len(V), len(names)))
  for v in me.vertices:
    for g in v.groups:
      Wt[v.index, g.group] = g.weight
  rep = {}
  for side, sfx in ((-1, "_r"), (1, "_l")):
    ua = np.array(arm.matrix_world @ arm.data.bones["upperarm" + sfx].head_local)
    seed1 = _arm_seed(V, arm, sfx)
    f = np.zeros(len(V))
    fixed = np.zeros(len(V), bool)
    for i in seed1:
      f[i] = 1.0
      fixed[i] = True
    # zeros: centro do tronco e flanco abaixo da axila (dentro da largura do ombro)
    la = np.array(arm.matrix_world @ arm.data.bones["lowerarm" + sfx].head_local)
    far = _seg_dist(V, ua, la) > 0.095
    zero = (np.abs(V[:, 0]) < 0.55 * abs(ua[0])) | ((V[:, 2] < ua[2] - 0.10) & (V[:, 0] * side < abs(ua[0]) * 1.1) & far)
    zero &= ~fixed
    fixed |= zero
    sidem = V[:, 0] * side > 0
    for _ in range(iters):
      g = np.array([f[n].mean() if n else f[i] for i, n in enumerate(nb)])
      f = np.where(fixed, f, g)
    cap = np.clip((f - band[0]) / (band[1] - band[0]), 0, 1)
    cap = cap * cap * (3 - 2 * cap)
    arm_cols = [j for j, n in enumerate(names) if n.endswith(sfx) and n.startswith(ARM_KEYS)]
    torso_cols = [j for j, n in enumerate(names) if not (n.startswith(ARM_KEYS))]
    fix_n = 0
    for i in np.nonzero(sidem)[0]:
      tot = Wt[i, arm_cols].sum()
      if tot <= cap[i] + 1e-6:
        continue
      fix_n += 1
      k = cap[i] / tot if tot > 0 else 0.0
      removed = tot - cap[i]
      Wt[i, arm_cols] *= k
      tw = Wt[i, torso_cols]
      if tw.sum() > 1e-6:
        Wt[i, torso_cols] += removed * tw / tw.sum()
      else:
        # sem peso de tronco no vertice: usa o osso de tronco mais forte entre os vizinhos
        nbw = Wt[nb[i]][:, torso_cols].sum(0)
        j = torso_cols[int(np.argmax(nbw))] if nbw.sum() > 0 else next(
          names.index(c) for c in ("clavicle" + sfx, "spine_05", "spine_04", "spine_03", "spine_02") if c in names)
        Wt[i, j] += removed
    # suaviza todos os pesos na faixa de transicao
    trans = np.nonzero(sidem & (f > 0.02) & (f < 0.98))[0]
    for _ in range(smooth_iters):
      Wn = Wt.copy()
      for i in trans:
        Wn[i] = 0.5 * Wt[i] + 0.5 * Wt[nb[i]].mean(0)
      Wt = Wn
    rep[sfx] = {"limitados": fix_n, "transicao": int(len(trans)), "semente_braco": len(seed1)}
  Wt /= np.maximum(Wt.sum(1, keepdims=True), 1e-9)
  for j, n in enumerate(names):
    vg = body.vertex_groups[n]
    vg.remove(list(range(len(V))))
    nz = np.nonzero(Wt[:, j] > 0.005)[0]
    for i in nz.tolist():
      vg.add([i], float(Wt[i, j]), 'REPLACE')
  bpy.ops.object.select_all(action='DESELECT')
  bpy.context.view_layer.objects.active = body
  body.select_set(True)
  bpy.ops.object.vertex_group_limit_total(group_select_mode='ALL', limit=8)
  bpy.ops.object.vertex_group_normalize_all(group_select_mode='ALL', lock_active=False)
  return rep


# ---------------------------------------------------------------- cotovelo: blend assimetrico
def _elbow_inner(arm):
  """Direcao (repouso, braco direito) para onde o antebraco vai ao dobrar: o lado interno da dobra."""
  reset(arm)
  P = lambda n: np.array(arm.matrix_world @ arm.data.bones[n].head_local)
  ua, la, ha = P("upperarm_r"), P("lowerarm_r"), P("hand_r")
  ax = (ha - la) / np.linalg.norm(ha - la) + (la - ua) / np.linalg.norm(la - ua)
  ax /= np.linalg.norm(ax)
  pose_elbow(arm)
  bpy.context.view_layer.update()
  h1, l1 = np.array(W(arm, "hand_r")), np.array(W(arm, "lowerarm_r"))
  reset(arm)
  v = (h1 - l1) - ((h1 - l1) @ ax) * ax
  return v / np.linalg.norm(v)


def elbow_blend(body, arm, h=0.04, c=0.0, c_in=0.04, r_max=0.08):
  """Refaz a transicao umero -> antebraco no cotovelo com smoothstep ao longo do eixo.
  Lado externo (olecrano): centro em c, curto, mantem a ponta do cotovelo. Lado interno (dobra):
  centro desloca ate c_in para o antebraco, a pele da dobra segue o biceps e nao colapsa.
  O peso total do braco por vertice nao muda; a divisao dentro de cada grupo (twist) e mantida.
  Varredura de 2026-12-12 (cotovelo_120): p5 0,216 -> 0,40 (Manny 0,318)."""
  me = body.data
  names = [g.name for g in body.vertex_groups]
  Wt = np.zeros((len(me.vertices), len(names)))
  for v in me.vertices:
    for g in v.groups:
      Wt[v.index, g.group] = g.weight
  V = np.array([tuple(v.co) for v in me.vertices])
  inner_r = _elbow_inner(arm)
  rep = {}
  for sfx, mx in (("_r", 1.0), ("_l", -1.0)):
    inner = inner_r * np.array([mx, 1.0, 1.0])
    P = lambda n: np.array(arm.matrix_world @ arm.data.bones[n].head_local)
    ua, la, ha = P("upperarm" + sfx), P("lowerarm" + sfx), P("hand" + sfx)
    ax = (ha - la) / np.linalg.norm(ha - la) + (la - ua) / np.linalg.norm(la - ua)
    ax /= np.linalg.norm(ax)
    t = (V - la) @ ax
    R = (V - la) - np.outer(t, ax)
    rad = np.linalg.norm(R, axis=1)
    U = [j for j, n in enumerate(names) if n.startswith("upperarm") and n.endswith(sfx)]
    Lw = [j for j, n in enumerate(names) if n.startswith("lowerarm") and n.endswith(sfx)]
    lmain = names.index("lowerarm" + sfx)
    umain = next(names.index(n) for n in ("upperarm_twist_02" + sfx, "upperarm" + sfx, "upperarm_twist_01" + sfx) if n in names)
    n_ = 0
    for i in np.nonzero((rad < r_max) & (np.abs(t - c) < h + c_in + 0.01))[0]:
      tot = Wt[i, U].sum() + Wt[i, Lw].sum()
      if tot < 1e-4:
        continue
      k = (1 + (R[i] @ inner) / max(rad[i], 1e-6)) / 2
      cc = c + (c_in - c) * k * k
      x = np.clip((t[i] - (cc - h)) / (2 * h), 0, 1)
      sm = x * x * (3 - 2 * x)
      lw, uw = Wt[i, Lw].sum(), Wt[i, U].sum()
      if lw > 1e-6:
        Wt[i, Lw] *= sm * tot / lw
      else:
        Wt[i, lmain] = sm * tot
      if uw > 1e-6:
        Wt[i, U] *= (1 - sm) * tot / uw
      else:
        Wt[i, umain] = (1 - sm) * tot
      n_ += 1
    rep[sfx] = n_
  for j, n in enumerate(names):
    vg = body.vertex_groups[n]
    vg.remove(list(range(len(V))))
    for i in np.nonzero(Wt[:, j] > 0.005)[0].tolist():
      vg.add([i], float(Wt[i, j]), 'REPLACE')
  bpy.ops.object.select_all(action='DESELECT')
  bpy.context.view_layer.objects.active = body
  body.select_set(True)
  bpy.ops.object.vertex_group_limit_total(group_select_mode='ALL', limit=8)
  bpy.ops.object.vertex_group_normalize_all(group_select_mode='ALL', lock_active=False)
  return rep


# ---------------------------------------------------------------- fechamento por classe
def finalize_class(body, arm, cls, out_dir, tag="M"):
  """Cabeca separada (atributo is_head do umbra_basemesh_lib.seams_and_head), slots do corpo,
  FBX de corpo e cabeca com o esqueleto UE e conferencia de ida e volta."""
  head = L.split_head(body, f"SK_Umbra{tag}_{cls}_Head")
  body.name = body.data.name = f"SK_Umbra{tag}_{cls}_Body"
  head.data.materials.clear()
  head.data.materials.append(L._slot_material("Head"))
  slots = L.assign_body_slots(body, arm)
  os.makedirs(out_dir, exist_ok=True)
  outs = {}
  for ob in (body, head):
    path = os.path.join(out_dir, ob.name + ".fbx")
    L.export_fbx_ue(arm, [ob], path)
    outs[ob.name] = {"path": path, "tris": L.tri_count(ob), "uv": [u.name for u in ob.data.uv_layers],
                     "roundtrip_cm": L.roundtrip_check(path, arm, ob)}
  return {"slots": slots, "exports": outs}


TESTS = (
  ("cotovelo_120", pose_elbow, ("upperarm_r", "lowerarm_r", "hand_r"), 0.10),
  ("joelho_120", pose_knee, ("thigh_r", "calf_r", "foot_r"), 0.12),
  ("braco_90", lambda a: pose_abduct(a, 90), ("clavicle_r", "upperarm_r", "lowerarm_r"), 0.13),
  ("braco_160", lambda a: pose_abduct(a, 160), ("clavicle_r", "upperarm_r", "lowerarm_r"), 0.13),
  ("ombro_frente_90", pose_flex_shoulder, ("clavicle_r", "upperarm_r", "lowerarm_r"), 0.13),
  ("agachado", pose_squat, ("pelvis", "thigh_r", "calf_r"), 0.16),
  ("punho_65", pose_wrist, ("lowerarm_r", "hand_r", "middle_01_r"), 0.07),
  ("mao_fechada", pose_fist, ("hand_r", "middle_01_r", "middle_03_r"), 0.07),
)


def run_tests(body, arm, out_dir):
  os.makedirs(out_dir, exist_ok=True)
  reset(arm)
  V0 = _eval_V(body)
  rep = {}
  for name, fn, chain, rad in TESTS:
    reset(arm)
    B0 = _bone_pts(arm, chain)
    fn(arm)
    m, V1 = measure(body, arm, chain, rad, V0, B0)
    j = np.array(W(arm, chain[1]))
    sel = V1[np.linalg.norm(V1 - j, axis=1) < rad * 1.4]
    lo, hi = sel.min(0) - 0.02, sel.max(0) + 0.02
    m["renders"] = L.qa_render(f"{out_dir}/def_{name}", objs=[body], views=("front", "side", "back"),
                               res=(700, 700), frame=(tuple(lo), tuple(hi)))
    rep[name] = m
  reset(arm)
  return rep


def main():
  argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
  obj_name, out_dir = argv[0], argv[1]
  gender = argv[2] if len(argv) > 2 else "male"
  rep = {}
  body = build_scene(obj_name, gender)
  rep["rig"] = L.rig_body(gender)
  arm = bpy.data.objects["root"]
  ref = bpy.data.objects.get(L.GENDERS[gender]["ref_mesh"])
  ref_arm = bpy.data.objects.get("REF_root")
  if ref and ref_arm and "--manny" in argv:
    body.hide_set(True)
    body.hide_render = True
    rep["manny"] = {k: {x: y for x, y in v.items() if x != "renders"} for k, v in run_tests(ref, ref_arm, out_dir + "/manny").items()}
    body.hide_set(False)
    body.hide_render = False
  if ref:
    ref.hide_set(True)
    ref.hide_render = True
  rep["tests_antes"] = {k: {x: y for x, y in v.items() if x != "renders"} for k, v in run_tests(body, arm, out_dir + "/antes").items()}
  rep["limpeza"] = clean_arm_weights(body, arm)
  rep["cotovelo"] = elbow_blend(body, arm)
  rep["tests"] = run_tests(body, arm, out_dir)
  cls = argv[argv.index("--classe") + 1] if "--classe" in argv else None
  if cls:
    rep["final"] = finalize_class(body, arm, cls, f"{L.ART_ROOT}/{cls.lower()}/export")
    L.save(f"{L.ART_ROOT}/{cls.lower()}/SK_Umbra_{cls}_Base.blend")
  else:
    L.save(f"{L.ART_ROOT}/_base/basemesh_{obj_name}_skin.blend")
  print("@@JSON@@" + json.dumps(rep, default=str))


if __name__ == "__main__":
  main()
