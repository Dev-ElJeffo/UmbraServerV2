# umbra_char_lib.py — pipeline de personagens (Blender 5.2) para UE 5.6.1
#
# Uso em background:
#   blender.exe -b <arquivo.blend> --python-expr "import sys; sys.path.insert(0, r'D:/UmbraServerV2/tools/blender'); import umbra_char_lib as L; ..."
# Ver docs_main/GUIA_PIPELINE_PERSONAGENS_UE561.md.
#
# Convenções:
# - Esqueleto = Manequim UE5 (`root`, 88 ossos), filho do empty `SKM_*_Simple` (escala 0.01),
#   igual ao fluxo de animação já validado (ANIMACOES_BARBARIAN_F_PROMPTS.md).
# - Metros na cena, frente do personagem para -Y, pés em Z = 0.
# - Slots de material do body: Torso, Arms, Hands, Legs, Feet (hide_body_slots).

import math
import os

import bpy
import bmesh
from mathutils import Matrix, Quaternion, Vector

ART_ROOT = r"D:/UmbraArt/characters"
BASEMESH_BLEND = ART_ROOT + "/_basemesh/Basemeshes_01.blend"
QUINN_BLEND = r"C:/Users/Jeff O mestre/Downloads/Quinn_Base_to_animate.blend"
MANNY_FBX = ART_ROOT + "/_basemesh/SKM_Manny_Simple.FBX"

BODY_SLOTS = ("Torso", "Arms", "Hands", "Legs", "Feet")

GENDERS = {
  "female": {"basemesh": "Female_Female_Body001_0", "rig_empty": "SKM_Quinn_Simple", "ref_mesh": "SKM_Quinn_Simple_LOD2"},
  "male": {"basemesh": "Male_Male_Body001_0", "rig_empty": "SKM_Manny_Simple", "ref_mesh": "SKM_Manny_Simple_LOD1"},
}


# ---------------------------------------------------------------- utilidades

def ensure_collection(name, parent=None):
  col = bpy.data.collections.get(name)
  if col is None:
    col = bpy.data.collections.new(name)
    (parent or bpy.context.scene.collection).children.link(col)
  return col


def move_to_collection(obj, col):
  for c in list(obj.users_collection):
    c.objects.unlink(obj)
  col.objects.link(obj)


def world_bbox(objs):
  pts = [o.matrix_world @ Vector(c) for o in objs for c in o.bound_box]
  mn = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
  mx = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
  return mn, mx


def tri_count(obj):
  return sum(len(p.vertices) - 2 for p in obj.data.polygons)


def armature_of(gender):
  emp = bpy.data.objects[GENDERS[gender]["rig_empty"]]
  return next(o for o in emp.children_recursive if o.type == 'ARMATURE')


def bone_world(arm, name, tail=False):
  b = arm.data.bones[name]
  return arm.matrix_world @ (b.tail_local if tail else b.head_local)


# ---------------------------------------------------------------- etapa 0: base

def append_objects(blend, names):
  with bpy.data.libraries.load(blend, link=False) as (src, dst):
    dst.objects = [n for n in src.objects if n in names]
  out = []
  for o in dst.objects:
    if o is not None:
      out.append(o)
  return out


def build_base(gender):
  """Monta a cena base: rig do manequim (referência) + corpo do Par A limpo."""
  g = GENDERS[gender]
  bpy.ops.wm.read_factory_settings(use_empty=True)
  sc = bpy.context.scene
  sc.unit_settings.system = 'METRIC'
  sc.unit_settings.scale_length = 1.0
  ref_col = ensure_collection("REF_Mannequin")
  body_col = ensure_collection("BODY")

  if gender == "female":
    names = [g["rig_empty"], "SKM_Quinn_Simple_LodGroup", "root", g["ref_mesh"]]
    objs = append_objects(QUINN_BLEND, names)
    for o in objs:
      ref_col.objects.link(o)
  else:
    bpy.ops.import_scene.fbx(filepath=MANNY_FBX)
    for o in list(bpy.context.selected_objects):
      move_to_collection(o, ref_col)
    for n in ("SKM_Manny_Simple_LOD0", "SKM_Manny_Simple_LOD2"):
      o = bpy.data.objects.get(n)
      if o:
        bpy.data.objects.remove(o, do_unlink=True)

  arm = armature_of(gender)
  arm.animation_data_clear()
  for pb in arm.pose.bones:
    pb.location = (0, 0, 0)
    pb.rotation_quaternion = (1, 0, 0, 0)
    pb.rotation_euler = (0, 0, 0)
    pb.scale = (1, 1, 1)

  body = append_objects(BASEMESH_BLEND, [g["basemesh"]])[0]
  body_col.objects.link(body)
  body.name = "BODY_" + gender
  body.data.name = body.name
  # aplica transformações e põe pés em Z=0, centro em X=0, alinhado em Y ao pelvis do rig
  bpy.ops.object.select_all(action='DESELECT')
  body.select_set(True)
  bpy.context.view_layer.objects.active = body
  bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
  body["clean_stats"] = str(clean_body(body))
  mn, mx = world_bbox([body])
  pelvis = bone_world(arm, "pelvis")
  body.location -= Vector(((mn.x + mx.x) / 2, 0, mn.z))
  bpy.context.view_layer.update()
  # Y: alinhar o centro do quadril (fatia na altura do pelvis) ao pelvis do rig
  cy = slice_center(body, pelvis.z)
  if cy is not None:
    body.location.y += pelvis.y - cy.y
  bpy.ops.object.transform_apply(location=True, rotation=False, scale=False)
  return body, arm


def _islands(bm):
  """Componentes conectados (por aresta) — lista de listas de BMVert."""
  bm.verts.ensure_lookup_table()
  seen = set()
  comps = []
  for v in bm.verts:
    if v.index in seen:
      continue
    stack = [v]
    seen.add(v.index)
    comp = []
    while stack:
      x = stack.pop()
      comp.append(x)
      for e in x.link_edges:
        y = e.other_vert(x)
        if y.index not in seen:
          seen.add(y.index)
          stack.append(y)
    comps.append(comp)
  return comps


def clean_body(obj, merge_dist=1e-5):
  """Marca a ilha da cabeça (atributo de face `is_head`), funde as costuras do glTF,
  converte tris→quads e deixa o shading suave. Retorna estatísticas."""
  me = obj.data
  bm = bmesh.new()
  bm.from_mesh(me)
  comps = _islands(bm)
  mw = obj.matrix_world
  head = max(comps, key=lambda c: min((mw @ v.co).z for v in c))  # ilha cujo ponto mais baixo é o mais alto
  head_idx = {v.index for v in head}
  lay = bm.faces.layers.int.get("is_head") or bm.faces.layers.int.new("is_head")
  for f in bm.faces:
    f[lay] = 1 if all(v.index in head_idx for v in f.verts) else 0
  before = len(bm.verts)
  bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=merge_dist)
  merged = before - len(bm.verts)
  # tris→quads respeitando a costura da cabeça (não junta face de cabeça com face de corpo)
  for val in (0, 1):
    faces = [f for f in bm.faces if f[lay] == val and len(f.verts) == 3]
    bmesh.ops.join_triangles(bm, faces=faces, angle_face_threshold=math.radians(40),
                             angle_shape_threshold=math.radians(40), cmp_seam=True, cmp_uvs=True)
  bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
  islands = len(_islands(bm))
  bound = sum(1 for e in bm.edges if e.is_boundary)
  quads = sum(1 for f in bm.faces if len(f.verts) == 4)
  bm.to_mesh(me)
  bm.free()
  for p in me.polygons:
    p.use_smooth = True
  return {"merged": merged, "islands": islands, "boundary_edges": bound, "quads": quads, "faces": len(me.polygons)}


def split_head(body, head_name):
  """Separa as faces `is_head` num objeto próprio. A costura do pescoço fica idêntica nos dois lados
  e as normais da borda são copiadas da malha unida (sem vinco de luz no encaixe)."""
  ref = body.copy()
  ref.data = body.data.copy()
  ref.name = "_TMP_normals_ref"
  bpy.context.scene.collection.objects.link(ref)
  bpy.ops.object.select_all(action='DESELECT')
  bpy.context.view_layer.objects.active = body
  body.select_set(True)
  bpy.context.tool_settings.mesh_select_mode = (False, False, True)
  bpy.ops.object.mode_set(mode='EDIT')
  bm = bmesh.from_edit_mesh(body.data)
  lay = bm.faces.layers.int.get("is_head")
  for v in bm.verts:
    v.select = False
  for e in bm.edges:
    e.select = False
  for f in bm.faces:
    f.select = bool(lay is not None and f[lay] == 1)
  bm.select_flush_mode()
  bmesh.update_edit_mesh(body.data)
  bpy.ops.mesh.separate(type='SELECTED')
  bpy.ops.object.mode_set(mode='OBJECT')
  head = next(o for o in bpy.context.selected_objects if o is not body)
  head.name = head_name
  head.data.name = head_name
  for ob in (body, head):
    # vértices da borda recebem a normal da malha unida
    vg = ob.vertex_groups.new(name="_seam")
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    idx = [v.index for v in bm.verts if v.is_boundary]
    bm.free()
    vg.add(idx, 1.0, 'REPLACE')
    mod = ob.modifiers.new("seam_normals", 'DATA_TRANSFER')
    mod.object = ref
    mod.use_loop_data = True
    mod.data_types_loops = {'CUSTOM_NORMAL'}
    mod.loop_mapping = 'NEAREST_POLYNOR'
    mod.vertex_group = vg.name
    bpy.context.view_layer.objects.active = ob
    # o modificador precisa ser o primeiro da pilha (antes do Armature) para aplicar só ele
    while ob.modifiers[0] != mod:
      bpy.ops.object.modifier_move_up(modifier=mod.name)
    bpy.ops.object.modifier_apply(modifier=mod.name)
    seam = ob.vertex_groups.get("_seam")
    if seam is not None:
      ob.vertex_groups.remove(seam)
  bpy.data.objects.remove(ref, do_unlink=True)
  return head


def slice_center(obj, z, band=0.01, x_min=None, x_max=None):
  mw = obj.matrix_world
  pts = []
  for v in obj.data.vertices:
    p = mw @ v.co
    if abs(p.z - z) <= band and (x_min is None or p.x >= x_min) and (x_max is None or p.x <= x_max):
      pts.append(p)
  if not pts:
    return None
  return sum(pts, Vector()) / len(pts)


def mesh_landmarks(obj):
  """Medidas simples do corpo (metros) para comparar com o manequim."""
  mn, mx = world_bbox([obj])
  mw = obj.matrix_world
  vs = [mw @ v.co for v in obj.data.vertices]
  h = mx.z - mn.z
  # entreperna: menor Z com vértices dos dois lados conectados — aproximação: na faixa central |x|<1.5cm, o menor z acima de 30% da altura
  center = [p.z for p in vs if abs(p.x) < 0.015 and p.z > mn.z + 0.3 * h]
  crotch = min(center) if center else None
  # ombro: maior |x| na faixa 78–84% da altura (deltoide)
  band = [abs(p.x) for p in vs if 0.78 * h < p.z - mn.z < 0.84 * h]
  shoulder_half = max(band) if band else None
  # alcance do braço: ponto mais lateral (ponta dos dedos)
  tip = max(vs, key=lambda p: p.x)
  return {
    "height": round(h, 3),
    "crotch_z": round(crotch, 3) if crotch else None,
    "shoulder_half_w": round(shoulder_half, 3) if shoulder_half else None,
    "finger_tip": [round(c, 3) for c in tip],
  }


def rig_landmarks(arm):
  P = lambda n: [round(c, 3) for c in bone_world(arm, n)]
  return {n: P(n) for n in ("pelvis", "thigh_l", "calf_l", "foot_l", "ball_l", "clavicle_l", "upperarm_l", "lowerarm_l",
                            "hand_l", "middle_03_l", "neck_01", "head")}


# ---------------------------------------------------------------- etapa 3: rig (ajuste do esqueleto ao corpo)
#
# O esqueleto do manequim (nomes/hierarquia/eixos) é copiado e cada articulação é
# reposicionada no corpo novo:
#   - tronco/pescoço/cabeça/pernas: altura mapeada por marcos (chão, entreperna, topo)
#     e posição no plano pelo centro da fatia da malha + offset relativo do manequim;
#   - braço: parâmetro ao longo do eixo ombro→ponta do dedo médio;
#   - mão/dedos: transformação rígida (com escala) alinhando punho→ponta e normal da palma.

import numpy as np


def _verts_np(obj):
  mw = np.array(obj.matrix_world)
  co = np.empty(len(obj.data.vertices) * 3)
  obj.data.vertices.foreach_get("co", co)
  co = co.reshape(-1, 3)
  return co @ mw[:3, :3].T + mw[:3, 3]


def _landmarks_np(V, side):
  """Marcos do corpo no lado `side` (+1 = _l/+X, -1 = _r/-X)."""
  zmin, zmax = V[:, 2].min(), V[:, 2].max()
  h = zmax - zmin
  c = V[(np.abs(V[:, 0]) < 0.015) & (V[:, 2] > zmin + 0.3 * h)]
  crotch = c[:, 2].min()
  band = V[(V[:, 2] - zmin > 0.78 * h) & (V[:, 2] - zmin < 0.84 * h)]
  sh = np.abs(band[:, 0]).max()
  foot = V[(V[:, 0] * side > 0.02) & (V[:, 2] < zmin + 0.1)]
  hand = V[(V[:, 0] * side > sh) & (V[:, 2] > zmin + 0.4 * h)]
  return {"floor": zmin, "top": zmax, "crotch": crotch, "sh": sh,
          "heel": foot[:, 1].max(), "toe": foot[:, 1].min(), "hand_zmin": hand[:, 2].min()}


def _map_z(z, LQ, LB):
  """Mapeia altura do manequim para o corpo novo (linear por trechos)."""
  kq = [LQ["floor"], LQ["crotch"], LQ["top"]]
  kb = [LB["floor"], LB["crotch"], LB["top"]]
  return float(np.interp(z, kq, kb, left=None, right=None)) if kq[0] <= z <= kq[2] else (
    kb[0] + (z - kq[0]) * (kb[1] - kb[0]) / (kq[1] - kq[0]) if z < kq[0] else kb[2] + (z - kq[2]))


def _edges_np(obj):
  ev = np.empty(len(obj.data.edges) * 2, dtype=np.int64)
  obj.data.edges.foreach_get("vertices", ev)
  return ev.reshape(-1, 2)


def _section(V, E, p, d):
  """Pontos de interseção do plano (ponto p, normal d) com as arestas da malha."""
  s = (V - p) @ d
  a, b = E[:, 0], E[:, 1]
  m = (s[a] * s[b]) < 0
  a, b = a[m], b[m]
  t = s[a] / (s[a] - s[b])
  return V[a] + (V[b] - V[a]) * t[:, None]


def _slice(V, E, z, xmin, xmax):
  S = _section(V, E, np.array([0.0, 0.0, z]), np.array([0.0, 0.0, 1.0]))
  S = S[(S[:, 0] >= xmin) & (S[:, 0] <= xmax)]
  if len(S) < 3:
    return None
  return S.min(0), S.max(0), S.mean(0)


def _plane_slice(V, E, p, d, radius):
  """Centro do corte (plano p, normal d) restrito a `radius` de p."""
  S = _section(V, E, p, d)
  S = S[np.linalg.norm(S - p, axis=1) < radius]
  return S.mean(0) if len(S) >= 3 else None


def _adjacency(obj):
  n = len(obj.data.vertices)
  ev = np.empty(len(obj.data.edges) * 2, dtype=np.int64)
  obj.data.edges.foreach_get("vertices", ev)
  ev = ev.reshape(-1, 2)
  adj = [[] for _ in range(n)]
  for a, b in ev.tolist():
    adj[a].append(b)
    adj[b].append(a)
  # solda virtual: vértices duplicados na mesma posição (costuras de UV/normal do FBX/glTF)
  co = np.empty(n * 3)
  obj.data.vertices.foreach_get("co", co)
  keys = np.round(co.reshape(-1, 3) / 1e-4).astype(np.int64)
  groups = {}
  for i, k in enumerate(map(tuple, keys)):
    groups.setdefault(k, []).append(i)
  for g in groups.values():
    if len(g) > 1:
      union = set()
      for i in g:
        union.update(adj[i])
      union.update(g)
      for i in g:
        adj[i] = [j for j in union if j != i]
  return adj


def _finger_axes(V, adj, wrist, elbow, side):
  """Encontra as 5 pontas de dedo e o eixo (curva de centros) de cada dedo, da ponta ao punho.
  Retorna {dedo: (axis_pts [N,3], s_norm [N])}, s_norm = distância geodésica da ponta / total."""
  import heapq
  dF = wrist - elbow
  dF = dF / np.linalg.norm(dF)
  rel = V - wrist
  t = rel @ dF
  sel = np.where((t > -0.006) & (np.linalg.norm(rel, axis=1) < 0.25) & (V[:, 0] * side > 0.0))[0]
  inset = set(sel.tolist())
  g = {}
  prev = {}
  pq = []
  # sementes: anel do punho (não a coxa ao lado); faixa adaptativa para malhas low-poly
  dist_w = np.linalg.norm(rel, axis=1)
  for band in (0.006, 0.01, 0.015, 0.02, 0.03):
    seeds = [int(i) for i in np.where((np.abs(t) < band) & (dist_w < 0.06))[0]]
    if len(seeds) >= 4:
      break
  inset.update(seeds)
  for i in seeds:
    g[i] = 0.0
    prev[i] = -1
    heapq.heappush(pq, (0.0, i))
  while pq:
    d, i = heapq.heappop(pq)
    if d > g.get(i, 1e9):
      continue
    for j in adj[i]:
      if j not in inset:
        continue
      nd = d + float(np.linalg.norm(V[i] - V[j]))
      if nd < g.get(j, 1e9):
        g[j] = nd
        prev[j] = i
        heapq.heappush(pq, (nd, j))
  # pontas = 5 picos de maior proeminência da distância geodésica (varre de cima para baixo unindo
  # regiões; quando duas se encontram, o pico menor fecha com proeminência = pico − nível do encontro).
  # Ponta de dedo grossa tem vários máximos locais, mas só um com proeminência de dedo.
  root, peak, prom = {}, {}, {}
  def find(x):
    while root[x] != x:
      root[x] = root[root[x]]
      x = root[x]
    return x
  for i in sorted(g, key=lambda k: -g[k]):
    root[i] = i
    peak[i] = i
    for j in adj[i]:
      if j not in root:
        continue
      a, b = find(i), find(j)
      if a == b:
        continue
      if g[peak[a]] < g[peak[b]]:
        a, b = b, a
      prom[peak[b]] = g[peak[b]] - g[i]
      root[b] = a
  for r in {find(i) for i in root}:
    prom[peak[r]] = g[peak[r]]
  gmax = max(g.values())
  tips = sorted((i for i in prom if g[i] > 0.45 * gmax and prom[i] > 0.015), key=lambda i: -prom[i])[:5]
  if len(tips) < 5:
    return None
  # polegar: os pontos médios dos quatro dedos ficam numa fileira (linha dos nós); o do polegar
  # fica fora dela. Polegar = candidato cuja remoção deixa os outros quatro mais alinhados.
  def path_of(tp):
    p, k = [], tp
    while k != -1:
      p.append(k)
      k = prev[k]
    return p
  mid = {}
  for tp in tips:
    p = path_of(tp)
    mid[tp] = V[p[int(len(p) * 0.45)]]
  def line_residual(pts):
    P = np.array(pts)
    c = P.mean(0)
    u = np.linalg.svd(P - c)[2][0]
    r = (P - c) - np.outer((P - c) @ u, u)
    return float((r * r).sum())
  # Duas medidas (meio do dedo e ponta): em mão fechada com polegar à frente o meio confunde o polegar
  # com o mínimo. Vale a mais decisiva (maior folga entre o 1º e o 2º candidato).
  best = None
  for at in (mid, {tp: V[tp] for tp in tips}):
    res = {tp: line_residual([at[o] for o in tips if o != tp]) for tp in tips}
    a, b = sorted(tips, key=lambda t: res[t])[:2]
    ratio = res[a] / max(res[b], 1e-12)
    if best is None or ratio < best[0]:
      best = (ratio, a)
  thumb = best[1]
  four = [i for i in tips if i != thumb]
  P = np.array([V[i] for i in four])
  c = P.mean(0)
  u = np.linalg.svd(P - c)[2][0]
  four.sort(key=lambda i: (V[i] - c) @ u)
  # indicador = extremo da fileira mais perto da PONTA do polegar
  if np.linalg.norm(V[four[0]] - V[thumb]) > np.linalg.norm(V[four[-1]] - V[thumb]):
    four.reverse()
  names = {"thumb": thumb, "index": four[0], "middle": four[1], "ring": four[2], "pinky": four[3]}
  gi = np.array([g.get(i, np.nan) for i in range(len(V))])
  out = {}
  for f, tip in names.items():
    path = []
    k = tip
    while k != -1:
      path.append(k)
      k = prev[k]
    pts, ss = [], []
    for k in path:
      ring = np.where((np.abs(gi - gi[k]) < 0.0025) & (np.linalg.norm(V - V[k], axis=1) < 0.013))[0]
      pts.append(V[ring].mean(0) if len(ring) >= 3 else V[k])
      ss.append((g[tip] - g[k]) / g[tip])
    out[f] = (np.array(pts), np.array(ss))
  return out


def _axis_param(axis, p):
  pts, ss = axis
  i = int(np.argmin(np.linalg.norm(pts - p, axis=1)))
  return ss[i]


def _axis_point(axis, s):
  pts, ss = axis
  return np.array([np.interp(s, ss, pts[:, k]) for k in range(3)])


def _rot_between(a, b):
  return Vector(a).normalized().rotation_difference(Vector(b).normalized()).to_matrix()


def _frame(x, y):
  """Base ortonormal com eixo 1 = x e eixo 2 ~ y."""
  x = x / np.linalg.norm(x)
  y = y - x * (y @ x)
  y = y / np.linalg.norm(y)
  return np.column_stack([x, y, np.cross(x, y)])


LEG = ("thigh", "thigh_twist_01", "thigh_twist_02", "calf", "calf_twist_01", "calf_twist_02", "foot")
ARM = ("upperarm", "upperarm_twist_01", "upperarm_twist_02", "lowerarm", "lowerarm_twist_01", "lowerarm_twist_02")
TORSO = ("pelvis", "spine_01", "spine_02", "spine_03", "spine_04", "spine_05", "neck_01", "neck_02", "head",
         "center_of_mass", "interaction")


def _side_of(name):
  return 1 if name.endswith("_l") else (-1 if name.endswith("_r") else 0)


def _base_name(name):
  return name[:-2] if _side_of(name) else name


def _hand_frame(V, wrist, tip, side):
  d = tip - wrist
  L = np.linalg.norm(d)
  d = d / L
  rel = V - wrist
  t = rel @ d
  H = V[(t > -0.01) & (t < L + 0.005) & (np.linalg.norm(rel - np.outer(t, d), axis=1) < 0.09) & (V[:, 0] * side > 0.05)]
  C = H - H.mean(0)
  w, vecs = np.linalg.eigh(C.T @ C)
  n = vecs[:, 0]  # menor variância = normal da palma
  if n @ np.array([side, 0.0, 0.0]) < 0:  # normal apontando para fora do corpo
    n = -n
  return _frame(d, n), L


def fit_joints(ref_mesh, ref_arm, body):
  """Calcula as cabeças (mundo, metros) de todos os ossos do esqueleto novo."""
  VQ, VB = _verts_np(ref_mesh), _verts_np(body)
  adjQ, adjB = _adjacency(ref_mesh), _adjacency(body)
  EQ, EB = _edges_np(ref_mesh), _edges_np(body)
  Qh = {b.name: np.array(bone_world(ref_arm, b.name)) for b in ref_arm.data.bones}
  out = {}
  finger_report = {}
  fit_joints.report = finger_report
  for side in (1, -1):
    LQ, LB = _landmarks_np(VQ, side), _landmarks_np(VB, side)
    s_sh = LB["sh"] / LQ["sh"]
    sfx = "_l" if side > 0 else "_r"
    lo, hi = (0.0, 1.0) if side > 0 else (-1.0, 0.0)

    # pernas: z mapeado; xy = centro da fatia da perna + offset do manequim escalado
    for bn in LEG:
      n = bn + sfx
      q = Qh[n]
      zb = _map_z(q[2], LQ, LB)
      # faixa de x só da perna (corta a mão que pende ao lado do quadril, só na altura da mão)
      def leg_range(L, z):
        w = 0.9 * L["sh"] if z > L["hand_zmin"] - 0.02 else 1.0
        return (0.005, w) if side > 0 else (-w, -0.005)
      sq = _slice(VQ, EQ, q[2], *leg_range(LQ, q[2]))
      sb = _slice(VB, EB, zb, *leg_range(LB, zb))
      if sq is None or sb is None:
        out[n] = np.array([q[0] * s_sh, q[1], zb])
        continue
      size_q = np.maximum(sq[1] - sq[0], 1e-3)
      size_b = np.maximum(sb[1] - sb[0], 1e-3)
      off = (q - sq[2]) / size_q * size_b
      out[n] = np.array([sb[2][0] + off[0], sb[2][1] + off[1], zb])
    # tornozelo e bola do pé: y pela fração calcanhar→ponta (a fatia no tornozelo pega o peito do pé)
    for bn in ("foot", "ball"):
      n = bn + sfx
      q = Qh[n]
      f = (q[1] - LQ["heel"]) / (LQ["toe"] - LQ["heel"])
      x = out["foot" + sfx][0] + (q[0] - Qh["foot" + sfx][0]) if bn == "ball" else out[n][0]
      out[n] = np.array([x, LB["heel"] + f * (LB["toe"] - LB["heel"]), _map_z(q[2], LQ, LB)])

    # clavícula e ombro: x relativo à largura do ombro, z mapeado, y pela fatia do tronco
    for bn in ("clavicle", "upperarm"):
      n = bn + sfx
      q = Qh[n]
      zb = _map_z(q[2], LQ, LB)
      sq = _slice(VQ, EQ, q[2], -LQ["sh"] * 0.6, LQ["sh"] * 0.6)
      sb = _slice(VB, EB, zb, -LB["sh"] * 0.6, LB["sh"] * 0.6)
      fy = (q[1] - sq[0][1]) / max(sq[1][1] - sq[0][1], 1e-3)
      out[n] = np.array([q[0] * s_sh, sb[0][1] + fy * (sb[1][1] - sb[0][1]), zb])

    # braço: eixo ombro→ponta do dedo médio
    def tip_of(V, S, Lm):
      # só o braço: além da largura do ombro (corta quadril/coxa) e acima de 40% da altura
      h = Lm["top"] - Lm["floor"]
      m = (V[:, 0] * side > Lm["sh"]) & (V[:, 2] > Lm["floor"] + 0.4 * h)
      P = V[m]
      return P[np.argmax(np.linalg.norm(P - S, axis=1))]
    SQ, SB = Qh["upperarm" + sfx], out["upperarm" + sfx]
    TQ, TB = tip_of(VQ, SQ, LQ), tip_of(VB, SB, LB)
    dQ, dB = TQ - SQ, TB - SB
    LQa, LBa = np.linalg.norm(dQ), np.linalg.norm(dB)
    dQ, dB = dQ / LQa, dB / LBa
    R = np.array(_rot_between(dQ, dB))
    k = LBa / LQa
    for bn in ARM[1:] + ("hand",):
      n = bn + sfx
      q = Qh[n]
      t = (q - SQ) @ dQ
      perp = (q - SQ) - t * dQ
      guess = SB + dB * t * k + R @ perp * k
      cq = _plane_slice(VQ, EQ, SQ + dQ * t, dQ, 0.06)
      cb = _plane_slice(VB, EB, guess - R @ perp * k, dB, 0.06 * k)
      if cq is not None and cb is not None:
        guess = cb + R @ (q - cq) * k
      out[n] = guess
    # refino (não depende dos dedos dobrados): cotovelo no centro do corte; punho = corte mais
    # estreito perto do previsto; ossos de torção em frações fixas do manequim
    def unit(v):
      return v / max(np.linalg.norm(v), 1e-9)
    def section_center(p, d, r):
      S = _section(VB, EB, p, d)
      S = S[np.linalg.norm(S - p, axis=1) < r]
      if len(S) < 3:
        return None, None
      c = S.mean(0)
      return c, float(np.linalg.norm(S - c, axis=1).mean())
    up, el, wr = out["upperarm" + sfx], out["lowerarm" + sfx], out["hand" + sfx]
    c, _ = section_center(el, unit(wr - up), 0.07)
    if c is not None:
      el = c
    dfa = unit(wr - el)
    best = None
    for dt in np.arange(-0.06, 0.035, 0.004):
      c, rad = section_center(wr + dfa * dt, dfa, 0.06)
      if c is not None and (best is None or rad < best[1]):
        best = (c, rad)
    if best is not None:
      wr = best[0]
    out["lowerarm" + sfx], out["hand" + sfx] = el, wr
    for tb, (a, b) in (("upperarm_twist_01", ("upperarm", "lowerarm")), ("upperarm_twist_02", ("upperarm", "lowerarm")),
                       ("lowerarm_twist_01", ("lowerarm", "hand")), ("lowerarm_twist_02", ("lowerarm", "hand"))):
      n = tb + sfx
      qa, qb = Qh[a + sfx], Qh[b + sfx]
      f = float((Qh[n] - qa) @ (qb - qa) / max((qb - qa) @ (qb - qa), 1e-9))
      out[n] = out[a + sfx] + f * (out[b + sfx] - out[a + sfx])
    # mão: eixos dos dedos (geodésico); o referencial da mão vem das pontas identificadas
    # (punho→ponta do médio; mínimo→indicador), sem a ambiguidade de sinal do PCA
    axQ = _finger_axes(VQ, adjQ, Qh["hand" + sfx], Qh["lowerarm" + sfx], side)
    axB = _finger_axes(VB, adjB, out["hand" + sfx], out["lowerarm" + sfx], side)
    if axQ and axB:
      def frame_from_tips(wrist, ax):
        tip = {f: ax[f][0][0] for f in ax}
        return _frame(tip["middle"] - wrist, tip["index"] - tip["pinky"]), np.linalg.norm(tip["middle"] - wrist)
      FQ, LhQ = frame_from_tips(Qh["hand" + sfx], axQ)
      FB, LhB = frame_from_tips(out["hand" + sfx], axB)
      wq = Qh["hand" + sfx]
      tips_local = {f: [round(float(c), 3) for c in FB.T @ (axB[f][0][0] - out["hand" + sfx])] for f in axB}
      tips_local_q = {f: [round(float(c), 3) for c in FQ.T @ (axQ[f][0][0] - wq)] for f in axQ}
      finger_report[sfx] = {"tipsB": tips_local, "tipsQ": tips_local_q}
    else:
      FQ, LhQ = _hand_frame(VQ, Qh["hand" + sfx], TQ, side)
      FB, LhB = _hand_frame(VB, out["hand" + sfx], TB, side)
      finger_report[sfx] = "falhou (referencial por PCA)"
    M = FB @ FQ.T
    finger_report["M" + sfx] = M
    kh = LhB / LhQ
    for b in ref_arm.data.bones[("hand" + sfx)].children_recursive:
      q = Qh[b.name]
      out[b.name] = out["hand" + sfx] + M @ (q - Qh["hand" + sfx]) * kh
    # dedos: falanges na mesma fração (ponta→punho) do eixo, medida no manequim
    if axQ and axB:
      for f in ("thumb", "index", "middle", "ring", "pinky"):
        for i in ((2, 3) if f == "thumb" else (1, 2, 3)):
          n = f + "_0%d" % i + sfx
          out[n] = _axis_point(axB[f], _axis_param(axQ[f], Qh[n]))
      # metacarpos e thumb_01 (dentro da palma): mesma fração do segmento punho→base do dedo
      hq, hb = Qh["hand" + sfx], out["hand" + sfx]
      for f, base_i in (("index", 1), ("middle", 1), ("ring", 1), ("pinky", 1), ("thumb", 2)):
        n = (f + "_metacarpal" + sfx) if f != "thumb" else ("thumb_01" + sfx)
        if n not in Qh:
          continue
        bq = Qh[f + "_0%d" % base_i + sfx]
        bb = out[f + "_0%d" % base_i + sfx]
        seg = bq - hq
        t = float((Qh[n] - hq) @ seg / max(seg @ seg, 1e-9))
        out[n] = hb + t * (bb - hb)

  # tronco (lado neutro): z mapeado; y pela fatia; x = 0
  LQ, LB = _landmarks_np(VQ, 1), _landmarks_np(VB, 1)
  for n in TORSO:
    if n not in Qh:
      continue
    q = Qh[n]
    zb = _map_z(q[2], LQ, LB)
    w_q, w_b = LQ["sh"] * 0.6, LB["sh"] * 0.6
    if q[2] > LQ["top"] - 0.35 * (LQ["top"] - LQ["crotch"]):  # pescoço/cabeça
      w_q, w_b = 0.1, 0.1
    sq, sb = _slice(VQ, EQ, q[2], -w_q, w_q), _slice(VB, EB, zb, -w_b, w_b)
    if sq is None or sb is None:
      out[n] = np.array([0.0, q[1], zb])
      continue
    fy = (q[1] - sq[0][1]) / max(sq[1][1] - sq[0][1], 1e-3)
    out[n] = np.array([0.0, sb[0][1] + fy * (sb[1][1] - sb[0][1]), zb])

  # ossos IK / auxiliares: copiam a posição do osso que coincidia no manequim; senão ficam
  for b in ref_arm.data.bones:
    if b.name in out:
      continue
    q = Qh[b.name]
    twin = next((m for m, p in Qh.items() if m in out and m != b.name and np.linalg.norm(p - q) < 1e-3), None)
    out[b.name] = out[twin].copy() if twin else q.copy()
  return out


def _is_hand_bone(name):
  return name.startswith(("hand_", "thumb_", "index_", "middle_", "ring_", "pinky_"))


def build_fitted_rig(gender, body, rig_name):
  """Duplica o rig do manequim como `root` novo e encaixa no corpo. Retorna (empty, arm)."""
  g = GENDERS[gender]
  ref_arm = armature_of(gender)
  ref_mesh = bpy.data.objects[g["ref_mesh"]]
  ref_emp = bpy.data.objects[g["rig_empty"]]
  heads = fit_joints(ref_mesh, ref_arm, body)

  ref_arm.name = "REF_root"
  emp = ref_emp.copy()
  emp.name = rig_name
  arm = ref_arm.copy()
  arm.data = ref_arm.data.copy()
  arm.name = "root"
  arm.data.name = rig_name + "_Skeleton"
  arm.animation_data_clear()
  col = ensure_collection("RIG")
  col.objects.link(emp)
  col.objects.link(arm)
  arm.parent = emp
  arm.matrix_parent_inverse = ref_arm.matrix_parent_inverse.copy()

  inv = arm.matrix_world.inverted()
  # orientação: gira cada osso pela rotação que leva (cabeça→filho) do manequim ao novo
  Qh = {b.name: np.array(bone_world(ref_arm, b.name)) for b in ref_arm.data.bones}
  rots = {}
  for b in ref_arm.data.bones:
    kids = [c for c in b.children if np.linalg.norm(Qh[c.name] - Qh[b.name]) > 1e-3]
    if kids and not b.name.startswith("ik_"):
      c = kids[0].name
      if b.name.startswith("hand") or b.name in ("pelvis",):
        c = next((k.name for k in kids if k.name.startswith(("middle_metacarpal", "spine_01"))), c)
      # rotação mínima: o roll de cada osso em relação ao pai fica igual ao do manequim (o UE toca
      # animação com rotação local absoluta; roll diferente = torção na malha). Se a mão da malha
      # estiver girada, quem se ajusta é a malha (align_hands_to_rig), não o osso.
      if b.name in TORSO:
        # tronco/pescoço/cabeça: mesma orientação do manequim, só a posição muda. Na animação cada
        # parte da malha gira pela diferença de orientação de repouso; alinhar o pescoço à direção
        # até o próximo osso (posição estimada com 1–2 cm de erro) deixava a cabeça 20–45° para baixo.
        rots[b.name] = _rot_between((0, 0, 1), (0, 0, 1))
      else:
        rots[b.name] = _rot_between(Qh[c] - Qh[b.name], heads[c] - heads[b.name])
  for b in ref_arm.data.bones:  # herda do pai quando não tem filho útil
    if b.name not in rots:
      p = b.parent
      while p is not None and p.name not in rots:
        p = p.parent
      rots[b.name] = rots[p.name] if p is not None else _rot_between((0, 0, 1), (0, 0, 1))

  bpy.ops.object.select_all(action='DESELECT')
  bpy.context.view_layer.objects.active = arm
  arm.select_set(True)
  bpy.ops.object.mode_set(mode='EDIT')
  ebs = arm.data.edit_bones
  for eb in ebs:
    eb.use_connect = False
  rw = ref_arm.matrix_world
  for eb in ebs:
    rb = ref_arm.data.bones[eb.name]
    qm = (rw.to_3x3() @ rb.matrix_local.to_3x3()).normalized()  # orientação mundo no manequim (sem a escala 0.01 do empty)
    nm = rots[eb.name] @ qm
    # comprimento: escala pela razão da distância até o filho (ou do pai)
    head_w = Vector(heads[eb.name])
    ql = rb.length * rw.to_scale()[0]
    kids = [c for c in rb.children if np.linalg.norm(Qh[c.name] - Qh[rb.name]) > 1e-3]
    if kids:
      c = kids[0].name
      k = np.linalg.norm(heads[c] - heads[eb.name]) / max(np.linalg.norm(Qh[c] - Qh[eb.name]), 1e-6)
    else:
      k = 1.0
    tail_w = head_w + nm.col[1] * ql * k
    eb.head = inv @ head_w
    eb.tail = inv @ tail_w
    # roll: alinhar o eixo Z do osso ao Z girado
    eb.align_roll(inv.to_3x3() @ nm.col[2])
  bpy.ops.object.mode_set(mode='OBJECT')
  return emp, arm, heads


# ---------------------------------------------------------------- etapa 3b: pesos

def pose_ref_to_rig(ref_arm, arm):
  """Põe o manequim de referência na pose de repouso do rig novo (mesma posição/orientação de cada
  osso, escala uniforme pela razão de comprimento). A malha do manequim passa a ocupar o corpo novo."""
  ref_arm.animation_data_clear()
  order = []
  def walk(b):
    order.append(b.name)
    for c in b.children:
      walk(c)
  for b in ref_arm.data.bones:
    if b.parent is None:
      walk(b)
  for n in order:
    rb, nb = ref_arm.data.bones[n], arm.data.bones[n]
    s = nb.length / max(rb.length, 1e-6)
    pb = ref_arm.pose.bones[n]
    pb.matrix = nb.matrix_local @ Matrix.Diagonal((s, s, s, 1.0))
    bpy.context.view_layer.update()


SPREAD_POSE = {  # pose aberta usada só na transferência (graus em torno do eixo Y do mundo = frente)
  "upperarm_l": 35.0, "upperarm_r": -35.0, "thigh_l": 6.0, "thigh_r": -6.0,
}


def _pose_spread(arm):
  aw = arm.matrix_world
  for n, deg in SPREAD_POSE.items():
    pb = arm.pose.bones[n]
    pivot = aw @ pb.head
    R = Matrix.Rotation(math.radians(deg), 4, 'Y')
    T = Matrix.Translation(pivot) @ R @ Matrix.Translation(-pivot)
    pb.matrix = aw.inverted() @ T @ aw @ pb.matrix
    bpy.context.view_layer.update()


def pose_ref_to_rig_posed(ref_arm, arm):
  """Como pose_ref_to_rig, mas segue a pose ATUAL do rig (não o repouso)."""
  order = []
  def walk(b):
    order.append(b.name)
    for c in b.children:
      walk(c)
  for b in ref_arm.data.bones:
    if b.parent is None:
      walk(b)
  for n in order:
    rb, nb = ref_arm.data.bones[n], arm.data.bones[n]
    s = nb.length / max(rb.length, 1e-6)
    ref_arm.pose.bones[n].matrix = arm.pose.bones[n].matrix @ Matrix.Diagonal((s, s, s, 1.0))
    bpy.context.view_layer.update()


def _eval_positions(obj):
  dg = bpy.context.evaluated_depsgraph_get()
  ev = obj.evaluated_get(dg)
  me = ev.to_mesh()
  mw = np.array(obj.matrix_world)
  co = np.empty(len(me.vertices) * 3)
  me.vertices.foreach_get("co", co)
  co = co.reshape(-1, 3) @ mw[:3, :3].T + mw[:3, 3]
  tris = np.empty(len(me.loop_triangles) * 3, dtype=np.int64)
  me.loop_triangles.foreach_get("vertices", tris)
  ev.to_mesh_clear()
  return co, tris.reshape(-1, 3)


def transfer_weights_spread(body, ref_mesh, arm, ref_arm):
  """Transfere pesos com corpo e manequim na pose aberta (braços/pernas afastados do tronco),
  por ponto mais próximo + baricêntrica. O corpo precisa já ter pesos (provisórios) e o
  modificador Armature para ser posado."""
  from mathutils.bvhtree import BVHTree
  _pose_spread(arm)
  pose_ref_to_rig_posed(ref_arm, arm)
  PB, _ = _eval_positions(body)
  PQ, TQ = _eval_positions(ref_mesh)
  bvh = BVHTree.FromPolygons([Vector(p) for p in PQ], TQ.tolist())
  names = [vg.name for vg in ref_mesh.vertex_groups]
  WQ = np.zeros((len(PQ), len(names)))
  for v in ref_mesh.data.vertices:
    for g in v.groups:
      WQ[v.index, g.group] = g.weight
  WB = np.zeros((len(PB), len(names)))
  for i, p in enumerate(PB):
    loc, _, fi, _ = bvh.find_nearest(Vector(p))
    if fi is None:
      continue
    a, b, c = TQ[fi]
    A, B_, C = PQ[a], PQ[b], PQ[c]
    v0, v1, v2 = B_ - A, C - A, np.array(loc) - A
    d00, d01, d11, d20, d21 = v0 @ v0, v0 @ v1, v1 @ v1, v2 @ v0, v2 @ v1
    den = max(d00 * d11 - d01 * d01, 1e-12)
    w1 = (d11 * d20 - d01 * d21) / den
    w2 = (d00 * d21 - d01 * d20) / den
    w0 = 1 - w1 - w2
    WB[i] = w0 * WQ[a] + w1 * WQ[b] + w2 * WQ[c]
  # volta tudo ao repouso
  for pb in arm.pose.bones:
    pb.matrix_basis = Matrix.Identity(4)
  for pb in ref_arm.pose.bones:
    pb.matrix_basis = Matrix.Identity(4)
  bpy.context.view_layer.update()
  # grava
  for vg in list(body.vertex_groups):
    body.vertex_groups.remove(vg)
  bone_names = {b.name for b in arm.data.bones}
  nv = len(PB)
  for j, n in enumerate(names):
    if n not in bone_names:
      continue
    col = WB[:, j]
    nz = np.nonzero(col > 0.01)[0]
    if len(nz) == 0:
      continue
    vg = body.vertex_groups.new(name=n)
    for i in nz.tolist():
      vg.add([i], float(col[i]), 'REPLACE')
  bpy.ops.object.select_all(action='DESELECT')
  bpy.context.view_layer.objects.active = body
  body.select_set(True)
  bpy.ops.object.vertex_group_limit_total(group_select_mode='ALL', limit=8)
  bpy.ops.object.vertex_group_normalize_all(group_select_mode='ALL', lock_active=False)
  return weight_outliers(body, arm)


def transfer_weights(body, ref_mesh, arm, max_influences=8):
  """Copia os pesos do manequim posado para o corpo e liga o corpo ao rig novo."""
  dg = bpy.context.evaluated_depsgraph_get()
  ev = ref_mesh.evaluated_get(dg)
  me = bpy.data.meshes.new_from_object(ev, preserve_all_data_layers=True, depsgraph=dg)
  src = bpy.data.objects.new("_TMP_wsrc", me)
  src.matrix_world = ref_mesh.matrix_world.copy()
  bpy.context.scene.collection.objects.link(src)
  for vg in ref_mesh.vertex_groups:
    if vg.name not in src.vertex_groups:
      src.vertex_groups.new(name=vg.name)
  for vg in list(body.vertex_groups):
    body.vertex_groups.remove(vg)
  mod = body.modifiers.new("wt", 'DATA_TRANSFER')
  mod.object = src
  mod.use_vert_data = True
  mod.data_types_verts = {'VGROUP_WEIGHTS'}
  mod.vert_mapping = 'POLYINTERP_NEAREST'
  mod.layers_vgroup_select_src = 'ALL'
  mod.layers_vgroup_select_dst = 'NAME'
  bpy.ops.object.select_all(action='DESELECT')
  bpy.context.view_layer.objects.active = body
  body.select_set(True)
  bpy.ops.object.datalayout_transfer(modifier=mod.name)
  bpy.ops.object.modifier_apply(modifier=mod.name)
  bpy.data.objects.remove(src, do_unlink=True)
  bpy.data.meshes.remove(me)
  # limpeza: tira grupos vazios, limita influências e normaliza
  bpy.ops.object.vertex_group_clean(group_select_mode='ALL', limit=0.01)
  bpy.ops.object.vertex_group_limit_total(group_select_mode='ALL', limit=max_influences)
  bpy.ops.object.vertex_group_normalize_all(group_select_mode='ALL', lock_active=False)
  bone_names = {b.name for b in arm.data.bones}
  for vg in list(body.vertex_groups):
    if vg.name not in bone_names:
      body.vertex_groups.remove(vg)
  for m in list(body.modifiers):
    if m.type == 'ARMATURE':
      body.modifiers.remove(m)
  am = body.modifiers.new("Armature", 'ARMATURE')
  am.object = arm
  mw = body.matrix_world.copy()
  body.parent = arm
  body.matrix_world = mw
  return weight_outliers(body, arm)


def weight_outliers(body, arm, slack=0.05):
  """Vértices cujo osso dominante está bem mais longe que o osso mais próximo (> slack):
  sinal de peso vindo da parte errada (ex.: mão do manequim encostada na coxa). Corrige
  copiando a média dos vizinhos válidos (até 6 passadas)."""
  V = _verts_np(body)
  names = [b.name for b in arm.data.bones if not b.name.startswith(("ik_", "interaction", "center_of_mass"))]
  A = np.array([arm.matrix_world @ arm.data.bones[n].head_local for n in names])
  B = np.array([arm.matrix_world @ arm.data.bones[n].tail_local for n in names])
  AB = B - A
  t = np.clip(np.einsum("vbk,bk->vb", V[:, None, :] - A[None], AB) / np.maximum((AB * AB).sum(1), 1e-12), 0, 1)
  D = np.linalg.norm(V[:, None, :] - (A[None] + t[..., None] * AB[None]), axis=2)  # [v, osso]
  dmin = D.min(1)
  col = {n: i for i, n in enumerate(names)}
  gname = {vg.index: vg.name for vg in body.vertex_groups}
  me = body.data
  adj = _adjacency(body)
  # 0) cada osso fica só com a maior região contínua de influência (ilhas soltas = contaminação)
  islands_cut = _keep_main_regions(body, adj)
  # 0b) regra anatômica: tronco abaixo da axila e medial ao ombro não segue o braço
  islands_cut += _strip_arm_from_torso(body, arm, V)
  # 1) qualquer influência de osso distante (> dmin + 2*slack) é removida e o vértice renormalizado
  stripped = 0
  for v in me.vertices:
    gs = [(g.group, g.weight) for g in v.groups]
    keep = [(gi, w) for gi, w in gs if gname.get(gi) in col and D[v.index, col[gname[gi]]] <= dmin[v.index] + 2 * slack]
    if len(keep) == len(gs) or not keep:
      continue
    stripped += 1
    tot = sum(w for _, w in keep)
    for gi, _ in gs:
      body.vertex_groups[gi].remove([v.index])
    for gi, w in keep:
      body.vertex_groups[gi].add([v.index], w / tot, 'REPLACE')
  # 2) osso dominante errado → média dos vizinhos válidos
  bad = set()
  for v in me.vertices:
    if not v.groups:
      bad.add(v.index)
      continue
    g = max(v.groups, key=lambda x: x.weight)
    n = gname.get(g.group)
    if n not in col or D[v.index, col[n]] > dmin[v.index] + slack:
      bad.add(v.index)
  found = len(bad)
  for _ in range(6):
    if not bad:
      break
    fixed = []
    for i in bad:
      good = [j for j in adj[i] if j not in bad]
      if not good:
        continue
      acc = {}
      for j in good:
        for g in me.vertices[j].groups:
          acc[g.group] = acc.get(g.group, 0.0) + g.weight / len(good)
      fixed.append((i, acc))
    for i, acc in fixed:
      for g in list(me.vertices[i].groups):
        body.vertex_groups[g.group].remove([i])
      for gi, w in acc.items():
        body.vertex_groups[gi].add([i], w, 'REPLACE')
      bad.discard(i)
  # 3) filtro hierárquico: só ficam ossos a até `max_hops` do dominante na árvore
  hop_cut = _filter_by_hops(body, arm, max_hops=4)
  # 4) suavização leve (transições duras em joelho/cotovelo) e normalização final
  _smooth_weights(body, adj, factor=0.5, repeat=2)
  # ombro/axila: transição tronco↔braço mais larga (a pele estica em vez de vincar ao cruzar o braço)
  reg = np.zeros(len(V))
  for sfx in ("_l", "_r"):
    sh = np.array(bone_world(arm, "upperarm" + sfx))
    d = np.linalg.norm(V - sh, axis=1)
    reg = np.maximum(reg, 1.0 - _smoothstep(0.07, 0.14, d))
  _smooth_weights(body, adj, factor=0.6, repeat=8, region=reg)
  bpy.ops.object.select_all(action='DESELECT')
  bpy.context.view_layer.objects.active = body
  body.select_set(True)
  bpy.ops.object.vertex_group_clean(group_select_mode='ALL', limit=0.01)
  bpy.ops.object.vertex_group_limit_total(group_select_mode='ALL', limit=8)
  bpy.ops.object.vertex_group_normalize_all(group_select_mode='ALL', lock_active=False)
  return {"islands_cut": islands_cut, "stripped": stripped, "outliers": found, "unfixed": len(bad), "hop_cut": hop_cut}


ARM_PREFIX = ("upperarm", "lowerarm", "hand", "thumb", "index", "middle", "ring", "pinky")


def _smoothstep(a, b, x):
  t = np.clip((x - a) / (b - a), 0.0, 1.0)
  return t * t * (3 - 2 * t)


def _strip_arm_from_torso(body, arm, V, below=(0.05, 0.16), medial=(0.0, 0.05), inset=0.01):
  """Tronco abaixo da axila e medial ao ombro perde a influência do braço AOS POUCOS: na cavidade
  da axila o braço ainda puxa parte da pele (senão rasga ao erguer o braço); a ~16 cm abaixo do
  ombro e 5 cm para dentro, o peso já é todo do tronco (senão o peito vira aba ao cruzar o braço)."""
  gname = {vg.index: vg.name for vg in body.vertex_groups}
  cut = 0
  for sfx, side in (("_l", 1), ("_r", -1)):
    sh = np.array(bone_world(arm, "upperarm" + sfx))
    depth = sh[2] - V[:, 2]
    med = (abs(sh[0]) - inset) - V[:, 0] * side
    f = _smoothstep(below[0], below[1], depth) * _smoothstep(medial[0], medial[1], med)
    f[V[:, 0] * side < -0.02] = 0.0
    for i in np.nonzero(f > 0.01)[0].tolist():
      v = body.data.vertices[i]
      gs = [(g.group, g.weight) for g in v.groups]
      is_arm = [gname[gi].startswith(ARM_PREFIX) and gname[gi].endswith(sfx) for gi, _ in gs]
      if not any(is_arm) or all(is_arm):
        continue
      new = [(gi, w * (1.0 - f[i]) if a else w) for (gi, w), a in zip(gs, is_arm)]
      tot = sum(w for _, w in new)
      if tot < 1e-6:
        continue
      cut += 1
      for gi, w in new:
        if w / tot < 1e-4:
          body.vertex_groups[gi].remove([i])
        else:
          body.vertex_groups[gi].add([i], w / tot, 'REPLACE')
  return cut


def _smooth_weights(body, adj, factor=0.5, repeat=2, region=None):
  """Suavização laplaciana de todos os grupos (matriz densa vértice × grupo).
  region = array [nv] 0..1 (peso da suavização por vértice); None = corpo todo."""
  me = body.data
  nv, ng = len(me.vertices), len(body.vertex_groups)
  W = np.zeros((nv, ng))
  for v in me.vertices:
    for g in v.groups:
      W[v.index, g.group] = g.weight
  k = factor if region is None else (factor * region)[:, None]
  for _ in range(repeat):
    M = np.array([W[a].mean(0) if a else W[i] for i, a in enumerate(adj)])
    W = (1 - k) * W + k * M
  W /= np.maximum(W.sum(1, keepdims=True), 1e-9)
  for gi in range(ng):
    vg = body.vertex_groups[gi]
    vg.remove(list(range(nv)))
    nz = np.nonzero(W[:, gi] > 1e-4)[0]
    for i in nz.tolist():
      vg.add([i], float(W[i, gi]), 'REPLACE')


def _keep_main_regions(body, adj, core_w=0.2, dilate=3):
  """Para cada grupo: núcleo = maior componente conectado com peso >= core_w (ou metade do pico,
  se o grupo for fraco); o grupo só pode existir no núcleo dilatado `dilate` anéis. Pesos fora
  disso (ilhas, ou cadeias finas de peso baixo atravessando o tronco) são removidos."""
  me = body.data
  W = {}
  for v in me.vertices:
    for g in v.groups:
      W.setdefault(g.group, {})[v.index] = g.weight
  touched = set()
  removed = 0
  for gi, wmap in W.items():
    thr = min(core_w, 0.5 * max(wmap.values()))
    core_set = {i for i, w in wmap.items() if w >= thr}
    seen = set()
    best = []
    for s in core_set:
      if s in seen:
        continue
      stack = [s]
      seen.add(s)
      comp = []
      while stack:
        x = stack.pop()
        comp.append(x)
        for y in adj[x]:
          if y in core_set and y not in seen:
            seen.add(y)
            stack.append(y)
      if len(comp) > len(best):
        best = comp
    allowed = set(best)
    ring = set(best)
    for _ in range(dilate):
      ring = {y for x in ring for y in adj[x]} - allowed
      allowed |= ring
    out = [i for i in wmap if i not in allowed]
    if out:
      body.vertex_groups[gi].remove(out)
      touched.update(out)
      removed += len(out)
  for i in touched:
    gs = [(g.group, g.weight) for g in me.vertices[i].groups]
    tot = sum(w for _, w in gs)
    if tot > 1e-6:
      for gi, w in gs:
        body.vertex_groups[gi].add([i], w / tot, 'REPLACE')
  return removed


def _bone_hops(arm):
  """Distância em saltos entre todos os pares de ossos (árvore)."""
  chain = {}
  for b in arm.data.bones:
    c, p = [], b
    while p is not None:
      c.append(p.name)
      p = p.parent
    chain[b.name] = c
  def hops(a, b):
    ca, cb = chain[a], chain[b]
    sb = {n: i for i, n in enumerate(cb)}
    for i, n in enumerate(ca):
      if n in sb:
        return i + sb[n]
    return 99
  return hops


def _filter_by_hops(body, arm, max_hops=4):
  hops = _bone_hops(arm)
  gname = {vg.index: vg.name for vg in body.vertex_groups}
  cut = 0
  for v in body.data.vertices:
    gs = [(g.group, g.weight) for g in v.groups]
    if len(gs) < 2:
      continue
    dom = gname[max(gs, key=lambda x: x[1])[0]]
    keep = [(gi, w) for gi, w in gs if hops(dom, gname[gi]) <= max_hops]
    if len(keep) == len(gs):
      continue
    cut += 1
    tot = sum(w for _, w in keep)
    for gi, _ in gs:
      body.vertex_groups[gi].remove([v.index])
    for gi, w in keep:
      body.vertex_groups[gi].add([v.index], w / tot, 'REPLACE')
  return cut


def _knuckle_frame(ax, s01, wrist):
  """Referencial da mão pelos nós dos dedos (insensível a dedos dobrados):
  eixo 1 = punho→nó do médio; eixo 2 ~ nó do mínimo→nó do indicador."""
  k = {f: _axis_point(ax[f], s01[f]) for f in ("index", "middle", "pinky")}
  return _frame(k["middle"] - wrist, k["index"] - k["pinky"])


def align_hands_to_rig(body, arm, ref_arm, ref_mesh, extra=()):
  """Gira a mão da malha (em repouso) para o referencial que o rig espera — o da mão do manequim
  levado pelo osso `hand` do rig. A torção vai 2/3 em lowerarm_twist_01 e 1/3 em lowerarm_twist_02;
  o resto (flexão/desvio) fica no punho. Aplica como novo repouso. Precisa de pesos provisórios.
  `extra` = equipamentos já com pesos/Armature que precisam girar junto (luva, bracelete)."""
  VB, VQ = _verts_np(body), _verts_np(ref_mesh)
  adjB, adjQ = _adjacency(body), _adjacency(ref_mesh)
  report = {}
  aw = arm.matrix_world
  for side, sfx in ((1, "_l"), (-1, "_r")):
    wB = np.array(bone_world(arm, "hand" + sfx))
    eB = np.array(bone_world(arm, "lowerarm" + sfx))
    wQ = np.array(bone_world(ref_arm, "hand" + sfx))
    eQ = np.array(bone_world(ref_arm, "lowerarm" + sfx))
    axB = _finger_axes(VB, adjB, wB, eB, side)
    axQ = _finger_axes(VQ, adjQ, wQ, eQ, side)
    if not axB or not axQ:
      report[sfx] = "sem dedos"
      continue
    s01 = {f: _axis_param(axQ[f], np.array(bone_world(ref_arm, f + "_01" + sfx))) for f in ("index", "middle", "pinky")}
    FB = _knuckle_frame(axB, s01, wB)
    FQ = _knuckle_frame(axQ, s01, wQ)
    # leva o referencial do manequim pela rotação do osso hand (repouso manequim → repouso rig)
    Rq = np.array((ref_arm.matrix_world.to_3x3() @ ref_arm.data.bones["hand" + sfx].matrix_local.to_3x3()).normalized())
    Rb = np.array((aw.to_3x3() @ arm.data.bones["hand" + sfx].matrix_local.to_3x3()).normalized())
    FT = Rb @ Rq.T @ FQ
    Rd = FT @ FB.T  # leva a mão da malha para o alvo
    q = Matrix(Rd.tolist()).to_quaternion()
    axis = Vector(wB - eB).normalized()
    # decomposição swing-twist em torno do eixo do antebraço
    proj = Vector((q.x, q.y, q.z)).dot(axis) * axis
    twist = Quaternion((q.w, proj.x, proj.y, proj.z)).normalized()
    ang = math.degrees(q.angle)
    report[sfx] = {"total_deg": round(ang, 1), "twist_deg": round(math.degrees(twist.angle), 1)}
    if ang < 3.0:
      continue
    def pose_world_rot(bname, rot_q, pivot):
      pb = arm.pose.bones[bname]
      M = aw @ pb.matrix
      T = Matrix.Translation(pivot) @ rot_q.to_matrix().to_4x4() @ Matrix.Translation(-pivot)
      pb.matrix = aw.inverted() @ T @ M
      bpy.context.view_layer.update()
    pose_world_rot("hand" + sfx, q, Vector(wB))
    for tb, frac in (("lowerarm_twist_01" + sfx, 2 / 3), ("lowerarm_twist_02" + sfx, 1 / 3)):
      if tb in arm.pose.bones:
        pose_world_rot(tb, Quaternion().slerp(twist, frac), Vector(wB))
  # aplica a pose como novo repouso da malha e zera a pose
  for ob in (body, *extra):
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active = ob
    ob.select_set(True)
    mod = next(m for m in ob.modifiers if m.type == 'ARMATURE')
    bpy.ops.object.modifier_apply(modifier=mod.name)
  for pb in arm.pose.bones:
    pb.matrix_basis = Matrix.Identity(4)
  return report


def reset_rig(gender, rig_name):
  """Remove o rig ajustado e devolve o manequim de referência ao nome/pose originais."""
  emp = bpy.data.objects.get(rig_name)
  arm = bpy.data.objects.get("root")
  ref_arm = bpy.data.objects.get("REF_root")
  body = next(o for o in bpy.data.objects if o.name.startswith("BODY_"))
  mw = body.matrix_world.copy()
  body.parent = None
  body.matrix_world = mw
  for m in list(body.modifiers):
    if m.type == 'ARMATURE':
      body.modifiers.remove(m)
  for vg in list(body.vertex_groups):
    body.vertex_groups.remove(vg)
  if arm is not None and ref_arm is not None:
    data = arm.data
    bpy.data.objects.remove(arm, do_unlink=True)
    bpy.data.armatures.remove(data)
  if emp is not None:
    bpy.data.objects.remove(emp, do_unlink=True)
  if ref_arm is not None:
    ref_arm.name = "root"
    for pb in ref_arm.pose.bones:
      pb.matrix_basis = Matrix.Identity(4)


def rig_body(gender, rig_name=None):
  """Pipeline completo do rig sobre a cena base: encaixe v1 → pesos provisórios → alinhar mãos →
  encaixe v2 → pesos finais. Retorna relatório."""
  rig_name = rig_name or ("SKM_Umbra_F" if gender == "female" else "SKM_Umbra_M")
  body = next(o for o in bpy.data.objects if o.name.startswith("BODY_"))
  ref_mesh = bpy.data.objects[GENDERS[gender]["ref_mesh"]]
  rep = {}
  emp, arm, _ = build_fitted_rig(gender, body, rig_name)
  ref_arm = bpy.data.objects["REF_root"]
  pose_ref_to_rig(ref_arm, arm)
  transfer_weights(body, ref_mesh, arm)
  for pb in ref_arm.pose.bones:
    pb.matrix_basis = Matrix.Identity(4)
  bpy.context.view_layer.update()
  rep["hands"] = align_hands_to_rig(body, arm, ref_arm, ref_mesh)
  reset_rig(gender, rig_name)
  emp, arm, heads = build_fitted_rig(gender, body, rig_name)
  ref_arm = bpy.data.objects["REF_root"]
  rep["fingers"] = {k: v for k, v in fit_joints.report.items() if not k.startswith("M")}
  pose_ref_to_rig(ref_arm, arm)
  transfer_weights(body, ref_mesh, arm)  # provisório (repouso) — só para conseguir posar o corpo
  for pb in ref_arm.pose.bones:
    pb.matrix_basis = Matrix.Identity(4)
  bpy.context.view_layer.update()
  rep["weights"] = transfer_weights_spread(body, ref_mesh, arm, ref_arm)  # final (pose aberta)
  return rep


# ---------------------------------------------------------------- etapa 1: equipamento (a partir do corpo)
#
# Cascas: faces do corpo filtradas por região, deslocadas pela normal e com espessura; herdam os
# pesos do corpo (encaixam sem atravessar e deformam igual). Peças rígidas (ombreira, espetos,
# fivela) recebem peso fixo. Pelo = tira serrilhada extrudada da borda de uma casca.

def _mat(name, rgb=(0.6, 0.6, 0.6)):
  m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
  m.diffuse_color = (*rgb, 1.0)
  return m


def _J(arm, n):
  return np.array(bone_world(arm, n))


def _new_from(body, name):
  ob = body.copy()
  ob.data = body.data.copy()
  ob.name = ob.data.name = name
  ensure_collection("GEAR").objects.link(ob)
  for m in list(ob.modifiers):
    ob.modifiers.remove(m)
  ob.data.materials.clear()
  return ob


def _vertex_limbs(ob):
  gname = {vg.index: vg.name for vg in ob.vertex_groups}
  out = []
  for v in ob.data.vertices:
    bn = gname[max(v.groups, key=lambda g: g.weight).group] if v.groups else "spine_03"
    out.append("arm" if bn.startswith(ARM_PREFIX) else ("leg" if bn.startswith(("thigh", "calf", "foot", "ball")) else "core"))
  return out


def shell(body, name, keep, offset, thickness, mat, smooth=0, limbs=None):
  """Casca a partir das faces do corpo em que keep(centro, normal) é verdadeiro e cujo membro
  (osso dominante: core/arm/leg) está em `limbs`."""
  ob = _new_from(body, name)
  vl = _vertex_limbs(ob)
  bm = bmesh.new()
  bm.from_mesh(ob.data)
  mw = ob.matrix_world
  r3 = mw.to_3x3()
  def face_limb(f):
    votes = {}
    for v in f.verts:
      votes[vl[v.index]] = votes.get(vl[v.index], 0) + 1
    return max(votes, key=votes.get)
  dele = [f for f in bm.faces if (limbs is not None and face_limb(f) not in limbs)
          or not keep(np.array(mw @ f.calc_center_median()), np.array((r3 @ f.normal).normalized()))]
  bmesh.ops.delete(bm, geom=dele, context='FACES')
  bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
  bm.normal_update()
  for v in bm.verts:
    v.co += v.normal * offset
  if smooth:
    inner = [v for v in bm.verts if not v.is_boundary]
    for _ in range(smooth):
      bmesh.ops.smooth_vert(bm, verts=inner, factor=0.5, use_axis_x=True, use_axis_y=True, use_axis_z=True)
  bm.to_mesh(ob.data)
  bm.free()
  ob.data.materials.append(mat)
  for p in ob.data.polygons:
    p.material_index = 0
    p.use_smooth = True
  if thickness:
    _apply_solidify(ob, thickness)
  return ob


def _apply_solidify(ob, thickness):
  mod = ob.modifiers.new("solid", 'SOLIDIFY')
  mod.thickness = thickness
  mod.offset = -1.0
  mod.use_even_offset = False  # True explode em cantos agudos (pelo serrilhado)
  mod.use_rim = True
  bpy.ops.object.select_all(action='DESELECT')
  bpy.context.view_layer.objects.active = ob
  ob.select_set(True)
  bpy.ops.object.modifier_apply(modifier=mod.name)


def fur_strip(src, name, pick_edge, length, out, mat, thickness=0.006, seed=1):
  """Tira de pelo serrilhada a partir das arestas de borda de `src` escolhidas por pick_edge(centro)."""
  ob = _new_from(src, name)
  ob.data.materials.append(mat)
  bm = bmesh.new()
  bm.from_mesh(ob.data)
  bm.normal_update()
  edges = [e for e in bm.edges if e.is_boundary and pick_edge(np.array((e.verts[0].co + e.verts[1].co) / 2))]
  away = {}
  for e in edges:
    f = e.link_faces[0]
    mid = (e.verts[0].co + e.verts[1].co) / 2
    ed = (e.verts[1].co - e.verts[0].co).normalized()
    a = mid - f.calc_center_median()
    a = (a - ed * a.dot(ed)).normalized()
    for v in e.verts:
      away.setdefault(v.index, [Vector(), Vector()])
      away[v.index][0] += a
      away[v.index][1] += f.normal
  # cada vértice novo nasce na posição do original: casar por posição (antes de extrudar)
  bm.verts.ensure_lookup_table()
  src_by_pos = {}
  for idx, (a, n) in away.items():
    src_by_pos[tuple(round(c, 6) for c in bm.verts[idx].co)] = (a.normalized(), n.normalized())
  old_faces = list(bm.faces)
  ret = bmesh.ops.extrude_edge_only(bm, edges=edges)
  new_verts = [g for g in ret["geom"] if isinstance(g, bmesh.types.BMVert)]
  rng = np.random.default_rng(seed)
  for i, v in enumerate(sorted(new_verts, key=lambda v: v.index)):
    a, n = src_by_pos.get(tuple(round(c, 6) for c in v.co), (Vector((0, 0, -1)), Vector((0, 0, 0))))
    k = (1.15 if i % 2 else 0.55) * rng.uniform(0.85, 1.15)
    v.co += a * length * k + n * out
  bmesh.ops.delete(bm, geom=old_faces, context='FACES')
  bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
  bm.to_mesh(ob.data)
  bm.free()
  for p in ob.data.polygons:
    p.material_index = 0
    p.use_smooth = True
  _apply_solidify(ob, thickness)
  return ob


def set_rigid_weights(ob, weights):
  """Peça rígida: todos os vértices com os mesmos pesos {osso: peso}."""
  for vg in list(ob.vertex_groups):
    ob.vertex_groups.remove(vg)
  idx = list(range(len(ob.data.vertices)))
  for n, w in weights.items():
    ob.vertex_groups.new(name=n).add(idx, w, 'REPLACE')


def spike(name, base, direction, radius, length, mat, segments=8):
  me = bpy.data.meshes.new(name)
  bm = bmesh.new()
  bmesh.ops.create_cone(bm, cap_ends=True, segments=segments, radius1=radius, radius2=0.0005, depth=length)
  rot = Vector((0, 0, 1)).rotation_difference(Vector(direction).normalized()).to_matrix().to_4x4()
  bmesh.ops.transform(bm, matrix=Matrix.Translation(Vector(base) + Vector(direction).normalized() * length * 0.45) @ rot,
                      verts=bm.verts)
  bm.to_mesh(me)
  bm.free()
  ob = bpy.data.objects.new(name, me)
  ensure_collection("GEAR").objects.link(ob)
  me.materials.append(mat)
  return ob


def join(objs, name):
  bpy.ops.object.select_all(action='DESELECT')
  for o in objs:
    o.select_set(True)
  bpy.context.view_layer.objects.active = objs[0]
  bpy.ops.object.join()
  ob = bpy.context.view_layer.objects.active
  ob.name = ob.data.name = name
  return ob


def bind(ob, arm):
  for m in list(ob.modifiers):
    if m.type == 'ARMATURE':
      ob.modifiers.remove(m)
  ob.modifiers.new("Armature", 'ARMATURE').object = arm
  mw = ob.matrix_world.copy()
  ob.parent = arm
  ob.matrix_world = mw


def build_armor_barbarian_f(body, arm):
  """Conjunto inicial da Barbarian F (tribal/nórdica). Retorna {peça: objeto}."""
  M = {
    "Leather": _mat("M_Barb_Leather", (0.42, 0.26, 0.15)),
    "LeatherDark": _mat("M_Barb_LeatherDark", (0.16, 0.11, 0.08)),
    "Fur": _mat("M_Barb_Fur", (0.45, 0.36, 0.27)),
    "Bone": _mat("M_Barb_Bone", (0.85, 0.80, 0.68)),
    "Metal": _mat("M_Barb_Metal", (0.35, 0.33, 0.30)),
  }
  J = lambda n: _J(arm, n)
  sp3, sp5, pel = J("spine_03")[2], J("spine_05")[2], J("pelvis")[2]
  neck = J("neck_01")[2]
  shz = J("upperarm_l")[2]
  shx = abs(J("upperarm_l")[0])
  pieces = {}

  # --- peito: top de couro, manto de pele, ombreira esquerda com espetos
  top = shell(body, "top", lambda c, n: sp3 + 0.03 < c[2] < shz - 0.02, 0.007, 0.004, M["Leather"], smooth=1,
              limbs={"core"})
  mantle = shell(body, "mantle", lambda c, n: (shz - 0.045 < c[2] < neck + 0.01) and abs(c[0]) < shx * 1.25,
                 0.02, 0, M["Fur"], smooth=2, limbs={"core", "arm"})
  mantle_fur = fur_strip(mantle, "mantle_fur", lambda c: c[2] < shz, 0.045, 0.01, M["Fur"], seed=3)
  _apply_solidify(mantle, 0.008)
  P = J("upperarm_l") + np.array([0.015, 0.0, 0.035])
  up_out = np.array([0.55, 0.0, 0.83])
  paul = shell(body, "pauldron", lambda c, n: np.linalg.norm(c - P) < 0.105 and n @ up_out > 0.05 and c[0] > 0,
               0.03, 0, M["Leather"], smooth=3)
  paul_fur = fur_strip(paul, "pauldron_fur", lambda c: True, 0.03, 0.006, M["Fur"], seed=5)
  _apply_solidify(paul, 0.012)  # espessura só depois do pelo (o pelo nasce da borda aberta)
  pv = np.array([paul.matrix_world @ v.co for v in paul.data.vertices])
  spikes = []
  for k, off in enumerate((-0.035, 0.0, 0.035)):
    target = P + np.array([0.03, off, 0.05])
    i = int(np.argmin(np.linalg.norm(pv - target, axis=1)))
    nrm = paul.matrix_world.to_3x3() @ paul.data.vertices[i].normal
    spikes.append(spike(f"spike{k}", pv[i].tolist(), (Vector(up_out.tolist()) + nrm).normalized(), 0.016,
                        0.07 - 0.012 * abs(k - 1), M["Bone"]))
  rigid_paul = {"upperarm_l": 0.6, "clavicle_l": 0.4}
  for o in [paul, paul_fur] + spikes:
    set_rigid_weights(o, rigid_paul)
  pieces["Chest"] = join([top, mantle, mantle_fur, paul, paul_fur] + spikes, "SK_Barb_F_Chest")

  # --- pernas: short, cinto + fivela, tangas
  thz = J("thigh_l")[2]
  shorts = shell(body, "shorts", lambda c, n: thz - 0.14 < c[2] < pel + 0.025,
                 0.006, 0.004, M["Leather"], smooth=1, limbs={"core", "leg"})
  belt = shell(body, "belt", lambda c, n: pel + 0.0 < c[2] < pel + 0.06,
               0.016, 0.012, M["LeatherDark"], limbs={"core", "leg"})
  bv = np.array([belt.matrix_world @ v.co for v in belt.data.vertices])
  front_y = bv[:, 1].min()
  bpy.ops.mesh.primitive_cube_add(size=1, location=(0, front_y - 0.006, pel + 0.03))
  buckle = bpy.context.active_object
  buckle.name = "buckle"
  buckle.scale = (0.065, 0.012, 0.05)
  bpy.ops.object.transform_apply(scale=True)
  move_to_collection(buckle, ensure_collection("GEAR"))
  buckle.data.materials.append(M["Metal"])
  set_rigid_weights(buckle, {"pelvis": 1.0})
  flaps = [_loincloth(body, arm, "flap_front", front=True, top_z=pel + 0.005, mat=M["Leather"]),
           _loincloth(body, arm, "flap_back", front=False, top_z=pel + 0.005, mat=M["Leather"])]
  pieces["Legs"] = join([shorts, belt, buckle] + flaps, "SK_Barb_F_Legs")

  # --- botas com punho de pele
  calf = J("calf_l")[2]
  boot_top = calf - 0.16
  boots = shell(body, "boots", lambda c, n: c[2] < boot_top, 0.008, 0, M["Leather"], smooth=1, limbs={"leg"})
  cuff = fur_strip(boots, "boot_fur", lambda c: c[2] > boot_top - 0.03, 0.06, 0.018, M["Fur"], seed=7)
  _apply_solidify(boots, 0.005)
  pieces["Boots"] = join([boots, cuff], "SK_Barb_F_Boots")

  # --- braçadeiras (antebraço, do punho até ~60% do caminho ao cotovelo)
  def bracer_keep(c, n):
    for sfx in ("_l", "_r"):
      e, h = J("lowerarm" + sfx), J("hand" + sfx)
      d = h - e
      t = (c - e) @ d / (d @ d)
      r = np.linalg.norm((c - e) - t * d)
      if 0.38 < t < 0.97 and r < 0.06:
        return True
    return False
  pieces["Bracers"] = shell(body, "SK_Barb_F_Bracers", bracer_keep, 0.006, 0.004, M["LeatherDark"], smooth=1,
                            limbs={"arm"})
  for o in pieces.values():
    bind(o, arm)
  return pieces


def _loincloth(body, arm, name, front, top_z, mat, width=0.13, rows=8, cols=4):
  """Painel pendurado do cinto até acima do joelho, seguindo a frente/trás das coxas."""
  V = _verts_np(body)
  bottom = _J(arm, "calf_l")[2] + 0.17
  me = bpy.data.meshes.new(name)
  bm = bmesh.new()
  grid = []
  for r in range(rows + 1):
    z = top_z - (top_z - bottom) * r / rows
    w = width * (1.0 - 0.25 * r / rows)
    row = []
    for c in range(cols + 1):
      x = -w / 2 + w * c / cols
      band = V[(np.abs(V[:, 2] - z) < 0.02) & (np.abs(V[:, 0] - x) < 0.05)]
      if len(band):
        y = band[:, 1].min() - 0.025 if front else band[:, 1].max() + 0.025
      else:
        y = grid[-1][c].co.y if grid else 0.0
      row.append(bm.verts.new((x, y, z)))
    grid.append(row)
  for r in range(rows):
    for c in range(cols):
      bm.faces.new((grid[r][c], grid[r][c + 1], grid[r + 1][c + 1], grid[r + 1][c]))
  bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
  bm.to_mesh(me)
  bm.free()
  ob = bpy.data.objects.new(name, me)
  ensure_collection("GEAR").objects.link(ob)
  me.materials.append(mat)
  for p in me.polygons:
    p.use_smooth = True
  # pesos: topo na pelve; para baixo, mistura das coxas pelo lado
  gp, gl, gr = (ob.vertex_groups.new(name=n) for n in ("pelvis", "thigh_l", "thigh_r"))
  for v in me.vertices:
    t = (top_z - v.co.z) / (top_z - bottom)
    s = 0.5 + 0.5 * np.clip(v.co.x / (width / 2), -1, 1)
    # pelve domina (painel coeso); coxas só puxam a barra, igualmente (não rasga no avanço)
    gp.add([v.index], float(1 - t * 0.5), 'REPLACE')
    gl.add([v.index], float(t * 0.25), 'REPLACE')
    gr.add([v.index], float(t * 0.25), 'REPLACE')
  _apply_solidify(ob, 0.005)
  return ob


def gear_uv_atlas(pieces, margin=0.004):
  """UV de todas as peças: projeção inteligente e um atlas por material (sem sobreposição)."""
  objs = list(pieces.values())
  bpy.ops.object.select_all(action='DESELECT')
  for o in objs:
    o.select_set(True)
  bpy.context.view_layer.objects.active = objs[0]
  bpy.ops.object.mode_set(mode='EDIT')
  bpy.ops.mesh.select_all(action='SELECT')
  bpy.ops.uv.smart_project(angle_limit=math.radians(60), island_margin=margin)
  bpy.ops.mesh.select_all(action='DESELECT')
  bpy.ops.object.mode_set(mode='OBJECT')
  mats = sorted({m.name for o in objs for m in o.data.materials if m})
  for mn in mats:
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='DESELECT')
    bpy.ops.object.mode_set(mode='OBJECT')
    for o in objs:
      for p in o.data.polygons:
        p.select = o.data.materials[p.material_index].name == mn
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.uv.select_all(action='SELECT')
    bpy.ops.uv.pack_islands(margin=margin, rotate=True)
    bpy.ops.object.mode_set(mode='OBJECT')
  return mats


def export_gear(pieces, arm, out_dir, glb_path):
  """FBX por peça (UE) + um GLB com todas as peças em repouso (texturização no TextureCraft)."""
  os.makedirs(out_dir, exist_ok=True)
  rep = {}
  for key, ob in pieces.items():
    path = os.path.join(out_dir, ob.name + ".fbx")
    export_fbx_ue(arm, [ob], path)
    rep[ob.name] = {"tris": tri_count(ob), "materials": [m.name for m in ob.data.materials],
                    "roundtrip_cm": roundtrip_check(path, arm, ob)}
  bpy.ops.object.select_all(action='DESELECT')
  for ob in pieces.values():
    ob.select_set(True)
  os.makedirs(os.path.dirname(glb_path), exist_ok=True)
  bpy.ops.export_scene.gltf(filepath=glb_path, use_selection=True, export_format='GLB', export_skins=False,
                            export_animations=False, export_materials='EXPORT')
  return rep


# ---------------------------------------------------------------- etapa 5/6: slots, cabeça e export


def _slot_material(name):
  m = bpy.data.materials.get(name)
  if m is None:
    m = bpy.data.materials.new(name)
  return m


def assign_body_slots(body, arm, wrist_back=0.01, shoulder_out=0.02, ankle_up=0.06, waist_up=0.04):
  """Um material por região (nomes fixos de BODY_SLOTS), por planos derivados do rig — bordas
  limpas para o hide_body_slots: punho (Hands), ombro ⟂ úmero (Arms), acima do tornozelo (Feet),
  cintura horizontal (Legs); o resto é Torso."""
  me = body.data
  me.materials.clear()
  for s in BODY_SLOTS:
    me.materials.append(_slot_material(s))
  idx = {s: i for i, s in enumerate(BODY_SLOTS)}
  J = lambda n: np.array(bone_world(arm, n))
  planes = {}
  for sfx in ("_l", "_r"):
    fa = J("hand" + sfx) - J("lowerarm" + sfx)
    fa /= np.linalg.norm(fa)
    planes["Hands" + sfx] = (J("hand" + sfx) - fa * wrist_back, fa)
    ua = J("lowerarm" + sfx) - J("upperarm" + sfx)
    ua /= np.linalg.norm(ua)
    planes["Arms" + sfx] = (J("upperarm" + sfx) + ua * shoulder_out, ua)
    sh = J("foot" + sfx) - J("calf" + sfx)
    sh /= np.linalg.norm(sh)
    planes["Feet" + sfx] = (J("foot" + sfx) - sh * ankle_up, sh)
  waist_z = J("pelvis")[2] + waist_up
  mw = np.array(body.matrix_world)
  # membro de cada vértice pelo osso dominante (o plano só decide a fronteira dentro do membro)
  gname = {vg.index: vg.name for vg in body.vertex_groups}
  LEGB = ("thigh", "calf", "foot", "ball")
  limb = []
  for v in me.vertices:
    bn = gname[max(v.groups, key=lambda g: g.weight).group] if v.groups else "spine_03"
    limb.append("arm" if bn.startswith(ARM_PREFIX) else ("leg" if bn.startswith(LEGB) else "core"))
  # cintura por vértice: a face só é Legs se TODOS os vértices estão abaixo — em malha triangulada,
  # cortar pelo centro da face (ou pelo membro dominante) deixa a borda serrilhada nas costas.
  vz = (np.array([v.co for v in me.vertices]) @ mw[:3, :3].T + mw[:3, 3])[:, 2]
  count = {s: 0 for s in BODY_SLOTS}
  for p in me.polygons:
    c = mw[:3, :3] @ np.array(p.center) + mw[:3, 3]
    below_waist = all(vz[vi] < waist_z for vi in p.vertices)
    side = "_l" if c[0] >= 0 else "_r"
    votes = {}
    for vi in p.vertices:
      votes[limb[vi]] = votes.get(limb[vi], 0) + 1
    lb = max(votes, key=votes.get)
    def beyond(key):
      o, n = planes[key + side]
      return (c - o) @ n > 0
    if lb == "arm":
      s = "Hands" if beyond("Hands") else ("Arms" if beyond("Arms") else "Torso")
    elif lb == "leg":
      s = "Feet" if beyond("Feet") else ("Legs" if below_waist else "Torso")
    else:
      s = "Legs" if below_waist else "Torso"
    p.material_index = idx[s]
    count[s] += 1
  return count


def finalize_base(gender, out_dir):
  """Separa a cabeça, aplica slots, exporta FBX (body, head) e confere ida e volta."""
  tag = "F" if gender == "female" else "M"
  body = next(o for o in bpy.data.objects if o.name.startswith("BODY_"))
  head = split_head(body, f"SK_Umbra{tag}_Base_Head")
  body.name = body.data.name = f"SK_Umbra{tag}_Base_Body"
  head.data.materials.clear()
  head.data.materials.append(_slot_material("Head"))
  arm = bpy.data.objects["root"]
  slots = assign_body_slots(body, arm)
  os.makedirs(out_dir, exist_ok=True)
  outs = {}
  for ob in (body, head):
    path = os.path.join(out_dir, ob.name + ".fbx")
    export_fbx_ue(arm, [ob], path)
    outs[ob.name] = {"path": path, "tris": tri_count(ob), "roundtrip_cm": roundtrip_check(path, arm, ob)}
  return {"slots": slots, "exports": outs}


def export_fbx_ue(arm, meshes, path, colors_type='SRGB'):
  """FBX de malha esquelética para o UE (mesmos ajustes do export de animação já validado)."""
  bpy.ops.object.select_all(action='DESELECT')
  arm.select_set(True)
  for m in meshes:
    m.select_set(True)
  bpy.context.view_layer.objects.active = arm
  bpy.ops.export_scene.fbx(
    filepath=path, use_selection=True, object_types={'ARMATURE', 'MESH'},
    apply_unit_scale=True, apply_scale_options='FBX_SCALE_NONE', axis_forward='-Z', axis_up='Y',
    use_mesh_modifiers=True, mesh_smooth_type='FACE', use_tspace=True,
    add_leaf_bones=False, primary_bone_axis='Y', secondary_bone_axis='X',
    armature_nodetype='NULL', bake_anim=False, use_custom_props=False, colors_type=colors_type)


def roundtrip_check(path, arm, ob):
  """Reimporta o FBX numa cena temporária e mede o maior desvio de osso e de vértice (cm)."""
  src_bones = {b.name: arm.matrix_world @ b.head_local for b in arm.data.bones}
  src_v = _verts_np(ob)
  before = set(bpy.data.objects)
  bpy.ops.import_scene.fbx(filepath=path, primary_bone_axis='Y', secondary_bone_axis='X')
  new = [o for o in bpy.data.objects if o not in before]
  ra = next((o for o in new if o.type == 'ARMATURE'), None)
  rm = next((o for o in new if o.type == 'MESH'), None)
  bone_err = max((( ra.matrix_world @ ra.data.bones[n].head_local) - p).length for n, p in src_bones.items()
                 if ra and n in ra.data.bones) if ra else -1
  vert_err = float(np.abs(_verts_np(rm) - src_v).max()) if rm is not None and len(rm.data.vertices) == len(src_v) else -1
  n_bones = len(ra.data.bones) if ra else 0
  for o in new:
    bpy.data.objects.remove(o, do_unlink=True)
  return {"bones": n_bones, "bone_err_cm": round(bone_err * 100, 4), "vert_err_cm": round(vert_err * 100, 4) if vert_err >= 0 else "contagem diferente"}


# ---------------------------------------------------------------- QA: reprodução estilo UE

def retarget_frame_ue(src_arm, dst_arm, keep_translation=("pelvis",)):
  """Copia a pose de `src_arm` para `dst_arm` como o UE toca uma animação: rotação LOCAL absoluta
  (relativa ao pai) de cada osso; translação só nos ossos listados (modo 'Skeleton' no resto)."""
  for pb in dst_arm.pose.bones:
    sp = src_arm.pose.bones.get(pb.name)
    if sp is None:
      continue
    sb, db = sp.bone, pb.bone
    # matriz local absoluta (espaço do pai) na origem
    def local_abs(arm, p, b):
      m = p.matrix
      if b.parent is not None:
        m = arm.pose.bones[b.parent.name].matrix.inverted() @ m
      return m
    sl = local_abs(src_arm, sp, sb)
    rest_d = db.matrix_local if db.parent is None else db.parent.matrix_local.inverted() @ db.matrix_local
    rot = sl.to_quaternion()
    loc = sl.to_translation() if pb.name in keep_translation else rest_d.to_translation()
    target_local = Matrix.Translation(loc) @ rot.to_matrix().to_4x4()
    basis = rest_d.inverted() @ target_local
    pb.matrix_basis = basis
  bpy.context.view_layer.update()


def deform_test(src_arm, action_name, dst_arm, frames, out_prefix, objs, colors=None, xray=False):
  """Renderiza o corpo novo nos quadros `frames` da action do manequim, tocada estilo UE."""
  for pb in src_arm.pose.bones:
    pb.matrix_basis = Matrix.Identity(4)
  src_arm.animation_data_create()
  src_arm.animation_data.action = bpy.data.actions[action_name]
  if hasattr(src_arm.animation_data, "action_slot") and src_arm.animation_data.action_suitable_slots:
    src_arm.animation_data.action_slot = src_arm.animation_data.action_suitable_slots[0]
  outs = []
  for f in frames:
    bpy.context.scene.frame_set(f)
    retarget_frame_ue(src_arm, dst_arm)
    outs += qa_render(f"{out_prefix}_f{f:03d}", objs=objs, colors=colors, views=("front", "side"), res=(900, 900), xray=xray)
  src_arm.animation_data.action = None
  for pb in dst_arm.pose.bones:
    pb.matrix_basis = Matrix.Identity(4)
  return outs


# ---------------------------------------------------------------- QA visual

def qa_render(path, objs=None, res=(1600, 1000), views=("front", "side"), colors=None, wire=False, frame=None, xray=None):
  """Render ortográfico Workbench (frente/lado). colors = {obj_name: (r,g,b)} usa cor por objeto.
  frame = (min, max) em mundo para enquadrar só uma região (ex.: a mão)."""
  sc = bpy.context.scene
  sc.render.engine = 'BLENDER_WORKBENCH'
  sh = sc.display.shading
  sh.light = 'STUDIO'
  sh.show_cavity = True
  sh.color_type = 'OBJECT' if colors else 'MATERIAL'
  sh.show_xray = bool(colors) if xray is None else xray
  sh.xray_alpha = 0.55
  if colors:
    for n, c in colors.items():
      if n in bpy.data.objects:
        bpy.data.objects[n].color = (*c, 1.0)
  sc.render.resolution_x, sc.render.resolution_y = res
  objs = objs or [o for o in sc.objects if o.type == 'MESH' and o.visible_get()]
  mn, mx = (Vector(frame[0]), Vector(frame[1])) if frame else world_bbox(objs)
  ctr = (mn + mx) / 2
  cam = bpy.data.objects.get("QA_Cam")
  if cam is None:
    cam = bpy.data.objects.new("QA_Cam", bpy.data.cameras.new("QA_Cam"))
    sc.collection.objects.link(cam)
  cam.data.type = 'ORTHO'
  sc.camera = cam
  aspect = res[0] / res[1]
  outs = []
  for v in views:
    if v == "front":
      cam.location = ctr + Vector((0, -10, 0))
      cam.rotation_euler = (math.pi / 2, 0, 0)
      w = mx.x - mn.x
    elif v == "side":
      cam.location = ctr + Vector((10, 0, 0))
      cam.rotation_euler = (math.pi / 2, 0, math.pi / 2)
      w = mx.y - mn.y
    elif v == "sideR":
      cam.location = ctr + Vector((-10, 0, 0))
      cam.rotation_euler = (math.pi / 2, 0, -math.pi / 2)
      w = mx.y - mn.y
    else:
      cam.location = ctr + Vector((0, 10, 0))
      cam.rotation_euler = (math.pi / 2, 0, math.pi)
      w = mx.x - mn.x
    h = mx.z - mn.z
    cam.data.ortho_scale = (max(w, h * aspect) if aspect >= 1 else max(w / aspect, h)) * 1.08
    sc.render.filepath = f"{path}_{v}.png"
    bpy.ops.render.render(write_still=True)
    outs.append(sc.render.filepath)
  return outs


def joint_markers(arm, name="QA_Joints", radius=0.008, skip_prefix=("ik_", "interaction", "center_of_mass")):
  """Malha temporária com uma esfera por cabeça de osso e um tubo fino até o tail (para render de QA)."""
  old = bpy.data.objects.get(name)
  if old:
    bpy.data.objects.remove(old, do_unlink=True)
  bm = bmesh.new()
  for b in arm.data.bones:
    if b.name.startswith(skip_prefix):
      continue
    h = arm.matrix_world @ b.head_local
    t = arm.matrix_world @ b.tail_local
    r = radius * (0.5 if any(f in b.name for f in ("index", "middle", "ring", "pinky", "thumb")) else 1.0)
    m = bmesh.ops.create_icosphere(bm, subdivisions=1, radius=r)
    bmesh.ops.translate(bm, vec=h, verts=m["verts"])
    d = t - h
    if d.length > 1e-4:
      c = bmesh.ops.create_cone(bm, cap_ends=True, segments=4, radius1=r * 0.35, radius2=r * 0.1, depth=d.length)
      rot = Vector((0, 0, 1)).rotation_difference(d.normalized()).to_matrix().to_4x4()
      bmesh.ops.transform(bm, matrix=rot, verts=c["verts"])
      bmesh.ops.translate(bm, vec=h + d / 2, verts=c["verts"])
  me = bpy.data.meshes.new(name)
  bm.to_mesh(me)
  bm.free()
  ob = bpy.data.objects.new(name, me)
  bpy.context.scene.collection.objects.link(ob)
  return ob


def save(path):
  os.makedirs(os.path.dirname(path), exist_ok=True)
  bpy.ops.wm.save_as_mainfile(filepath=path, compress=True)
