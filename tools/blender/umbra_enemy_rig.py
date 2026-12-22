# umbra_enemy_rig.py — rig base dos inimigos (Blender 5.2, em segundo plano).
#
#   Humanoide  → esqueleto do Manequim UE5 (SK_Mannequin): reaproveita as animações das classes e o retarget.
#   Quadrúpede → esqueleto próprio SK_UmbraQuadruped, o MESMO para todos os quadrúpedes (cão, carcaça, Grimfang):
#                a hierarquia é fixa e só as proporções mudam, então uma animação serve a todos no UE.
#
# Uso (sempre sobre uma CÓPIA do arquivo de origem; a origem fica em D:\UmbraArt\enemies\<chave>\src\):
#   blender.exe -b --python tools/blender/umbra_enemy_rig.py -- <chave> rig [--src arquivo.glb|.fbx|.blend]
#   blender.exe -b <chave>_rig.blend --python tools/blender/umbra_enemy_rig.py -- <chave> qa|export|textures
#   blender.exe -b --python tools/blender/umbra_enemy_rig.py -- _test            (cão procedural + Manny: valida tudo)
#
# Etapas:
#   rig     importa, junta o corpo, separa as peças rígidas (cfg `props`), escala para a altura, encaixa o
#           esqueleto, calcula os pesos e salva <chave>_rig.blend
#   qa      poses de teste (andar, pescoço, cauda, mandíbula) em PNG + relatório de pesos
#   export  SK_<Nome>.fbx (corpo + esqueleto) e SM_<Nome>_<Peça>.fbx (peças rígidas, para socket da mão)
#   textures T_<Nome>_BC/_ORM/_N.png do material do corpo (glTF: cor, metal/rugosidade, normal)
#
# Guia: docs_main/GUIA_RIG_INIMIGOS_UE561.md
import json
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bpy  # noqa: E402
import bmesh  # noqa: E402
import numpy as np  # noqa: E402
from mathutils import Matrix, Vector  # noqa: E402

ART = r"D:/UmbraArt/enemies"

# kind: humanoid | quadruped. height: metros (humanoide = altura total; quadrúpede = cernelha, o ombro).
# keep_scale: True = mantém o tamanho do modelo de origem (o usuário já dimensionou na cena dungeon.blend, com um
# personagem de ~1,78 m de referência); height fica só como registro da altura total medida na cena.
# method (humanoide): fit = encaixe por marcos (corpo humano), scale = Manequim escalado + pesos transferidos.
# props: objeto da origem -> {part, hand R|L, grip (0..1 de baixo para cima no eixo Z da origem), head up|down}
#        ou {part, hand, shield: True}. Saem no referencial da pegada (ver orient_prop).
ENEMIES = {
  "sentinel": {"name": "Sentinel", "kind": "humanoid", "height": 1.96, "keep_scale": True, "method": "scale",
               "props": {"sentinel_weapon": {"part": "Weapon", "hand": "R", "grip": 0.75, "head": "down"},
                         "sentinel_shield": {"part": "Shield", "hand": "L", "shield": True}}},
  "archer": {"name": "BoneArcher", "kind": "humanoid", "height": 1.87, "keep_scale": True, "method": "scale",
             "props": {"archer_weapon": {"part": "Bow", "hand": "L", "grip": 0.47, "head": "up"}}},
  "acolyte": {"name": "Acolyte", "kind": "humanoid", "height": 1.83, "keep_scale": True, "method": "fit",
              "props": {"acolyte_weapon": {"part": "Censer", "hand": "R", "grip": 0.92, "head": "down"}}},
  "ghoul": {"name": "Ghoul", "kind": "humanoid", "height": 1.67, "keep_scale": True, "method": "scale", "props": {}},
  "bone_hound": {"name": "BoneHound", "kind": "quadruped", "height": 1.47, "keep_scale": True, "props": {}},
  "fallen_knight": {"name": "FallenKnight", "kind": "humanoid", "height": 2.07, "keep_scale": True, "method": "scale",
                    "props": {"fallen_knight_weapon": {"part": "Greatsword", "hand": "R", "grip": 0.86, "head": "down"}}},
  "bone_weaver": {"name": "BoneWeaver", "kind": "humanoid", "height": 1.82, "keep_scale": True, "method": "fit",
                  "props": {"bone_weaver_weapon": {"part": "Staff", "hand": "R", "grip": 0.40, "head": "up"}}},
  "stitched_carcass": {"name": "StitchedCarcass", "kind": "quadruped", "height": 1.98, "keep_scale": True,
                       "props": {}},
  "mordrek": {"name": "Mordrek", "kind": "humanoid", "height": 2.33, "keep_scale": True, "method": "scale",
              "props": {"mordrek_weapon": {"part": "Axe", "hand": "R", "grip": 0.30, "head": "up"}}},
  "grimfang": {"name": "Grimfang", "kind": "quadruped", "height": 2.44, "keep_scale": True, "props": {}},
  "vael_thorn": {"name": "VaelThorn", "kind": "humanoid", "height": 2.95, "keep_scale": True, "method": "fit",
                 "props": {"vael_thorn_weapon": {"part": "Staff", "hand": "R", "grip": 0.40, "head": "up"}}},
}


def _prop_spec(v):
  """Aceita o formato antigo (nome da peça) e o novo (dict)."""
  return v if isinstance(v, dict) else {"part": v}


# ---------------------------------------------------------------- esqueleto quadrúpede
# (osso, pai). Lado: _l = esquerda do bicho = +X (frente para -Y, igual ao Manequim). ik_* não deformam.
QUAD_BONES = [
  ("pelvis", None), ("spine_01", "pelvis"), ("spine_02", "spine_01"), ("spine_03", "spine_02"),
  ("neck_01", "spine_03"), ("neck_02", "neck_01"), ("head", "neck_02"), ("jaw", "head"),
  ("tail_01", "pelvis"), ("tail_02", "tail_01"), ("tail_03", "tail_02"), ("tail_04", "tail_03"),
  ("tail_05", "tail_04"),
]
for _s in ("l", "r"):
  QUAD_BONES += [
    (f"scapula_{_s}", "spine_03"), (f"upperarm_{_s}", f"scapula_{_s}"), (f"lowerarm_{_s}", f"upperarm_{_s}"),
    (f"hand_{_s}", f"lowerarm_{_s}"), (f"finger_{_s}", f"hand_{_s}"),
    (f"thigh_{_s}", "pelvis"), (f"calf_{_s}", f"thigh_{_s}"), (f"foot_{_s}", f"calf_{_s}"),
    (f"toe_{_s}", f"foot_{_s}"),
  ]
QUAD_BONES += [("ik_foot_root", None)] + [(f"ik_{p}_{s}", "ik_foot_root") for p in ("hand", "foot")
                                           for s in ("l", "r")]
QUAD_NON_DEFORM = {"ik_foot_root", "ik_hand_l", "ik_hand_r", "ik_foot_l", "ik_foot_r"}


# ---------------------------------------------------------------- utilidades

def log(*a):
  print("[enemy_rig]", *a, flush=True)


def only(ob):
  bpy.ops.object.select_all(action='DESELECT')
  bpy.context.view_layer.objects.active = ob
  ob.select_set(True)


def verts_np(ob):
  co = np.empty(len(ob.data.vertices) * 3)
  ob.data.vertices.foreach_get("co", co)
  co = co.reshape(-1, 3)
  mw = np.array(ob.matrix_world)
  return co @ mw[:3, :3].T + mw[:3, 3]


def adjacency(me):
  adj = [[] for _ in range(len(me.vertices))]
  for e in me.edges:
    a, b = e.vertices
    adj[a].append(b)
    adj[b].append(a)
  return adj


def out_dir(key, sub):
  d = os.path.join(ART, key, sub)
  os.makedirs(d, exist_ok=True)
  return d


# ---------------------------------------------------------------- preparo (comum)

def import_source(path):
  bpy.ops.wm.read_factory_settings(use_empty=True)
  ext = os.path.splitext(path)[1].lower()
  if ext in (".glb", ".gltf"):
    bpy.ops.import_scene.gltf(filepath=path)
  elif ext == ".fbx":
    bpy.ops.import_scene.fbx(filepath=path)
  elif ext == ".blend":
    with bpy.data.libraries.load(path, link=False) as (src, dst):
      dst.objects = list(src.objects)
    for o in dst.objects:
      if o is not None:
        bpy.context.scene.collection.objects.link(o)
  else:
    raise RuntimeError(f"formato não suportado: {ext}")


def prep(key, cfg):
  """Junta o corpo, separa as peças rígidas, aplica transforms, escala e põe os pés em Z = 0, centrado."""
  for o in list(bpy.data.objects):  # armatures/câmeras/luzes do gerador saem
    if o.type != 'MESH':
      bpy.data.objects.remove(o, do_unlink=True)
  meshes = list(bpy.data.objects)
  props = {}
  for src, spec in cfg.get("props", {}).items():
    o = bpy.data.objects.get(src)
    if o is not None:
      props[_prop_spec(spec)["part"]] = o
  body_parts = [o for o in meshes if o not in props.values()]
  if not body_parts:
    raise RuntimeError("nenhuma malha de corpo na origem")
  for o in meshes:
    o.parent = None
    only(o)
    bpy.ops.object.make_single_user(object=True, obdata=True)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
  only(body_parts[0])
  for o in body_parts[1:]:
    o.select_set(True)
  bpy.ops.object.join()
  body = bpy.context.view_layer.objects.active
  body.name = body.data.name = f"{cfg['name']}_Body"
  # escala: humanoide pela altura total; quadrúpede pela cernelha (altura no meio das patas da frente)
  V = verts_np(body)
  mn, mx = V.min(0), V.max(0)
  if cfg.get("keep_scale"):
    k = 1.0
  elif cfg["kind"] == "quadruped":
    k = cfg["height"] / max(quad_withers(V), 1e-6)
  else:
    k = cfg["height"] / max(mx[2] - mn[2], 1e-6)
  c = (mn + mx) / 2
  T = Matrix.Scale(k, 4) @ Matrix.Translation((-c[0], -c[1], -mn[2]))
  for o in [body] + list(props.values()):
    o.data.transform(T)
    o.data.update()
    o.name = o.data.name = o.name if o is body else f"{cfg['name']}_{[p for p, ob in props.items() if ob is o][0]}"
  bpy.ops.object.select_all(action='DESELECT')
  for o in [body] + list(props.values()):
    o.select_set(True)
  bpy.context.view_layer.objects.active = body
  bpy.ops.object.shade_smooth()
  bpy.context.scene["umbra_scale"] = k
  log(f"prep: escala {k:.3f}, {len(body.data.vertices)} vértices, {len(props)} peça(s) rígida(s)")
  return body, props


# ---------------------------------------------------------------- quadrúpede: marcos

def quad_withers(V):
  """Altura do ombro (cernelha): topo do tronco sobre as patas da frente, sem a cabeça."""
  lm = quad_landmarks(V)
  return lm["zF_top"]


def _kmeans1(x, iters=20):
  a, b = np.percentile(x, 20), np.percentile(x, 80)
  for _ in range(iters):
    m = np.abs(x - a) <= np.abs(x - b)
    if m.all() or (~m).all():
      break
    a, b = x[m].mean(), x[~m].mean()
  return a, b


def quad_landmarks(V):
  """Marcos por análise da malha (frente = -Y, esquerda = +X, chão em Z = mn.z)."""
  mn, mx = V.min(0), V.max(0)
  H = mx[2] - mn[2]
  L = mx[1] - mn[1]
  z = V[:, 2] - mn[2]
  low = V[z < 0.22 * H]
  if len(low) < 20:
    raise RuntimeError("não achei as patas (pouca malha perto do chão)")
  yF, yB = _kmeans1(low[:, 1])
  if yF > yB:
    yF, yB = yB, yF
  legs = {}
  for tag, yc in (("F", yF), ("B", yB)):
    sel = low[np.abs(low[:, 1] - yc) <= np.abs(low[:, 1] - (yB if tag == "F" else yF))]
    for s, sign in (("l", 1), ("r", -1)):
      side = sel[sel[:, 0] * sign > 0]
      if len(side) == 0:
        side = sel
      foot = side[side[:, 2] - mn[2] < 0.06 * H]
      foot = foot if len(foot) else side
      legs[tag + s] = np.array([np.median(foot[:, 0]), np.median(foot[:, 1]), mn[2]])

  def torso_at(yc, half=0.06):
    s = V[(np.abs(V[:, 1] - yc) < half * L) & (z > 0.35 * H)]
    if len(s) < 5:
      s = V[np.abs(V[:, 1] - yc) < 2 * half * L]
    return s[:, 2].min(), s[:, 2].max(), np.abs(s[:, 0]).max()

  bF, tF, wF = torso_at(yF)
  bB, tB, wB = torso_at(yB)
  head_pts = V[V[:, 1] < mn[1] + 0.12 * L]
  tail_pts = V[V[:, 1] > yB + 0.25 * (mx[1] - yB)]
  return {
    "mn": mn, "mx": mx, "H": H, "L": L, "yF": yF, "yB": yB, "legs": legs,
    "zF_bot": bF, "zF_top": tF - mn[2], "wF": wF, "zB_bot": bB, "zB_top": tB - mn[2], "wB": wB,
    "head": head_pts.mean(0) if len(head_pts) else np.array([0, mn[1], tF]),
    "head_bot": head_pts[:, 2].min() if len(head_pts) else tF - 0.2 * H,
    "nose_y": mn[1], "tail_end": np.array([0, mx[1], tail_pts[:, 2].mean() if len(tail_pts) else bB]),
    "has_tail": (mx[1] - yB) > 0.18 * L,
  }


def quad_joints(lm):
  """Posição (cabeça do osso, cauda do osso) de cada osso, em metros."""
  mn = lm["mn"]
  g = mn[2]
  yF, yB = lm["yF"], lm["yB"]
  # linha da coluna: 65% da espessura do tronco sobre cada par de patas
  zF = lm["zF_bot"] + 0.65 * (lm["zF_top"] + g - lm["zF_bot"])
  zB = lm["zB_bot"] + 0.65 * (lm["zB_top"] + g - lm["zB_bot"])
  P = {}
  spine = [np.array([0, yB, zB]), np.array([0, yB + (yF - yB) * 0.33, zB + (zF - zB) * 0.33]),
           np.array([0, yB + (yF - yB) * 0.66, zB + (zF - zB) * 0.66]), np.array([0, yF, zF])]
  P["pelvis"] = (spine[0] + np.array([0, 0.08 * (yB - yF), 0]), spine[0])
  P["spine_01"] = (spine[0], spine[1])
  P["spine_02"] = (spine[1], spine[2])
  P["spine_03"] = (spine[2], spine[3])
  hd = lm["head"]
  head_base = np.array([0, hd[1] + 0.45 * (yF - hd[1]) * 0.35, max(hd[2], zF)])
  neck0 = spine[3]
  neck_mid = neck0 + (head_base - neck0) * 0.5 + np.array([0, 0, 0.05 * lm["H"]])
  P["neck_01"] = (neck0, neck_mid)
  P["neck_02"] = (neck_mid, head_base)
  nose = np.array([0, lm["nose_y"], hd[2]])
  P["head"] = (head_base, nose)
  jaw0 = head_base + np.array([0, 0, -0.35 * (head_base[2] - lm["head_bot"])])
  P["jaw"] = (jaw0, np.array([0, nose[1] + 0.15 * (head_base[1] - nose[1]), lm["head_bot"] + 0.02 * lm["H"]]))
  # cauda: 5 ossos da base ao fim (sem cauda na malha = cauda curta, sem pesos, mas o osso existe)
  t0 = P["pelvis"][0]
  tend = lm["tail_end"] if lm["has_tail"] else t0 + np.array([0, 0.15 * lm["L"], -0.05 * lm["H"]])
  for i in range(5):
    a = t0 + (tend - t0) * (i / 5)
    b = t0 + (tend - t0) * ((i + 1) / 5)
    P[f"tail_0{i + 1}"] = (a, b)
  # patas: da articulação no tronco até o pé, com dobras de quadrúpede
  for s, sign in (("l", 1), ("r", -1)):
    fF = lm["legs"]["F" + s]
    fB = lm["legs"]["B" + s]
    xF = sign * max(abs(fF[0]), 0.35 * lm["wF"])
    xB = sign * max(abs(fB[0]), 0.35 * lm["wB"])
    hF = zF - g
    hB = zB - g
    sc0 = np.array([sign * 0.3 * lm["wF"], yF - 0.02 * lm["L"], zF + 0.10 * hF])
    sh = np.array([xF, yF - 0.06 * lm["L"], g + 0.68 * hF])
    el = np.array([xF, yF + 0.02 * lm["L"], g + 0.42 * hF])
    wr = np.array([xF, fF[1], g + 0.14 * hF])
    pw = np.array([fF[0], fF[1] - 0.01 * lm["L"], g + 0.03 * hF])
    tp = np.array([fF[0], fF[1] - 0.06 * lm["L"], g + 0.01 * hF])
    P[f"scapula_{s}"] = (sc0, sh)
    P[f"upperarm_{s}"] = (sh, el)
    P[f"lowerarm_{s}"] = (el, wr)
    P[f"hand_{s}"] = (wr, pw)
    P[f"finger_{s}"] = (pw, tp)
    hip = np.array([xB, yB, g + 0.80 * hB])
    kn = np.array([xB, yB - 0.07 * lm["L"], g + 0.50 * hB])
    hk = np.array([xB, fB[1] + 0.06 * lm["L"], g + 0.22 * hB])
    pw2 = np.array([fB[0], fB[1], g + 0.03 * hB])
    tp2 = np.array([fB[0], fB[1] - 0.06 * lm["L"], g + 0.01 * hB])
    P[f"thigh_{s}"] = (hip, kn)
    P[f"calf_{s}"] = (kn, hk)
    P[f"foot_{s}"] = (hk, pw2)
    P[f"toe_{s}"] = (pw2, tp2)
    P[f"ik_hand_{s}"] = (pw, tp)
    P[f"ik_foot_{s}"] = (pw2, tp2)
  P["ik_foot_root"] = (np.array([0, 0, g]), np.array([0, -0.15 * lm["L"], g]))
  return P


def build_quad_armature(name, P):
  """Empty SK_<Nome> (escala 0,01) → armature `root` em cm, igual ao Manequim importado do UE."""
  col = bpy.data.collections.get("RIG") or bpy.data.collections.new("RIG")
  if col.name not in bpy.context.scene.collection.children:
    bpy.context.scene.collection.children.link(col)
  emp = bpy.data.objects.new("SK_" + name, None)
  emp.scale = (0.01, 0.01, 0.01)
  col.objects.link(emp)
  data = bpy.data.armatures.new("SK_UmbraQuadruped_Skeleton")
  arm = bpy.data.objects.new("root", data)
  col.objects.link(arm)
  arm.parent = emp
  bpy.context.view_layer.update()
  only(arm)
  bpy.ops.object.mode_set(mode='EDIT')
  ebs = data.edit_bones
  for bname, parent in QUAD_BONES:
    h, t = P[bname]
    eb = ebs.new(bname)
    eb.head = Vector(h * 100)
    eb.tail = Vector(t * 100)
    if (eb.tail - eb.head).length < 0.5:
      eb.tail = eb.head + Vector((0, -1, 0))
    # roll: eixo Z do osso para cima (+Z do mundo) — o mais estável para torção de pata e coluna
    eb.align_roll(Vector((0, 0, 1)) if abs((eb.tail - eb.head).normalized().z) < 0.95 else Vector((0, -1, 0)))
    if parent:
      eb.parent = ebs[parent]
    eb.use_deform = bname not in QUAD_NON_DEFORM
  bpy.ops.object.mode_set(mode='OBJECT')
  return emp, arm


# ---------------------------------------------------------------- quadrúpede: pesos

def _seg_dist(V, a, b):
  ab = b - a
  t = np.clip(((V - a) @ ab) / max(ab @ ab, 1e-12), 0, 1)
  return np.linalg.norm(V - (a + t[:, None] * ab), axis=1)


def quad_weights(body, arm, P, falloff=3.0, keep=2.4, max_inf=4, smooth_iters=10):
  """Pesos por distância aos segmentos dos ossos, com trava de lado nas patas e suavização na malha.
  Determinístico e não depende de malha fechada (o heat weighting do Blender falha em malha de gerador)."""
  V = verts_np(body)
  bones = [b for b, _ in QUAD_BONES if b not in QUAD_NON_DEFORM]
  D = np.stack([_seg_dist(V, P[b][0], P[b][1]) for b in bones], axis=1)
  W_ = max(1e-3, np.abs(V[:, 0]).max())
  for j, b in enumerate(bones):
    if b.endswith("_l"):
      D[V[:, 0] < -0.06 * W_, j] = np.inf
    elif b.endswith("_r"):
      D[V[:, 0] > 0.06 * W_, j] = np.inf
    if b == "jaw":  # mandíbula só abaixo da linha da cabeça
      h, t = P["head"]
      D[V[:, 2] > (h[2] + t[2]) / 2, j] = np.inf
  dmin = D.min(1, keepdims=True)
  ok = D <= dmin * keep + 1e-4
  Wt = np.where(ok, 1.0 / np.power(D + 1e-3, falloff), 0.0)
  Wt /= Wt.sum(1, keepdims=True)
  adj = adjacency(body.data)
  for _ in range(smooth_iters):
    nb = np.array([Wt[a].mean(0) if a else Wt[i] for i, a in enumerate(adj)])
    Wt = 0.5 * Wt + 0.5 * nb
  # limita influências e normaliza
  idx = np.argsort(-Wt, axis=1)[:, max_inf:]
  np.put_along_axis(Wt, idx, 0.0, axis=1)
  Wt[Wt < 0.01] = 0
  Wt /= np.maximum(Wt.sum(1, keepdims=True), 1e-9)
  for vg in list(body.vertex_groups):
    body.vertex_groups.remove(vg)
  for j, b in enumerate(bones):
    nz = np.nonzero(Wt[:, j] > 0)[0]
    vg = body.vertex_groups.new(name=b)
    for i in nz.tolist():
      vg.add([i], float(Wt[i, j]), 'REPLACE')
  bind(body, arm)
  return {"vertices": len(V), "sem_peso": int((Wt.sum(1) < 0.99).sum()), "ossos": len(bones)}


def bind(body, arm):
  """Malha no espaço do armature (cm, como o Manequim) + modificador Armature."""
  for m in list(body.modifiers):
    if m.type == 'ARMATURE':
      body.modifiers.remove(m)
  inv = arm.matrix_world.inverted()
  body.data.transform(inv @ body.matrix_world)
  body.matrix_world = Matrix.Identity(4)
  body.parent = arm
  body.matrix_parent_inverse = Matrix.Identity(4)
  body.matrix_world = arm.matrix_world.copy()
  am = body.modifiers.new("Armature", 'ARMATURE')
  am.object = arm


def rig_quadruped(key, cfg, body):
  V = verts_np(body)
  lm = quad_landmarks(V)
  P = quad_joints(lm)
  emp, arm = build_quad_armature(cfg["name"], P)
  rep = quad_weights(body, arm, P)
  rep["cauda_na_malha"] = bool(lm["has_tail"])
  return emp, arm, rep


# ---------------------------------------------------------------- humanoide (Manequim)

def rig_humanoid(key, cfg, body):
  import umbra_char_lib as L
  import umbra_gear_rig as G
  import umbra_basemesh_rigtest as RT
  G.import_ref("male")
  ref_mesh = bpy.data.objects[L.GENDERS["male"]["ref_mesh"]]
  body.name = "BODY_" + cfg["name"]
  rig_name = "SK_" + cfg["name"]
  rep = {"metodo": cfg.get("method", "fit")}
  if rep["metodo"] == "fit":
    try:
      emp, arm, _ = L.build_fitted_rig("male", body, rig_name)
      ref_arm = bpy.data.objects["REF_root"]
      L.pose_ref_to_rig(ref_arm, arm)
      L.transfer_weights(body, ref_mesh, arm)
      for pb in ref_arm.pose.bones:
        pb.matrix_basis = Matrix.Identity(4)
      bpy.context.view_layer.update()
      rep["pesos"] = L.transfer_weights_spread(body, ref_mesh, arm, ref_arm)
      rep["braco"] = RT.clean_arm_weights(body, arm)
      return emp, arm, rep
    except Exception as ex:  # marcos não batem (corpo pouco humano): cai para o Manequim escalado
      log(f"fit falhou ({ex}); usando 'scale'")
      L.reset_rig("male", rig_name)
      rep["metodo"] = "scale (fallback)"
  # scale: Manequim inteiro escalado pela altura, pesos transferidos do Manny por superfície mais próxima.
  ref_arm = L.armature_of("male")
  ref_emp = bpy.data.objects[L.GENDERS["male"]["rig_empty"]]
  mn, mx = L.world_bbox([ref_mesh])
  k = cfg["height"] / max(mx.z - mn.z, 1e-6)
  ref_emp.scale = ref_emp.scale * k
  bpy.context.view_layer.update()
  emp = ref_emp
  emp.name = rig_name
  arm = ref_arm
  arm.data.name = rig_name + "_Skeleton"
  L.transfer_weights(body, ref_mesh, arm)
  rep["escala_manequim"] = round(k, 4)
  for o in list(bpy.data.objects):  # LODs do Manny saem do arquivo final
    if o.type == 'MESH' and o.name.startswith("SKM_Manny"):
      bpy.data.objects.remove(o, do_unlink=True)
  return emp, arm, rep


# ---------------------------------------------------------------- etapas

def fill_unweighted(body, arm):
  """Vértices sem peso (ilhas soltas: joelheira, tiras de pano, adereços longe dos ossos) copiam os pesos do
  vértice com peso mais próximo; o resto só é normalizado. Sem isso eles ficam parados na pose de bind."""
  from mathutils.kdtree import KDTree
  me = body.data
  deform = {b.name for b in arm.data.bones if b.use_deform}
  gname = {g.index: g.name for g in body.vertex_groups}
  W = []
  for v in me.vertices:
    W.append({gname[g.group]: g.weight for g in v.groups if gname.get(g.group) in deform and g.weight > 1e-4})
  good = [i for i, w in enumerate(W) if sum(w.values()) >= 0.99]
  bad = [i for i, w in enumerate(W) if sum(w.values()) < 0.99]
  if not bad or not good:
    return 0
  kd = KDTree(len(good))
  for n, i in enumerate(good):
    kd.insert(me.vertices[i].co, n)
  kd.balance()
  mw = body.matrix_world
  filled = 0
  for i in bad:
    w = W[i]
    tot = sum(w.values())
    if tot < 0.25:  # quase nada: herda do vizinho com peso
      _, n, _ = kd.find(me.vertices[i].co)
      w = dict(W[good[n]])
      filled += 1
    tot = sum(w.values())
    for g in list(body.vertex_groups):
      if g.name in deform:
        g.remove([i])
    for name, val in w.items():
      vg = body.vertex_groups.get(name) or body.vertex_groups.new(name=name)
      vg.add([i], val / tot, 'REPLACE')
  log(f"pesos: {filled} vértice(s) herdaram do vizinho, {len(bad) - filled} normalizado(s)")
  return {"herdaram": filled, "normalizados": len(bad) - filled}


def orient_prop(o, spec):
  """Leva a peça para o referencial da pegada (GUIA_MODO_COMBATE_UE561.md §2.0, igual às armas dos jogadores):
  pivô na pegada, +X do cabo para a cabeça, +Y para o fio (o lado mais largo da lâmina), Z = X × Y.
  Escudo: topo em +X, face externa (-Y da origem, de frente) em -Z, pivô no centro das costas.
  Sem grip/shield: só centraliza a origem (comportamento antigo)."""
  V = verts_np(o)
  mn, mx = V.min(0), V.max(0)
  if spec.get("shield"):
    X, Z = Vector((0, 0, 1)), Vector((0, 1, 0))
    Y = Z.cross(X)
    p = Vector(((mn[0] + mx[0]) / 2, mx[1], (mn[2] + mx[2]) / 2))
  elif "grip" in spec:
    ln = mx[2] - mn[2]
    zg = mn[2] + spec["grip"] * ln
    near = V[np.abs(V[:, 2] - zg) <= max(0.03 * ln, 0.01)]
    cx, cy = (near[:, 0].mean(), near[:, 1].mean()) if len(near) else ((mn[0] + mx[0]) / 2, (mn[1] + mx[1]) / 2)
    p = Vector((cx, cy, zg))
    X = Vector((0, 0, 1 if spec.get("head", "up") == "up" else -1))
    Y = Vector((1, 0, 0)) if (mx[0] - mn[0]) >= (mx[1] - mn[1]) else Vector((0, 1, 0))
    Z = X.cross(Y)
  else:
    only(o)
    bpy.ops.object.origin_set(type='ORIGIN_GEOMETRY', center='BOUNDS')
    return
  R = Matrix((X, Y, Z))  # mundo -> peça (linhas = eixos da peça)
  M = R.to_4x4() @ Matrix.Translation(-p)
  o.matrix_world = Matrix.Identity(4)
  o.data.transform(M)
  o.data.update()
  log(f"peça {o.name}: pegada em {tuple(round(c, 3) for c in p)}, comprimento {o.dimensions.x:.2f} m")


def stage_textures(key, cfg):
  """Texturas do material do corpo (padrão glTF) para o UE: T_<Nome>_BC (sRGB), _ORM (R=1, G=rugosidade,
  B=metal) e _N (normal OpenGL; o import no UE inverte o verde)."""
  d = out_dir(key, os.path.join("export", "textures"))
  body = next(o for o in bpy.data.objects if o.type == 'MESH' and o.name.endswith("_Body"))
  mat = body.active_material
  imgs = {}
  for n in mat.node_tree.nodes:
    if n.type != 'TEX_IMAGE' or not n.image:
      continue
    for l in n.outputs["Color"].links:
      t = l.to_node
      if t.type == 'BSDF_PRINCIPLED' and l.to_socket.name == "Base Color":
        imgs["BC"] = n.image
      elif t.type == 'SEPARATE_COLOR':
        imgs["MR"] = n.image
      elif t.type == 'NORMAL_MAP':
        imgs["N"] = n.image
  out = {}
  for kind, img in imgs.items():
    w, h = img.size
    px = np.empty(w * h * 4, dtype=np.float32)
    img.pixels.foreach_get(px)
    px = px.reshape(-1, 4)
    if kind == "MR":
      kind, px = "ORM", np.stack([np.ones(len(px), np.float32), px[:, 1], px[:, 2], np.ones(len(px), np.float32)], 1)
    else:
      px[:, 3] = 1.0
    name = f"T_{cfg['name']}_{kind}"
    im = bpy.data.images.new(name, w, h, alpha=False)
    im.colorspace_settings.name = "sRGB" if kind == "BC" else "Non-Color"
    im.pixels.foreach_set(px.ravel())
    im.filepath_raw = os.path.join(d, name + ".png")
    im.file_format = 'PNG'
    im.save()
    out[kind] = im.filepath_raw
  log("textures:", json.dumps(out, ensure_ascii=False))
  return out


def stage_rig(key, cfg, src):
  import_source(src)
  body, props = prep(key, cfg)
  if cfg["kind"] == "quadruped":
    emp, arm, rep = rig_quadruped(key, cfg, body)
  else:
    emp, arm, rep = rig_humanoid(key, cfg, body)
  body = next(o for o in bpy.data.objects if o.type == 'MESH' and o.parent == arm)
  body.name = body.data.name = f"{cfg['name']}_Body"
  rep["preenchidos"] = fill_unweighted(body, arm)
  # peças rígidas no referencial da pegada (mesma convenção das armas dos jogadores; ajuste fino no Manager)
  specs = {_prop_spec(v)["part"]: _prop_spec(v) for v in cfg.get("props", {}).values()}
  for part, o in props.items():
    orient_prop(o, specs.get(part, {}))
  path = os.path.join(out_dir(key, ""), f"{key}_rig.blend")
  bpy.ops.wm.save_as_mainfile(filepath=path)
  rep["arquivo"] = path
  log("rig:", json.dumps(rep, ensure_ascii=False, default=str))
  return rep


def _arm():
  return next(o for o in bpy.data.objects if o.type == 'ARMATURE' and not o.name.startswith("REF"))


# Poses de teste em eixos do MUNDO (o eixo local do Manequim não é intuitivo: o X da coxa corre ao longo da
# perna). X = lateral (graus negativos levam a pata/perna para a frente, -Y), Z = vertical (virar), Y = frente.
X, Y, Z = (1, 0, 0), (0, 1, 0), (0, 0, 1)
QA_POSES = {
  "quadruped": [
    ("passo", [("upperarm_l", X, -30), ("upperarm_r", X, 25), ("thigh_l", X, 25), ("thigh_r", X, -30),
               ("lowerarm_l", X, 35), ("calf_r", X, -30)]),
    ("cabeca", [("neck_01", X, 20), ("neck_02", Z, 25), ("head", Z, 15), ("jaw", X, 25)]),
    ("cauda", [("tail_01", Z, 20), ("tail_02", Z, 20), ("tail_03", X, -15), ("tail_04", Z, 25)]),
    ("bote", [("spine_03", X, -10), ("upperarm_l", X, -40), ("upperarm_r", X, -40), ("thigh_l", X, 30),
              ("thigh_r", X, 30)]),
  ],
  "humanoid": [
    ("passo", [("thigh_l", X, -35), ("thigh_r", X, 25), ("calf_l", X, 45)]),
    ("bracos", [("upperarm_l", Y, -50), ("upperarm_r", Y, 50), ("lowerarm_l", Z, 60)]),
    ("tronco", [("spine_03", X, -20), ("neck_01", Z, 25), ("head", X, -15)]),
  ],
}


def rot_world(arm, name, axis, deg):
  """Gira o osso (e os filhos) em torno de um eixo do mundo que passa pela cabeça dele."""
  bpy.context.view_layer.update()
  pb = arm.pose.bones.get(name)
  if pb is None:
    return
  M = arm.matrix_world
  h = M @ pb.head
  R = Matrix.Translation(h) @ Matrix.Rotation(math.radians(deg), 4, Vector(axis)) @ Matrix.Translation(-h)
  pb.matrix = M.inverted() @ R @ M @ pb.matrix
  bpy.context.view_layer.update()


def stage_qa(key, cfg):
  import umbra_char_lib as L
  arm = _arm()
  body = next(o for o in bpy.data.objects if o.type == 'MESH' and o.parent == arm)
  for o in bpy.data.objects:  # só o corpo no render: some o Manequim de referência (REF_*) e as peças soltas
    if o.type == 'MESH' and o is not body:
      o.hide_render = True
  d = out_dir(key, "qa")
  outs = L.qa_render(os.path.join(d, "repouso"), objs=[body], views=("front", "side"))
  for name, pose in QA_POSES[cfg["kind"]]:
    for pb in arm.pose.bones:
      pb.matrix_basis = Matrix.Identity(4)
    for b, axis, deg in pose:  # pais antes dos filhos (ordem da lista)
      rot_world(arm, b, axis, deg)
    outs += L.qa_render(os.path.join(d, name), objs=[body], views=("side", "front"))
  for pb in arm.pose.bones:
    pb.matrix_basis = Matrix.Identity(4)
  # vértices sem peso
  unw = sum(1 for v in body.data.vertices if sum(g.weight for g in v.groups) < 0.99)
  log("qa:", json.dumps({"imagens": len(outs), "pasta": d, "sem_peso": unw}, ensure_ascii=False))
  return outs


def stage_export(key, cfg):
  import umbra_char_lib as L
  arm = _arm()
  body = next(o for o in bpy.data.objects if o.type == 'MESH' and o.parent == arm)
  d = out_dir(key, "export")
  path = os.path.join(d, f"SK_{cfg['name']}.fbx")
  L.export_fbx_ue(arm, [body], path)
  rep = {"esqueletica": path, "ida_e_volta": L.roundtrip_check(path, arm, body), "pecas": []}
  for o in bpy.data.objects:
    if o.type == 'MESH' and o.parent is None and o.name.startswith(cfg["name"] + "_") and o is not body:
      only(o)
      p = os.path.join(d, f"SM_{o.name}.fbx")
      bpy.ops.export_scene.fbx(filepath=p, use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                               apply_scale_options='FBX_SCALE_NONE', axis_forward='-Z', axis_up='Y',
                               mesh_smooth_type='FACE', use_tspace=True)
      rep["pecas"].append(p)
  log("export:", json.dumps(rep, ensure_ascii=False))
  return rep


# ---------------------------------------------------------------- teste sem modelo

def build_test_hound(path):
  """Cão procedural (skin modifier sobre um esqueleto de arestas): valida rig, pesos, QA e export."""
  bpy.ops.wm.read_factory_settings(use_empty=True)
  bm = bmesh.new()
  pts = {
    "tail_end": (0, 0.95, 0.55), "hip": (0, 0.35, 0.62), "mid": (0, 0.0, 0.66), "chest": (0, -0.35, 0.66),
    "neck": (0, -0.55, 0.85), "head": (0, -0.75, 0.88), "nose": (0, -0.98, 0.80),
  }
  for s, x in (("l", 0.13), ("r", -0.13)):
    pts.update({f"fs{s}": (x, -0.35, 0.55), f"fe{s}": (x, -0.33, 0.32), f"fw{s}": (x, -0.36, 0.08),
                f"fp{s}": (x, -0.42, 0.01), f"bs{s}": (x, 0.35, 0.55), f"bk{s}": (x, 0.28, 0.32),
                f"bh{s}": (x, 0.42, 0.14), f"bp{s}": (x, 0.36, 0.01)})
  bm.free()
  edges = [("tail_end", "hip", 0.03, 0.07), ("hip", "mid", 0.12, 0.12), ("mid", "chest", 0.12, 0.13),
           ("chest", "neck", 0.11, 0.08), ("neck", "head", 0.08, 0.08), ("head", "nose", 0.08, 0.04)]
  for s in ("l", "r"):
    edges += [("chest", f"fs{s}", 0.09, 0.06), (f"fs{s}", f"fe{s}", 0.06, 0.045), (f"fe{s}", f"fw{s}", 0.045, 0.035),
              (f"fw{s}", f"fp{s}", 0.035, 0.035), ("hip", f"bs{s}", 0.09, 0.065), (f"bs{s}", f"bk{s}", 0.065, 0.045),
              (f"bk{s}", f"bh{s}", 0.045, 0.035), (f"bh{s}", f"bp{s}", 0.035, 0.035)]
  # metaballs ao longo de cada segmento: uma malha só, conectada (o skin modifier deixa patas soltas)
  mb = bpy.data.metaballs.new("TestHoundMB")
  mb.resolution = 0.025
  mb.render_resolution = 0.025
  for a, b, ra, rb in edges:
    pa, pb = Vector(pts[a]), Vector(pts[b])
    n = max(2, int((pb - pa).length / 0.03))
    for i in range(n + 1):
      t = i / n
      el = mb.elements.new()
      el.co = pa.lerp(pb, t)
      el.radius = ra + (rb - ra) * t
  mob = bpy.data.objects.new("TestHoundMB", mb)
  bpy.context.scene.collection.objects.link(mob)
  only(mob)
  bpy.ops.object.convert(target='MESH')
  ob = bpy.context.view_layer.objects.active
  ob.name = "TestHound"
  bpy.ops.wm.save_as_mainfile(filepath=path)
  return path


def run_test():
  d = out_dir("_test", "src")
  src = build_test_hound(os.path.join(d, "test_hound.blend"))
  cfg = {"name": "TestHound", "kind": "quadruped", "height": 0.80, "props": {}}
  rep = stage_rig("_test", cfg, src)
  bpy.ops.wm.open_mainfile(filepath=rep["arquivo"])
  stage_qa("_test", cfg)
  stage_export("_test", cfg)
  # humanoide: o próprio Manny como "modelo", pelo método scale
  import umbra_char_lib as L
  bpy.ops.wm.read_factory_settings(use_empty=True)
  bpy.ops.import_scene.fbx(filepath=L.MANNY_FBX)
  keep = bpy.data.objects.get("SKM_Manny_Simple_LOD1")
  for o in list(bpy.data.objects):
    if o is not keep:
      bpy.data.objects.remove(o, do_unlink=True)
  keep.parent = None
  hsrc = os.path.join(d, "test_humanoid.blend")
  bpy.ops.wm.save_as_mainfile(filepath=hsrc)
  hcfg = {"name": "TestHumanoid", "kind": "humanoid", "height": 1.85, "method": "scale", "props": {}}
  rep2 = stage_rig("_test_h", hcfg, hsrc)
  bpy.ops.wm.open_mainfile(filepath=rep2["arquivo"])
  stage_qa("_test_h", hcfg)
  stage_export("_test_h", hcfg)


def main():
  argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
  if not argv:
    raise SystemExit("uso: -- <chave> rig|qa|export [--src arquivo] | -- _test")
  key = argv[0]
  if key == "_test":
    run_test()
    return
  cfg = ENEMIES[key]
  stage = argv[1] if len(argv) > 1 else "rig"
  if stage == "rig":
    src = argv[argv.index("--src") + 1] if "--src" in argv else None
    if not src:
      sd = os.path.join(ART, key, "src")
      cands = [f for f in os.listdir(sd) if f.lower().endswith((".glb", ".gltf", ".fbx", ".blend"))]
      if not cands:
        raise SystemExit(f"nenhum modelo em {sd}")
      src = os.path.join(sd, sorted(cands)[0])
    stage_rig(key, cfg, src)
  elif stage == "qa":
    stage_qa(key, cfg)
  elif stage == "export":
    stage_export(key, cfg)
  elif stage == "textures":
    stage_textures(key, cfg)
  else:
    raise SystemExit(f"etapa desconhecida: {stage}")


if __name__ == "__main__":
  main()
