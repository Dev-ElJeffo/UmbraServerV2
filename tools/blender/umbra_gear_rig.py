# umbra_gear_rig.py — modelo pronto + equipamentos → SKMs no esqueleto do Manequim UE5 (Blender 5.2)
#
# Uso (background, sempre sobre uma CÓPIA do .blend de origem):
#   blender.exe -b <classe>_src.blend --python tools/blender/umbra_gear_rig.py -- <classe> rig
#   blender.exe -b <classe>_rig.blend --python tools/blender/umbra_gear_rig.py -- <classe> qa|export|textures|icons [Peça,Peça]
#   blender.exe -b <classe>_rig.blend --python tools/blender/umbra_gear_rig.py -- <classe> extras
#
# Etapas:
#   rig       limpa, escala, encaixa o esqueleto, pesos do corpo e das peças, slots, tecido → <classe>_rig.blend
#   qa        poses de teste (agachar, passo, braço) em PNG
#   export    FBX por peça + conferência de ida e volta
#   textures  BC / ORM (R = 1) / N em PNG
#   icons     ICO_* 256 px transparentes
#   extras    peças entregues depois do rig (elmo, cabelos): mesma escala/posição, pesos do corpo já pronto
#             → salva no próprio <classe>_rig.blend (export/textures/icons depois, com a lista das peças)
#
# Guia: docs_main/GUIA_PIPELINE_MODELO_PRONTO_EQUIPAMENTO_UE561.md

import heapq
import json
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import umbra_char_lib as L  # noqa: E402
import umbra_basemesh_rigtest as RT  # noqa: E402

import bpy  # noqa: E402
import bmesh  # noqa: E402
import numpy as np  # noqa: E402
from mathutils import Matrix, Vector  # noqa: E402
from mathutils.bvhtree import BVHTree  # noqa: E402
from mathutils.kdtree import KDTree  # noqa: E402

# Alturas de `cloth` em metros do arquivo de ORIGEM (antes da escala); a lib converte.
#   cut  = abaixo disto a ilha principal vira seção Cloth (None = ilhas inteiras, ver island_top)
#   pin  = acima disto o tecido fica preso (Max Distance 0); hem = barra (Max Distance máximo)
#   keep_front = meia largura (m) do enfeite central da frente, que continua preso à pélvis
# `pieces`: nome do objeto de origem, ou tupla para juntar vários (par de luvas, par de botas).
# `subdivide`: cortes extras em peça de poucos polígonos que vira tecido.
CLASSES = {
  # Riggada antes deste script (umbra_barbarian_v2_fix.py): NÃO rodar a etapa `rig` nela. Daqui só saem
  # extras/qa/export/textures/icons. O rig fica em v2/ e as exportações em export_v2/.
  "barbarian": {
    "name": "Barbarian", "short": "Barb", "gender": "female", "tag": "F", "height": None,
    "rig_blend": "v2/barbarian_rig.blend", "export_sub": "export_v2",
    "pieces": {"Body": None, "Head": None, "Chest": None, "Pants": None, "Gloves": None, "Boots": None},
    "rules": {"Chest": "chest", "Pants": "pants", "Gloves": "arms", "Boots": "legs"},
    "icon_single": ["Gloves"],
    # Entregues depois do rig (2026-12-21), já encaixados na cabeça riggada (in_place: sem escala/deslocamento).
    "extras": {
      "src": "v2/barbarian_extras_src.blend", "in_place": True,
      "pieces": {"Helmet": "Mesh_0.005", "Hair1": "nv+toufa.005", "Hair2": "nv+toufa.007", "Hair3": "nv+toufa.009",
                 "Hair4": "nv+toufa.010", "Hair5": "nv+toufa.011"},
      "rules": {"Helmet": "head", "Hair1": "hair", "Hair2": "hair", "Hair3": "hair", "Hair4": "hair", "Hair5": "hair"}},
  },
  "alchemist": {
    "name": "Alchemist", "short": "Alch", "gender": "male", "tag": "M", "height": 1.85,
    "pieces": {
      "Body": "Mesh_0", "Head": "Mesh_0.001", "Coat": "Mesh_0.002", "Pants": "Mesh_0.003",
      "Gloves": "Mesh_0.005", "Boots": "Mesh_0.008", "Belt": "Mesh_0.010", "Goggles": "Mesh_0.011"},
    "rules": {"Coat": "chest", "Pants": "pants", "Gloves": "arms", "Boots": "legs", "Belt": "belt", "Goggles": "head"},
    # Cabelos entregues depois do rig (2026-12-21), no espaço de origem (escala 0,654): a cabeça dá o deslocamento.
    # Nenhum passa do queixo: regra `head`. O elmo do Alchemist continua sendo os óculos (Goggles).
    "extras": {
      "src": "alchemist_extras_src.blend", "ref": ("Head", "Mesh_0.001"),
      "pieces": {"Hair1": "hair02", "Hair2": "hair06", "Hair3": "hair09", "Hair4": "hair11", "Hair5": "hair4"},
      "rules": {"Hair1": "head", "Hair2": "head", "Hair3": "head", "Hair4": "head", "Hair5": "head"}},
    "cloth": {"piece": "Coat", "cut": 1.64, "pin": 1.46, "hem": 0.80},
  },
  "martial": {
    "name": "Martial", "short": "Mart", "gender": "male", "tag": "M", "height": None,
    "pieces": {
      "Body": "Mesh_0.018", "Head": "Mesh_0.002", "Chest": "Mesh_0.003", "Pants": "Mesh_0.004",
      "Skirt": "Mesh_0.005", "Gloves": "Mesh_0.006", "Boots": "Mesh_0.001"},
    "rules": {"Chest": "chest", "Pants": "pants", "Gloves": "arms", "Boots": "legs", "Skirt": "belt"},
    "sleeveless": ["Chest"],
    # Entregues depois do rig (2026-12-21), no espaço do modelo de origem: a cabeça dá o deslocamento.
    # Helmet = faixa com joia. Cabelos de pacote (sem HairGrad): 1 curto, 2 curto+barba, 3 longo, 4 longo+barba,
    # 5 careca+barba, 6 careca com costeleta. Nenhum passa da nuca: regra `head` (barba gira com a cabeça,
    # sem esticar para as costas).
    "extras": {
      "src": "martial_extras_src.blend", "ref": ("Head", "Mesh_0.002"),
      "pieces": {"Helmet": "Mesh_0", "Hair1": "4.002", "Hair2": "4.001", "Hair3": "unnamed_12.002",
                 "Hair4": "unnamed_12.001", "Hair5": "1.001", "Hair6": "3.001"},
      "rules": {"Helmet": "head", "Hair1": "head", "Hair2": "head", "Hair3": "head", "Hair4": "head", "Hair5": "head",
                "Hair6": "head"}},
    "cloth": {"piece": "Skirt", "cut": None, "island_top": 1.036, "pin": 0.96, "hem": 0.42},
  },
  "darkmage": {  # sem calça: a saia é a peça do slot das pernas
    "name": "DarkMage", "short": "Dark", "gender": "female", "tag": "F", "height": None,
    "pieces": {
      "Body": "Mesh_0.023", "Head": "Mesh_0.022", "Chest": "Mesh_0.021", "Skirt": "Mesh_0.007",
      "Gloves": ("Mesh_0.001", "Mesh_0.008"), "Boots": ("Mesh_0.002", "Mesh_0.010")},
    "rules": {"Chest": "chest", "Skirt": "belt", "Gloves": "arms", "Boots": "legs"},
    "subdivide": {"Skirt": 1},
    "icon_single": ["Gloves"],
    # Entregues depois do rig (2026-12-21), no espaço do modelo de origem: a cabeça dá o deslocamento.
    # Hair1/Hair5 reaproveitam as malhas da Templar (já com HairGrad); as outras recebem a HairGrad gerada.
    "extras": {
      "src": "darkmage_extras_src.blend", "ref": ("Head", "Mesh_0.022"),
      "pieces": {"Helmet": "Mesh_0", "Hair1": "nv+toufa.001", "Hair2": "nv+toufa.012", "Hair3": "nv+toufa.013",
                 "Hair4": "nv+toufa.014", "Hair5": "nv+toufa.006"},
      "rules": {"Helmet": "head", "Hair1": "hair", "Hair2": "hair", "Hair3": "hair", "Hair4": "hair", "Hair5": "hair"}},
    "cloth": {"piece": "Skirt", "cut": 0.97, "pin": 0.92, "hem": 0.20, "keep_front": 0.085},
  },
  # Capa (parte do peitoral) e tabardo (parte da saia): duas peças com tecido. Aqui `cloth` é uma lista e
  # `select` diz qual função escolhe os triângulos soltos (ver CLOTH_SELECT).
  "templar": {
    "name": "Templar", "short": "Temp", "gender": "female", "tag": "F", "height": None,
    "pieces": {
      "Body": "Mesh_0.007", "Head": "Mesh_0.005", "Chest": "Mesh_0.001", "Skirt": "Mesh_0.004",
      "Gloves": "Mesh_0.003", "Boots": "Mesh_0.002"},
    "rules": {"Chest": "chest", "Skirt": "belt", "Gloves": "arms", "Boots": "thighboots"},
    "rigid": {"Chest": 320, "Skirt": 0},
    "two_sided": True,  # capa, golas e canos têm o verso à vista e uma camada só
    "icon_single": ["Gloves"],
    "tassets": {"Skirt": {"top": 0.98, "low": 0.80}},
    # Entregues depois do rig (2026-12-21). ref = peça já riggada e a mesma no arquivo novo: dá a posição.
    "extras": {
      "src": "templar_extras_src.blend", "ref": ("Boots", "Mesh_0.002"),
      "pieces": {"Helmet": "Mesh_0", "Hair1": "nv+toufa.001", "Hair2": "nv+toufa.002", "Hair3": "nv+toufa.003",
                 "Hair4": "nv+toufa.004", "Hair5": "nv+toufa.006"},
      "rules": {"Helmet": "head", "Hair1": "hair", "Hair2": "hair", "Hair3": "hair", "Hair4": "hair", "Hair5": "hair"}},
    "cloth": [
      {"piece": "Chest", "select": "cape", "pin": 1.30, "hem": 0.22, "cols": 9, "rows": 16},
      {"piece": "Skirt", "select": "tabard", "pin": 0.88, "hem": 0.32, "max_edge": 0.045}],
  },
  # Modelo de origem em escala reduzida (1,16 m). Capuz com gola = elmo; cinto com aba longa atrás = Skirt
  # (vai junto do peitoral, como no Martial). A aba é aberta na frente e tem fenda atrás.
  "assassin": {
    "name": "Assassin", "short": "Assa", "gender": "male", "tag": "M", "height": 1.80,
    "pieces": {
      "Body": "Mesh_0", "Head": "Mesh_0.001", "Chest": "Mesh_0.002", "Skirt": "Mesh_0.003",
      "Pants": "Mesh_0.004", "Boots": "Mesh_0.005", "Gloves": "Mesh_0.006", "Hood": "Mesh_0.009"},
    "rules": {"Chest": "chest", "Skirt": "belt", "Pants": "pants", "Gloves": "arms", "Boots": "legs", "Hood": "hood"},
    "icon_single": ["Gloves"],
    # Cabelos entregues depois do rig (2026-12-22), no espaço de origem (escala 1,55): a cabeça dá o deslocamento.
    # 1 topete, 2 penteado para trás, 3 ondulado, 4 repartido, 5 longo até os ombros (regra `hair`; os outros `head`).
    "extras": {
      "src": "assassin_extras_src.blend", "ref": ("Head", "Mesh_0.001"),
      "pieces": {"Hair1": "5", "Hair2": "hair11", "Hair3": "hair01", "Hair4": "8.001", "Hair5": "Object_4.001"},
      "rules": {"Hair1": "head", "Hair2": "head", "Hair3": "head", "Hair4": "head", "Hair5": "hair"}},
    "cloth": {"piece": "Skirt", "cut": 0.625, "pin": 0.60, "hem": 0.215},
  },
}
MAX_DISTANCE_CM = 30.0  # fator para o "Copy From Vertex Color" (canal vermelho 0..1)
RIGID_ISLAND = 250  # ilhas menores que isto (fivelas, frascos) seguem um único conjunto de pesos


# ---------------------------------------------------------------- preparo

def _only(ob):
  bpy.ops.object.select_all(action='DESELECT')
  ob.hide_set(False)
  ob.select_set(True)
  bpy.context.view_layer.objects.active = ob


def tag_source_islands(ob):
  """Guarda em cada face o número da ilha original (antes da solda): separa capa, tabardo e placas."""
  bm = bmesh.new()
  bm.from_mesh(ob.data)
  lay = bm.faces.layers.int.new("uvi")
  for i, c in enumerate(sorted(L._islands(bm), key=len, reverse=True)):
    for v in c:
      for f in v.link_faces:
        f[lay] = i
  bm.to_mesh(ob.data)
  bm.free()


def weld(ob, dist=1e-5, boundary_dist=None, cuts=0):
  """Solda vértices duplicados preservando as normais customizadas (as costuras de UV ficam nos cantos).
  boundary_dist: solda extra só entre bordas abertas (anel do pescoço)."""
  me = ob.data
  nrm = np.empty(len(me.loops) * 3, dtype=np.float32)
  me.corner_normals.foreach_get("vector", nrm)
  at = me.attributes.get("_n") or me.attributes.new("_n", 'FLOAT_VECTOR', 'CORNER')
  at.data.foreach_set("vector", nrm)
  bm = bmesh.new()
  bm.from_mesh(me)
  bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=dist)
  seam = []
  if boundary_dist:
    tag = bm.verts.layers.int.new("_seam")  # criar a camada invalida referências: coletar depois
    ring = [v for v in bm.verts if v.is_boundary]
    for v in ring:
      v[tag] = 1
    bmesh.ops.remove_doubles(bm, verts=ring, dist=boundary_dist)
  bmesh.ops.dissolve_degenerate(bm, edges=bm.edges, dist=1e-6)
  loose = [v for v in bm.verts if not v.link_faces]
  bmesh.ops.delete(bm, geom=loose, context='VERTS')
  if cuts:  # "_n" é atributo de canto: a subdivisão interpola as normais originais
    bmesh.ops.subdivide_edges(bm, edges=bm.edges, cuts=cuts, use_grid_fill=True)
    bmesh.ops.triangulate(bm, faces=bm.faces)
  if boundary_dist:
    bm.verts.index_update()
    tag = bm.verts.layers.int.get("_seam")
    seam = [v.index for v in bm.verts if v[tag] and not v.is_boundary]
    bm.verts.layers.int.remove(tag)
  bm.to_mesh(me)
  bm.free()
  for p in me.polygons:
    p.use_smooth = True
  n = np.empty(len(me.loops) * 3, dtype=np.float32)
  me.attributes["_n"].data.foreach_get("vector", n)
  n = n.reshape(-1, 3)
  if seam:  # costura do pescoço: média das normais dos dois lados
    vi = np.empty(len(me.loops), dtype=np.int64)
    me.loops.foreach_get("vertex_index", vi)
    for i in seam:
      m = vi == i
      n[m] = n[m].mean(0)
  n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
  me.attributes.remove(me.attributes["_n"])
  me.normals_split_custom_set(n.tolist())
  return len(me.vertices)


def join_sources(objs):
  """Junta as partes de uma peça num objeto só, com um material e um UV."""
  for o in objs:
    o.data = o.data.copy()
    o.data.uv_layers[0].name = "UVMap"
  _only(objs[0])
  for o in objs:
    o.select_set(True)
  bpy.ops.object.join()
  me = objs[0].data
  tex = {n.image.name for m in me.materials for n in m.node_tree.nodes if n.type == 'TEX_IMAGE' and n.image}
  if len(tex) > 3:
    raise RuntimeError(f"{objs[0].name}: partes com texturas diferentes {tex}")
  for p in me.polygons:
    p.material_index = 0
  while len(me.materials) > 1:
    me.materials.pop(index=len(me.materials) - 1)
  return objs[0]


def import_ref(gender):
  """Manequim de referência: Quinn (feminino) ou Manny (masculino)."""
  col = L.ensure_collection("REF_Mannequin")
  if gender == "female":
    g = L.GENDERS[gender]
    for o in L.append_objects(L.QUINN_BLEND, [g["rig_empty"], "SKM_Quinn_Simple_LodGroup", "root", g["ref_mesh"]]):
      col.objects.link(o)
    bpy.context.view_layer.update()
    arm = L.armature_of(gender)
    arm.animation_data_clear()
    for pb in arm.pose.bones:
      pb.matrix_basis = Matrix.Identity(4)
    return arm
  bpy.ops.object.select_all(action='DESELECT')
  bpy.ops.import_scene.fbx(filepath=L.MANNY_FBX)
  for o in list(bpy.context.selected_objects):
    L.move_to_collection(o, col)
  for n in ("SKM_Manny_Simple_LOD0", "SKM_Manny_Simple_LOD2"):
    o = bpy.data.objects.get(n)
    if o:
      bpy.data.objects.remove(o, do_unlink=True)
  arm = L.armature_of(gender)
  arm.animation_data_clear()
  for pb in arm.pose.bones:
    pb.matrix_basis = Matrix.Identity(4)
  return arm


def prep(cfg):
  """Renomeia, aplica transforms, escala tudo junto, põe os pés em Z = 0 e centraliza no rig."""
  act = bpy.context.view_layer.objects.active
  if act and act.mode != 'OBJECT':  # arquivo salvo no modo de escultura/edição
    bpy.ops.object.mode_set(mode='OBJECT')
  keep = {}
  for part, src in cfg["pieces"].items():
    keep[part] = (join_sources([bpy.data.objects[n] for n in src]) if isinstance(src, tuple)
                  else bpy.data.objects[src])
  for o in list(bpy.data.objects):
    if o not in keep.values():
      bpy.data.objects.remove(o, do_unlink=True)
  for part, o in keep.items():
    o.parent = None
    o.name = o.data.name = f"{cfg['name']}_{part}"
    _only(o)
    bpy.ops.object.make_single_user(object=True, obdata=True)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
  mn, mx = L.world_bbox([keep["Body"], keep["Head"]])
  k = cfg["height"] / (mx.z - mn.z) if cfg["height"] else 1.0
  ref = import_ref(cfg["gender"])
  pel = L.bone_world(ref, "pelvis")
  body = keep["Body"]
  for o in keep.values():
    o.data.transform(Matrix.Scale(k, 4) @ Matrix.Translation((0, 0, -mn.z)))
    o.data.update()
  bpy.context.view_layer.update()
  V = L._verts_np(body)
  hz = 0.53 * (mx.z - mn.z) * k
  hip = V[(np.abs(V[:, 2] - hz) < 0.03) & (np.abs(V[:, 0]) < 0.25)]
  c = (hip.min(0) + hip.max(0)) / 2
  off = Vector((-c[0], pel.y - c[1], 0))
  for o in keep.values():
    o.data.transform(Matrix.Translation(off))
    o.data.update()
    if o not in (keep["Body"], keep["Head"]):
      tag_source_islands(o)
      weld(o, cuts=cfg.get("subdivide", {}).get(o.name.split("_", 1)[1], 0))
  bpy.context.scene["umbra_scale"] = k
  bpy.context.scene["umbra_z0"] = mn.z
  return keep, k


def join_head(cfg, keep):
  """Corpo + cabeça numa malha só (face attr `is_head`), com o anel do pescoço soldado."""
  body, head = keep["Body"], keep["Head"]
  for o, v in ((body, 0), (head, 1)):
    a = o.data.attributes.new("is_head", 'INT', 'FACE')
    a.data.foreach_set("value", [v] * len(o.data.polygons))
  _only(body)
  head.select_set(True)
  bpy.ops.object.join()
  body.name = "BODY_" + cfg["gender"]
  weld(body, boundary_dist=0.0015)
  return body


# ---------------------------------------------------------------- vizinhança entre ilhas (corpo em pedaços)

_LINKS = {}
_adj_lib, _adj_rt = L._adjacency, RT._adj


def _island_links(me, reach=0.03):
  """Pares de vértices próximos de ilhas diferentes (perna ↔ short ↔ tronco): tratados como vizinhos
  na limpeza/suavização dos pesos. Não altera a malha."""
  key = (me.name, len(me.vertices))
  if key in _LINKS:
    return _LINKS[key]
  bm = bmesh.new()
  bm.from_mesh(me)
  comp = np.zeros(len(bm.verts), int)
  cs = L._islands(bm)
  for i, c in enumerate(cs):
    for v in c:
      comp[v.index] = i
  co = [v.co.copy() for v in bm.verts]
  bm.free()
  out = []
  if len(cs) > 1:
    for a in range(len(cs)):
      ids = [i for i in range(len(co)) if comp[i] != a]
      kd = KDTree(len(ids))
      for i in ids:
        kd.insert(co[i], i)
      kd.balance()
      for i in np.nonzero(comp == a)[0].tolist():
        _, j, d = kd.find(co[i])
        if d is not None and d < reach:
          out.append((i, j))
  _LINKS[key] = out
  return out


def _with_links(adj, me):
  for a, b in _island_links(me):
    if b not in adj[a]:
      adj[a].append(b)
    if a not in adj[b]:
      adj[b].append(a)
  return adj


L._adjacency = lambda ob: _with_links(_adj_lib(ob), ob.data) if ob.name.startswith("BODY_") else _adj_lib(ob)
RT._adj = lambda me: _with_links(_adj_rt(me), me)


# ---------------------------------------------------------------- pesos

def read_w(ob, names):
  col = {n: i for i, n in enumerate(names)}
  g = {vg.index: col.get(vg.name) for vg in ob.vertex_groups}
  W = np.zeros((len(ob.data.vertices), len(names)))
  for v in ob.data.vertices:
    for x in v.groups:
      if g.get(x.group) is not None:
        W[v.index, g[x.group]] = x.weight
  return W


def write_w(ob, names, W, limit=8):
  W = W.copy()
  W[W < 0.01] = 0
  if W.shape[1] > limit:
    W[W < np.partition(W, -limit, axis=1)[:, -limit][:, None]] = 0
  W /= np.maximum(W.sum(1, keepdims=True), 1e-9)
  for vg in list(ob.vertex_groups):
    ob.vertex_groups.remove(vg)
  for j, n in enumerate(names):
    nz = np.nonzero(W[:, j] > 0)[0]
    if len(nz):
      vg = ob.vertex_groups.new(name=n)
      for i in nz.tolist():
        vg.add([i], float(W[i, j]), 'REPLACE')


def sample_w(P, src_V, src_T, src_W):
  """Pesos no ponto mais próximo da superfície (baricêntrica)."""
  bvh = BVHTree.FromPolygons([Vector(p) for p in src_V], src_T.tolist())
  out = np.zeros((len(P), src_W.shape[1]))
  for i, p in enumerate(P):
    loc, _, fi, _ = bvh.find_nearest(Vector(p))
    a, b, c = src_T[fi]
    A, e0, e1, e2 = src_V[a], src_V[b] - src_V[a], src_V[c] - src_V[a], np.array(loc) - src_V[a]
    d00, d01, d11, d20, d21 = e0 @ e0, e0 @ e1, e1 @ e1, e2 @ e0, e2 @ e1
    den = max(d00 * d11 - d01 * d01, 1e-14)
    w1, w2 = (d11 * d20 - d01 * d21) / den, (d00 * d21 - d01 * d20) / den
    out[i] = np.clip(np.array([1 - w1 - w2, w1, w2]), 0, 1) @ src_W[[a, b, c]]
  return out / np.maximum(out.sum(1, keepdims=True), 1e-9)


def tris_np(ob):
  me = ob.data
  me.calc_loop_triangles()
  t = np.empty(len(me.loop_triangles) * 3, dtype=np.int64)
  me.loop_triangles.foreach_get("vertices", t)
  return t.reshape(-1, 3)


def islands_np(ob):
  bm = bmesh.new()
  bm.from_mesh(ob.data)
  r = [[v.index for v in c] for c in L._islands(bm)]
  bm.free()
  return r


def bind(ob, arm):
  for m in list(ob.modifiers):
    if m.type == 'ARMATURE':
      ob.modifiers.remove(m)
  ob.modifiers.new("Armature", 'ARMATURE').object = arm
  mw = ob.matrix_world.copy()
  ob.parent = arm
  ob.matrix_world = mw


def face_field(body, near=0.015, far=0.045):
  """Rosto: 0 no anel do pescoço, 1 a partir de `far` metros PELA SUPERFÍCIE da cabeça. A mandíbula fica na
  altura do pescoço; só pela posição ela pegava peso dele e o queixo amassava ao girar a cabeça."""
  me = body.data
  face = np.zeros(len(me.polygons), dtype=np.int32)
  me.attributes["is_head"].data.foreach_get("value", face)
  hv, bv = np.zeros(len(me.vertices), bool), np.zeros(len(me.vertices), bool)
  for p in me.polygons:
    (hv if face[p.index] else bv)[list(p.vertices)] = True
  V = L._verts_np(body)
  dist = np.full(len(V), np.inf)
  heap = [(0.0, int(i)) for i in np.nonzero(hv & bv)[0]]
  for _, i in heap:
    dist[i] = 0
  adj = [[] for _ in V]
  for e in me.edges:
    a, b = e.vertices
    if hv[a] and hv[b]:
      w = float(np.linalg.norm(V[a] - V[b]))
      adj[a].append((b, w))
      adj[b].append((a, w))
  heapq.heapify(heap)
  while heap:
    d, i = heapq.heappop(heap)
    if d > dist[i]:
      continue
    for j, w in adj[i]:
      if d + w < dist[j]:
        dist[j] = d + w
        heapq.heappush(heap, (d + w, j))
  return np.where(hv, L._smoothstep(near, far, np.minimum(dist, 1.0)), 0.0)  # ilha solta (olho, dente) = 1


def neck_field(body, arm, ref_mesh, ref_arm, names):
  """Pescoço/cabeça: pesos do manequim como função só da posição. Corpo e cabeça recebem o mesmo valor
  no anel do encaixe, então a emenda não abre ao girar a cabeça."""
  L.pose_ref_to_rig(ref_arm, arm)
  P, T = L._eval_positions(ref_mesh)
  RW = read_w(ref_mesh, names)
  for pb in ref_arm.pose.bones:
    pb.matrix_basis = Matrix.Identity(4)
  bpy.context.view_layer.update()
  V = L._verts_np(body)
  W = read_w(body, names)
  z0, zh = L.bone_world(arm, "neck_01").z, L.bone_world(arm, "head").z
  s = L._smoothstep(z0 - 0.03, z0 + 0.03, V[:, 2])
  ids = np.nonzero((s > 0) & (np.abs(V[:, 0]) < 0.14))[0]
  F = sample_w(V[ids], P, T, RW)
  W[ids] = (1 - s[ids, None]) * W[ids] + s[ids, None] * F
  top = L._smoothstep(zh + 0.0, zh + 0.04, V[:, 2])  # rosto/crânio: 100% head
  top = np.maximum(top, face_field(body))
  h = np.zeros(len(names))
  h[names.index("head")] = 1
  W = (1 - top[:, None]) * W + top[:, None] * h
  write_w(body, names, W)


def _move(W, names, src, dst):
  """Passa o peso dos ossos `src` (prefixos) para `dst`."""
  for j, n in enumerate(names):
    if n.startswith(src) and n != dst:
      W[:, names.index(dst)] += W[:, j]
      W[:, j] = 0


def gear_rule(W, names, rule):
  if rule == "head":
    W[:] = 0
    W[:, names.index("head")] = 1
  elif rule == "hood":  # capuz com gola: cabeça no alto, pescoço e tronco na gola, nada de braço
    _move(W, names, ("upperarm", "lowerarm", "hand", "index", "middle", "ring", "pinky", "thumb"), "spine_05")
    _move(W, names, ("spine_01", "spine_02", "spine_03", "pelvis", "thigh"), "spine_04")
  elif rule == "hair":  # mechas: cabeça no alto; o que desce ao ombro/costas segue pescoço e tronco, nunca braço
    _move(W, names, ("clavicle", "upperarm", "lowerarm", "hand", "index", "middle", "ring", "pinky", "thumb"), "spine_05")
    _move(W, names, ("spine_01", "spine_02", "spine_03", "pelvis", "thigh"), "spine_04")
  elif rule == "chest":
    _move(W, names, ("neck_", "head"), "spine_05")
    _move(W, names, ("thigh", "calf"), "pelvis")
  elif rule == "belt":
    _move(W, names, ("thigh", "calf", "foot", "ball", "hand", "lowerarm", "index", "middle", "ring", "pinky", "thumb"), "pelvis")
    _move(W, names, ("spine_03", "spine_04", "spine_05", "upperarm", "clavicle"), "spine_02")
  elif rule in ("pants", "legs", "thighboots", "arms"):
    ok = {"thighboots": ("thigh", "calf", "foot", "ball"), "pants": ("pelvis", "spine", "thigh", "calf", "foot"), "legs": ("calf", "foot", "ball"), "arms": L.ARM_PREFIX}[rule]
    keep = np.array([n.startswith(ok) for n in names])
    K = W * keep
    good = K.sum(1) > 0.05
    W[good] = K[good]
  W /= np.maximum(W.sum(1, keepdims=True), 1e-9)
  return W


def strip_arm(W, V, arm, names, near=0.08, far=0.12):
  """Colete sem manga: a lateral abaixo da axila não segue o braço (senão abre como asa ao erguê-lo)."""
  for sfx, side in (("_l", 1), ("_r", -1)):
    a, b = (np.array(L.bone_world(arm, n + sfx)) for n in ("upperarm", "lowerarm"))
    t = np.clip((V - a) @ (b - a) / ((b - a) @ (b - a)), 0, 1)
    ax = a + t[:, None] * (b - a)
    f = L._smoothstep(near, far, np.linalg.norm(V - ax, axis=1)) * L._smoothstep(0.02, 0.08, a[2] - V[:, 2])
    f[(V[:, 0] - ax[:, 0]) * side > 0] = 0
    cols = [j for j, n in enumerate(names) if n.startswith(L.ARM_PREFIX) and n.endswith(sfx)]
    cut = W[:, cols].sum(1) * f
    W[:, cols] *= (1 - f)[:, None]
    W[:, names.index("spine_04")] += cut
  return W


def tasset_field(c, W, V, names):
  """Placas da saia: pélvis no cinto, coxa do próprio lado embaixo. Peso só pela altura (e lado), igual em
  todas as camadas, para placas, malha e couro subirem juntos com a perna sem se atravessar."""
  k, z0 = bpy.context.scene["umbra_scale"], bpy.context.scene["umbra_z0"]
  top, low = ((c[n] - z0) * k for n in ("top", "low"))
  t = L._smoothstep(top, low, V[:, 2]) if top < low else 1 - L._smoothstep(low, top, V[:, 2])
  t = t * L._smoothstep(0.05, 0.10, np.abs(V[:, 0]))  # fivela e cintos cruzados ficam na pélvis
  F = np.zeros_like(W)
  r = L._smoothstep(-0.03, 0.03, V[:, 0])
  F[:, names.index("thigh_l")], F[:, names.index("thigh_r")] = r, 1 - r
  return (1 - t[:, None]) * W + t[:, None] * F


def weigh_gear(cfg, keep, body, arm, names):
  BV, BT, BW = L._verts_np(body), tris_np(body), read_w(body, names)
  rep = {}
  for part, rule in cfg["rules"].items():
    ob = keep[part]
    GV = L._verts_np(ob)
    W = gear_rule(sample_w(GV, BV, BT, BW), names, rule)
    if part in cfg.get("sleeveless", ()):
      W = strip_arm(W, GV, arm, names)
    adj = _adj_lib(ob)
    for _ in range(2):  # suavização leve: a peça tem outra topologia que o corpo
      W = 0.5 * W + 0.5 * np.array([W[a].mean(0) if a else W[i] for i, a in enumerate(adj)])
    if part in cfg.get("tassets", {}):
      W = tasset_field(cfg["tassets"][part], W, GV, names)
    n = 0
    rigid = cfg.get("rigid", {}).get(part, 400 if rule == "belt" else RIGID_ISLAND)
    for c in islands_np(ob):  # fivelas, frascos e bolsas não deformam
      if len(c) <= rigid:
        W[c] = W[c].mean(0)
        n += 1
    write_w(ob, names, W)
    bind(ob, arm)
    rep[part] = {"verts": len(ob.data.vertices), "ilhas_rigidas": n}
  return rep


def rig(cfg, keep):
  g, rep = cfg["gender"], {}
  rig_name = "SKM_Umbra_" + cfg["tag"]
  body = join_head(cfg, keep)
  ref_mesh = bpy.data.objects[L.GENDERS[g]["ref_mesh"]]

  def fit():
    _, arm, _ = L.build_fitted_rig(g, body, rig_name)
    ref_arm = bpy.data.objects["REF_root"]
    rep["dedos"] = {k: v for k, v in L.fit_joints.report.items() if not k.startswith("M")}
    L.pose_ref_to_rig(ref_arm, arm)
    L.transfer_weights(body, ref_mesh, arm)
    for pb in ref_arm.pose.bones:
      pb.matrix_basis = Matrix.Identity(4)
    bpy.context.view_layer.update()
    return arm, ref_arm

  arm, ref_arm = fit()
  names = [b.name for b in arm.data.bones]
  weigh_gear(cfg, keep, body, arm, names)
  gear = [keep[p] for p in cfg["rules"]]
  rep["maos"] = L.align_hands_to_rig(body, arm, ref_arm, ref_mesh, extra=gear)
  for o in gear:
    mw = o.matrix_world.copy()
    o.parent = None
    o.matrix_world = mw
    for m in list(o.modifiers):
      o.modifiers.remove(m)
  L.reset_rig(g, rig_name)
  arm, ref_arm = fit()
  rep["pesos"] = L.transfer_weights_spread(body, ref_mesh, arm, ref_arm)
  rep["braco"] = RT.clean_arm_weights(body, arm)
  for sfx in ("_l", "_r"):
    for n in ("lowerarm", "upperarm"):
      if n + sfx not in body.vertex_groups:
        body.vertex_groups.new(name=n + sfx)
  rep["cotovelo"] = RT.elbow_blend(body, arm)
  neck_field(body, arm, ref_mesh, ref_arm, names)
  rep["pecas"] = weigh_gear(cfg, keep, body, arm, names)
  return body, arm, names, rep


def finish_body(cfg, keep, body, arm):
  """Separa a cabeça e cria os 5 slots de região (cópias do material de pele)."""
  src = {m.name: m for m in body.data.materials}
  head = L.split_head(body, f"{cfg['name']}_Head")
  body.name = body.data.name = f"{cfg['name']}_Body"
  a = body.data.attributes.get("is_head")
  if a:
    body.data.attributes.remove(a)
  a = head.data.attributes.get("is_head")
  if a:
    head.data.attributes.remove(a)
  mats = list(src.values())  # [0] = corpo, [1] = cabeça (ordem do join)
  head.data.materials.clear()
  head.data.materials.append(mats[1])
  for s in L.BODY_SLOTS:
    m = mats[0].copy()
    m.name = s
  keep["Body"], keep["Head"] = body, head
  return L.assign_body_slots(body, arm)


# ---------------------------------------------------------------- tecido

def _cloth_z(c, k):
  z0 = bpy.context.scene["umbra_z0"]
  f = lambda v: None if v is None else (v - z0) * k
  return {n: f(c.get(n)) for n in ("cut", "pin", "hem", "island_top")}


def skirt_field(P, arm, names, z):
  """Pesos-base da parte solta: pélvis no alto, coxas crescendo para a barra (mais nos lados)."""
  t = np.clip((z["pin"] - P[:, 2]) / (z["pin"] - z["hem"]), 0, 1) ** 0.8
  s = L._smoothstep(0.03, 0.15, np.abs(P[:, 0]))
  wt = t * (0.5 + 0.3 * s)
  own = 0.5 + 0.5 * s
  W = np.zeros((len(P), len(names)))
  left = P[:, 0] >= 0
  il, ir = names.index("thigh_l"), names.index("thigh_r")
  W[:, il] = wt * np.where(left, own, 1 - own)
  W[:, ir] = wt * np.where(left, 1 - own, own)
  W[:, names.index("pelvis")] = 1 - wt
  return W


def max_dist(Z, z):
  """0 (preso) .. 1 (barra): rampa suave a partir de `pin`."""
  t = np.clip((z["pin"] - Z) / (z["pin"] - z["hem"]), 0, 1)
  return t * t * (3 - 2 * t) * 0.35 + t * 0.65


class _Shell:
  """Superfície externa da parte solta, consultada por raio horizontal em direção ao eixo do corpo."""

  def __init__(self, V, T, yc):
    self.bvh = BVHTree.FromPolygons([Vector(p) for p in V], T.tolist())
    self.yc = yc

  def radial(self, phi, z):  # phi = 0 atrás (+Y); positivo = +X; ±pi = frente
    d = Vector((math.sin(phi), math.cos(phi), 0))
    o = Vector((0, self.yc, z))
    loc, _, _, dist = self.bvh.ray_cast(o + d * 2.0, -d, 2.0)
    return None if loc is None else 2.0 - dist

  def front(self, x, z):
    loc, _, _, _ = self.bvh.ray_cast(Vector((x, -3, z)), Vector((0, 1, 0)), 3.0 + self.yc)
    return None if loc is None else loc.y


def _fill(a):
  """Preenche NaN de um vetor por interpolação (mantém os extremos)."""
  a = np.array(a, float)
  ok = ~np.isnan(a)
  return np.interp(np.arange(len(a)), np.nonzero(ok)[0], a[ok]) if ok.any() else a


def _smooth1(a, n=2):
  for _ in range(n):
    b = np.pad(a, 1, mode='edge')
    a = 0.25 * b[:-2] + 0.5 * a + 0.25 * b[2:]
  return a


def build_proxy(V, T, yc, ztop, zlow, ribbons=(), cols=12, rows=14):
  """Malha de simulação de UMA camada (grade) que segue a superfície externa: duas metades unidas atrás
  até o início da fenda; `ribbons` = triângulos de cada fita da frente (grade própria). Retorna (verts, quads)."""
  sh = _Shell(V, T, yc)
  zs = np.linspace(ztop, zlow, 60)
  ph = np.radians(np.arange(0, 180, 1.0))
  verts, quads = [], []
  halves = {}
  for side in (1, -1):
    R = np.full((len(zs), len(ph)), np.nan)
    for i, z in enumerate(zs):
      for j, p in enumerate(ph):
        r = sh.radial(side * p, z)
        if r is not None:
          R[i, j] = r
    hit = ~np.isnan(R)
    back = ph < 0.6
    edge = _fill([ph[np.nonzero(h)[0].max()] if h.any() and h[~back].any() else np.nan for h in hit])
    slit = _fill([ph[np.nonzero(h & back)[0].min()] if (h & back).any() else np.nan for h in hit])
    halves[side] = (R, hit, _smooth1(edge), slit)
  slit_open = [max(halves[1][3][i], halves[-1][3][i]) > math.radians(1.5) for i in range(len(zs))]
  ztop_slit = next((zs[i] for i in range(len(zs)) if all(slit_open[i:])), zs[-1] - 1)
  grid = {}
  for side in (1, -1):
    R, hit, edge, slit = halves[side]
    rr = np.array([_fill(r) if np.isfinite(r).any() else r for r in R])
    for j in range(len(ph)):  # linhas sem nenhum acerto herdam a linha de cima
      rr[:, j] = _fill(rr[:, j])
    us = np.linspace(0, 1, cols + 1)
    bot = []
    for u in us:
      low = ztop
      for i, z in enumerate(zs):
        p = slit[i] + u * (edge[i] - slit[i])
        jj = int(round(math.degrees(p)))
        w = hit[i, max(0, jj - 2):jj + 3]
        if w.any():
          low = z
      bot.append(low)
    for c, u in enumerate(us):
      for q in range(rows + 1):
        z = ztop + (bot[c] - ztop) * q / rows
        e, s = np.interp(-z, -zs, edge), np.interp(-z, -zs, slit)
        if c == 0 and z >= ztop_slit - 1e-6:
          s = 0.0
        p = s + u * (e - s)
        col = min(math.degrees(p), len(ph) - 1)
        j0 = int(col)
        j1 = min(j0 + 1, len(ph) - 1)
        ra, rb = np.interp(-z, -zs, rr[:, j0]), np.interp(-z, -zs, rr[:, j1])
        r = ra + (rb - ra) * (col - j0)
        key = ("m", q) if c == 0 and s == 0.0 else (side, c, q)
        if key not in grid:
          grid[key] = len(verts)
          verts.append((side * r * math.sin(p), yc + r * math.cos(p), z))
        grid[(side, c, q)] = grid[key]
    for c in range(cols):
      for q in range(rows):
        f = (grid[(side, c, q)], grid[(side, c, q + 1)], grid[(side, c + 1, q + 1)], grid[(side, c + 1, q)])
        quads.append(f if side > 0 else f[::-1])
  for rt in ribbons:
    sh = _Shell(V, rt, yc)
    used = V[np.unique(rt)]
    xs = np.linspace(used[:, 0].min(), used[:, 0].max(), 60)
    lo, hi, ys, zz = [], [], [], []
    for z in np.linspace(used[:, 2].max() - 0.003, used[:, 2].min() + 0.003, 60):
      h = [(x, sh.front(x, z)) for x in xs]
      h = [(x, y) for x, y in h if y is not None]
      if not h:
        continue
      lo.append(h[0][0])
      hi.append(h[-1][0])
      ys.append(float(np.median([y for _, y in h])))
      zz.append(z)
    if len(zz) < 4:
      continue
    zz = np.array(zz)
    lo, hi, ys = _smooth1(np.array(lo)), _smooth1(np.array(hi)), _smooth1(np.array(ys))
    base = len(verts)
    for q in range(rows + 1):
      z = zz[0] + (zz[-1] - zz[0]) * q / rows
      f = lambda arr: float(np.interp(-z, -zz, arr))
      x0, x1 = f(lo), f(hi)
      if x1 - x0 < 0.02:
        m = (x0 + x1) / 2
        x0, x1 = m - 0.01, m + 0.01
      for c in range(4):
        verts.append((x0 + (x1 - x0) * c / 3, f(ys), z))
    for q in range(rows):
      for c in range(3):
        i = base + q * 4 + c
        quads.append((i, i + 4, i + 5, i + 1))
  return verts, quads


def cape_field(P, arm, names):
  """Capa: presa na parte alta das costas, pélvis na cintura e um pouco das coxas na barra."""
  z5, zp, zk = (L.bone_world(arm, n).z for n in ("spine_05", "pelvis", "calf_l"))
  z = P[:, 2]
  up, low = L._smoothstep(zp, z5, z), 0.5 * (1 - L._smoothstep(zk, zp, z))
  r = L._smoothstep(-0.12, 0.12, P[:, 0])
  W = np.zeros((len(P), len(names)))
  W[:, names.index("spine_05")] = up
  W[:, names.index("pelvis")] = (1 - up) * (1 - low)
  W[:, names.index("thigh_l")], W[:, names.index("thigh_r")] = (1 - up) * low * r, (1 - up) * low * (1 - r)
  return W


def face_colors(ob):
  """Cor média da textura em cada face."""
  nt = ob.data.materials[0].node_tree
  im = next(n.image for n in nt.nodes if n.type == 'TEX_IMAGE' and n.image and
            any(l.to_node.type == 'BSDF_PRINCIPLED' for s in n.outputs for l in s.links))
  w, h = im.size
  px = np.empty(w * h * 4, dtype=np.float32)
  im.pixels.foreach_get(px)
  px = px.reshape(h, w, 4)
  uv = np.empty(len(ob.data.loops) * 2, dtype=np.float32)
  ob.data.uv_layers[0].data.foreach_get("uv", uv)
  uv = uv.reshape(-1, 2)
  out = np.zeros((len(ob.data.polygons), 3))
  for p in ob.data.polygons:
    q = uv[list(p.loop_indices)]
    q = np.vstack([q * 0.7 + q.mean(0) * 0.3, q.mean(0)]) % 1
    out[p.index] = px[(q[:, 1] * h).astype(int) % h, (q[:, 0] * w).astype(int) % w, :3].mean(0)
  return out


def select_cape(ob, arm, k, z0):
  """Faces da capa: azuis atrás do peitoral, e tudo que desce abaixo dele."""
  P = np.array([p.center for p in ob.data.polygons])
  C = face_colors(ob)
  blue = (C[:, 2] > C[:, 0] * 1.25) & (C[:, 2] > C[:, 1] * 1.15)
  main = isl_attr(ob) == 0
  z = P[:, 2] / k + z0
  return [largest_patch(ob, main & (z < 1.36) & ((z < 1.085) | (blue & (P[:, 1] > L.bone_world(arm, "spine_04").y))))]


def patches(ob, sel):
  """Pedaços contínuos (por vértice) de uma seleção de faces, do maior para o menor."""
  polys = ob.data.polygons
  by_v = {}
  for i in np.nonzero(sel)[0].tolist():
    for v in polys[i].vertices:
      by_v.setdefault(v, []).append(i)
  seen, out = set(), []
  for s in np.nonzero(sel)[0].tolist():
    if s in seen:
      continue
    seen.add(s)
    st, comp = [s], []
    while st:
      f = st.pop()
      comp.append(f)
      for v in polys[f].vertices:
        for g in by_v[v]:
          if g not in seen:
            seen.add(g)
            st.append(g)
    out.append(comp)
  return sorted(out, key=len, reverse=True)


def largest_patch(ob, sel):
  """Maior pedaço contínuo da seleção: descarta faces soltas da mesma cor (malha da manga, colarinho)."""
  out = np.zeros(len(sel), bool)
  out[patches(ob, sel)[0]] = True
  return out


def select_tabard(ob, arm, k, z0):
  """Tabardo: tira da frente (com as fitas e os pingentes) e tira de trás. Cortando a saia logo abaixo do
  cinto, cada tira vira um pedaço estreito e separado das placas."""
  V, polys, y = L._verts_np(ob), ob.data.polygons, L.bone_world(arm, "pelvis").y
  low = np.array([V[list(p.vertices), 2].max() / k + z0 < 0.909 for p in polys])
  front, back = np.zeros(len(polys), bool), np.zeros(len(polys), bool)
  for c in patches(ob, low):
    q = V[np.unique(np.concatenate([polys[f].vertices for f in c]))]
    if np.abs(q[:, 0]).max() < 0.107 * k and q[:, 2].min() / k + z0 < 0.80:
      (front if q[:, 1].mean() < y else back)[c] = True
  return [front, back]


CLOTH_SELECT = {"cape": select_cape, "tabard": select_tabard}


def isl_attr(ob):
  a = np.zeros(len(ob.data.polygons), dtype=np.int32)
  ob.data.attributes["uvi"].data.foreach_get("value", a)
  return a


def refine(ob, sel, max_edge):
  """Divide as arestas longas da parte solta (pano com poucos polígonos dobra em quinas). Mantém pesos, UV e
  normais interpolados."""
  me = ob.data
  nrm = np.empty(len(me.loops) * 3, dtype=np.float32)
  me.corner_normals.foreach_get("vector", nrm)
  me.attributes.new("_n", 'FLOAT_VECTOR', 'CORNER').data.foreach_set("vector", nrm)
  me.attributes.new("_s", 'INT', 'FACE').data.foreach_set("value", sel.astype(np.int32))
  bm = bmesh.new()
  bm.from_mesh(me)
  for _ in range(4):
    lay = bm.faces.layers.int["_s"]
    es = [e for e in bm.edges if e.calc_length() > max_edge and any(f[lay] for f in e.link_faces)]
    if not es:
      break
    bmesh.ops.subdivide_edges(bm, edges=es, cuts=1)
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
  bm.to_mesh(me)
  bm.free()
  n = np.empty(len(me.loops) * 3, dtype=np.float32)
  me.attributes["_n"].data.foreach_get("vector", n)
  n = n.reshape(-1, 3)
  n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
  s = np.zeros(len(me.polygons), dtype=np.int32)
  me.attributes["_s"].data.foreach_get("value", s)
  me.attributes.remove(me.attributes["_n"])
  me.attributes.remove(me.attributes["_s"])
  me.normals_split_custom_set(n.tolist())
  return s


def panel_grid(V, T, side, cols, rows):
  """Grade de uma camada para uma tira vista de frente (side = -1) ou de trás (+1)."""
  bvh = BVHTree.FromPolygons([Vector(p) for p in V], T.tolist())
  used = V[np.unique(T)]
  zs = np.linspace(used[:, 2].max() - 0.002, used[:, 2].min() + 0.004, 60)
  xs = np.linspace(used[:, 0].min(), used[:, 0].max(), 80)
  lo, hi, zz, hits = [], [], [], []
  for z in zs:
    h = [(x, bvh.ray_cast(Vector((x, 3 * side, z)), Vector((0, -side, 0)), 6.0)[0]) for x in xs]
    h = [(x, p.y) for x, p in h if p is not None]
    if h:
      lo.append(h[0][0])
      hi.append(h[-1][0])
      zz.append(z)
      hits.append(h)
  zz, lo, hi = np.array(zz), _smooth1(np.array(lo), 3), _smooth1(np.array(hi), 3)
  verts, quads = [], []
  for q in range(rows + 1):
    z = zz[0] + (zz[-1] - zz[0]) * q / rows
    x0, x1 = np.interp(-z, -zz, lo), np.interp(-z, -zz, hi)
    if x1 - x0 < 0.03:
      x0, x1 = (x0 + x1) / 2 - 0.015, (x0 + x1) / 2 + 0.015
    h = hits[int(np.argmin(np.abs(zz - z)))]
    hx, hy = np.array(h).T
    for c in range(cols + 1):
      x = x0 + (x1 - x0) * c / cols
      verts.append((float(x), float(np.interp(x, hx, hy)), float(z)))
  for q in range(rows):
    for c in range(cols):
      i = q * (cols + 1) + c
      f = (i, i + cols + 1, i + cols + 2, i + 1)
      quads.append(f if side < 0 else f[::-1])
  return verts, quads


def add_cloth_select(cfg, spec, keep, arm, names):
  """Como add_cloth, para partes soltas escolhidas por função (capa, tabardo)."""
  k, z0 = bpy.context.scene["umbra_scale"], bpy.context.scene["umbra_z0"]
  z = _cloth_z(spec, k)
  ob = keep[spec["piece"]]
  groups = CLOTH_SELECT[spec["select"]](ob, arm, k, z0)
  if spec.get("max_edge"):
    lab = sum((i + 1) * g.astype(int) for i, g in enumerate(groups))
    lab = refine(ob, lab, spec["max_edge"])
    groups = [lab == i + 1 for i in range(len(groups))]
  me = ob.data
  V, T = L._verts_np(ob), np.array([list(p.vertices) for p in me.polygons])
  yc = L.bone_world(arm, "pelvis").y
  cape = spec["select"] == "cape"
  field = cape_field if cape else (lambda P, a, n: skirt_field(P, a, n, z))
  if cape:
    pv, pq = build_proxy(V, T[groups[0]], yc, z["pin"] + 0.04, V[np.unique(T[groups[0]]), 2].min() + 0.003,
                         cols=spec["cols"], rows=spec["rows"])
  else:
    pv, pq = [], []
    for g, side, rows in zip(groups, (-1, 1), (14, 11)):
      a, b = panel_grid(V, T[g], side, 6, rows)
      pq += [tuple(i + len(pv) for i in f) for f in b]
      pv += a
  sel = np.any(groups, axis=0)
  loose = np.zeros(len(V), bool)
  loose[np.unique(T[sel])] = True
  W, F = read_w(ob, names), field(V, arm, names)
  # preso: vértices da borda de cima compartilhados com a parte fixa mantêm o peso dela
  shared = np.zeros(len(V), bool)
  shared[np.unique(T[~sel])] = True
  top = 1 - L._smoothstep(z["pin"], z["pin"] + 0.05 * k, V[:, 2])
  b = np.where(loose, top if cape else 1.0, 0.0)
  b[shared & (V[:, 2] > z["pin"])] = 0
  W = (1 - b[:, None]) * W + b[:, None] * F
  for c in islands_np(ob):  # pingentes
    if len(c) < 130 and loose[c].all():
      W[c] = W[c].mean(0)
  cm = me.materials[0].copy()
  cm.name = "Cloth"
  me.materials.append(cm)
  for i in np.nonzero(sel)[0].tolist():
    me.polygons[i].material_index = 1
  write_w(ob, names, W)
  px = make_proxy(ob, pv, pq, field, arm, names)
  mask_cloth(ob, np.where(loose, max_dist(V[:, 2], z), 0.0))
  mask_cloth(px, max_dist(np.array(pv)[:, 2], z))
  return {"faces_cloth": int(sel.sum()), "verts_cloth": int(loose.sum()), "proxy_verts": len(pv), "proxy_quads": len(pq)}


def make_proxy(ob, pv, pq, field, arm, names):
  pm = bpy.data.meshes.new(ob.name + "_Proxy")
  pm.from_pydata(pv, [], pq)
  pm.materials.append(bpy.data.materials.get("ClothProxy") or bpy.data.materials.new("ClothProxy"))
  pm.uv_layers.new(name=ob.data.uv_layers[0].name)
  for p in pm.polygons:
    p.use_smooth = True
  px = bpy.data.objects.new(ob.name + "_Proxy", pm)
  ob.users_collection[0].objects.link(px)
  write_w(px, names, field(np.array(pv), arm, names))
  bind(px, arm)
  return px


def mask_cloth(o, md):
  at = o.data.color_attributes.new("ClothMask", 'FLOAT_COLOR', 'POINT')
  c = np.zeros((len(md), 4), dtype=np.float32)
  c[:, 0] = md
  c[:, 3] = 1
  at.data.foreach_set("color", c.ravel())
  o.data.color_attributes.active_color = at


def add_cloth(cfg, keep, arm, names):
  """Cria a seção `Cloth` (parte visível) e a seção `ClothProxy` (simulação), com o Max Distance gravado
  no canal vermelho da cor de vértice."""
  if isinstance(cfg["cloth"], list):
    return {c["piece"]: add_cloth_select(cfg, c, keep, arm, names) for c in cfg["cloth"]}
  k = bpy.context.scene["umbra_scale"]
  z = _cloth_z(cfg["cloth"], k)
  ob = keep[cfg["cloth"]["piece"]]
  me = ob.data
  V = L._verts_np(ob)
  W = read_w(ob, names)
  isl = sorted(islands_np(ob), key=len, reverse=True)
  loose = np.zeros(len(V), bool)  # vértices da parte solta
  rib = {True: np.zeros(len(V), bool), False: np.zeros(len(V), bool)}
  if z["cut"] is not None:
    main = np.zeros(len(V), bool)
    main[isl[0]] = True
    loose = main & (V[:, 2] < z["cut"])
    band = L._smoothstep(z["cut"] + 0.06, z["cut"], V[:, 2]) * main  # costura com o resto da peça
    if cfg["cloth"].get("keep_front"):
      emblem = (np.abs(V[:, 0]) < cfg["cloth"]["keep_front"] * k) & (V[:, 1] < L.bone_world(arm, "pelvis").y - 0.03)
      loose &= ~emblem
      band[emblem] = 0
  else:
    yb = L.bone_world(arm, "pelvis").y - 0.05
    for c in isl:
      if V[c, 2].max() < z["island_top"] and V[c, 2].min() < z["pin"] - 0.02:
        loose[c] = True
        if V[c, 1].max() < yb:  # fita solta da frente (esquerda ou direita)
          rib[V[c, 0].mean() > 0][c] = True
    band = loose.astype(float)
  F = skirt_field(V, arm, names, z)
  W = (1 - band[:, None]) * W + band[:, None] * F
  polys = [p for p in me.polygons if all(loose[i] for i in p.vertices)]
  cm = me.materials[0].copy()
  cm.name = "Cloth"
  me.materials.append(cm)
  for p in polys:
    p.material_index = 1
  tri = tris_np(ob)
  tri = tri[loose[tri].all(1)]
  yc = L.bone_world(arm, "pelvis").y
  ztop = (z["cut"] if z["cut"] is not None else V[loose, 2].max()) - 0.005
  is_rib = rib[True] | rib[False]
  sheet = tri[~is_rib[tri].any(1)]
  ribbons = [t for t in (tri[m[tri].all(1)] for m in rib.values()) if len(t)]
  pv, pq = build_proxy(V, sheet, yc, ztop, V[np.unique(sheet), 2].min() + 0.003, ribbons)
  pm = bpy.data.meshes.new(ob.name + "_Proxy")
  pm.from_pydata(pv, [], pq)
  pm.materials.append(bpy.data.materials.get("ClothProxy") or bpy.data.materials.new("ClothProxy"))
  pm.uv_layers.new(name=me.uv_layers[0].name)
  for p in pm.polygons:
    p.use_smooth = True
  px = bpy.data.objects.new(ob.name + "_Proxy", pm)
  ob.users_collection[0].objects.link(px)
  write_w(ob, names, W)
  PV = np.array(pv)
  write_w(px, names, skirt_field(PV, arm, names, z))
  for o, vz in ((ob, V[:, 2]), (px, PV[:, 2])):
    md = max_dist(vz, z)
    if o is ob:
      md = np.where(loose, md, 0.0)
    at = o.data.color_attributes.new("ClothMask", 'FLOAT_COLOR', 'POINT')
    c = np.zeros((len(vz), 4), dtype=np.float32)
    c[:, 0] = md
    c[:, 3] = 1
    at.data.foreach_set("color", c.ravel())
    o.data.color_attributes.active_color = at
  bind(px, arm)
  return {"verts_cloth": int(loose.sum()), "faces_cloth": len(polys), "proxy_verts": len(pv), "proxy_quads": len(pq)}


# ---------------------------------------------------------------- QA

def _rot(arm, bone, axis, deg):
  pb = arm.pose.bones[bone]
  aw = arm.matrix_world
  piv = aw @ pb.head
  T = Matrix.Translation(piv) @ Matrix.Rotation(math.radians(deg), 4, axis) @ Matrix.Translation(-piv)
  pb.matrix = aw.inverted() @ T @ aw @ pb.matrix
  bpy.context.view_layer.update()


POSES = {  # rotações em eixos do mundo (frente = -Y)
  "rest": [],
  "passo": [("thigh_l", 'X', -45), ("calf_l", 'X', 40), ("thigh_r", 'X', 25), ("calf_r", 'X', 15),
            ("upperarm_l", 'X', 25), ("upperarm_r", 'X', -35), ("lowerarm_r", 'X', -50), ("head", 'Z', 35)],
  "agacha": [("pelvis", 'X', 10), ("thigh_l", 'X', -80), ("thigh_r", 'X', -80), ("calf_l", 'X', 85), ("calf_r", 'X', 85),
             ("spine_03", 'X', 15)],
  "braco": [("upperarm_l", 'Y', -70), ("lowerarm_l", 'Y', -50), ("upperarm_r", 'Y', 45), ("spine_03", 'Z', 25), ("hand_r", 'X', -45)],
}


def qa(cfg, out, hide=(), views=("front", "side", "back")):
  arm = bpy.data.objects["root"]
  objs = [o for o in bpy.data.objects if o.type == 'MESH' and o.name.startswith(cfg["name"] + "_")]
  show = [o for o in objs if not o.name.endswith("_Proxy") and o.name.split("_", 1)[1] not in hide]
  for o in bpy.data.objects:
    if o.type == 'MESH':
      o.hide_render = o not in show
  bpy.context.scene.display.shading.show_backface_culling = False
  for n, pose in POSES.items():
    for pb in arm.pose.bones:
      pb.matrix_basis = Matrix.Identity(4)
    bpy.context.view_layer.update()
    for p in pose:
      _rot(arm, *p)
    L.qa_render(f"{out}_{n}", objs=show, res=(900, 900), views=views)
  for pb in arm.pose.bones:
    pb.matrix_basis = Matrix.Identity(4)


# ---------------------------------------------------------------- saída

def out_dir(cfg, sub=""):
  d = f"{L.ART_ROOT}/{cfg['name'].lower()}_{cfg['tag'].lower()}/{cfg.get('export_sub', 'export')}" + ("/" + sub if sub else "")
  os.makedirs(d, exist_ok=True)
  return d


def export(cfg, parts=None):
  arm = bpy.data.objects["root"]
  rep = {}
  for part in parts or cfg["pieces"]:
    ob = bpy.data.objects[f"{cfg['name']}_{part}"]
    old = ob.name
    px = bpy.data.objects.get(old + "_Proxy")
    tmp = ob
    if px:  # junta a malha de simulação numa cópia (o .blend mantém as duas separadas)
      tmp = ob.copy()
      tmp.data = ob.data.copy()
      ob.users_collection[0].objects.link(tmp)
      p2 = px.copy()
      p2.data = px.data.copy()
      ob.users_collection[0].objects.link(p2)
      _only(tmp)
      p2.select_set(True)
      bpy.ops.object.join()
    name = f"SK_Umbra{cfg['tag']}_{cfg['name']}_{part}"
    ob.name = old + "_tmpname" if tmp is not ob else ob.name
    tmp.name = name
    tmp.hide_set(False)
    for m in tmp.data.materials:  # duas peças com tecido: a segunda viraria "Cloth.001" no UE
      if m.name.startswith("Cloth."):
        bpy.data.materials["Cloth"].name = "_Cloth"
        m.name = "Cloth"
    path = f"{out_dir(cfg)}/{name}.fbx"
    L.export_fbx_ue(arm, [tmp], path, colors_type='LINEAR')
    W = np.array([sum(g.weight for g in v.groups) for v in tmp.data.vertices])
    rep[part] = {"tris": L.tri_count(tmp), "slots": [m.name for m in tmp.data.materials],
                 "sem_peso": int((W < 0.99).sum()), **L.roundtrip_check(path, arm, tmp)}
    if tmp is not ob:
      bpy.data.objects.remove(tmp, do_unlink=True)
    ob.name = old
  return rep


def textures(cfg, parts=None):
  d = out_dir(cfg, "textures")
  rep = {}
  for part in parts or cfg["pieces"]:
    ob = bpy.data.objects[f"{cfg['name']}_{part}"]
    nt = ob.data.materials[0].node_tree
    for n in nt.nodes:
      if n.type != 'TEX_IMAGE' or not n.image:
        continue
      tos = {l.to_node.type for s in n.outputs for l in s.links}
      kind = "BC" if 'BSDF_PRINCIPLED' in tos else ("ORM" if tos & {'SEPARATE_COLOR', 'SEPRGB'} else ("N" if 'NORMAL_MAP' in tos else None))
      if not kind:
        continue
      im = n.image
      w, h = im.size
      px = np.empty(w * h * 4, dtype=np.float32)
      im.pixels.foreach_get(px)
      px = px.reshape(-1, 4)
      stat = [round(float(x), 3) for x in px[::97, :3].mean(0)]
      if kind == "ORM":
        px[:, 0] = 1.0  # glTF: R não tem oclusão (≈0) e deixaria o personagem preto
      px[:, 3] = 1.0
      o = bpy.data.images.new("_out", w, h, alpha=False, float_buffer=False)
      o.colorspace_settings.name = im.colorspace_settings.name
      o.pixels.foreach_set(px.ravel())
      o.filepath_raw = f"{d}/T_{cfg['short']}_{cfg['tag']}_{part}_{kind}.png"
      o.file_format = 'PNG'
      o.save()
      bpy.data.images.remove(o)
      rep[f"{part}_{kind}"] = [w, h, stat]
  return rep


def icons(cfg, parts=None):
  sc = bpy.context.scene
  cam = bpy.data.objects.new("_ICON_CAM", bpy.data.cameras.new("_ICON_CAM"))
  sc.collection.objects.link(cam)
  cam.data.type = 'ORTHO'
  cam.data.clip_end = 20
  for n, rot, e in (("KEY", (50, 0, -35), 4.0), ("FILL", (70, 0, 140), 1.5), ("RIM", (-60, 0, 180), 2.5)):
    li = bpy.data.objects.new("_ICON_" + n, bpy.data.lights.new("_ICON_" + n, 'SUN'))
    li.data.energy = e
    li.rotation_euler = [math.radians(a) for a in rot]
    sc.collection.objects.link(li)
  sc.render.engine = 'BLENDER_EEVEE'
  sc.render.film_transparent = True
  sc.render.resolution_x = sc.render.resolution_y = 256
  sc.render.resolution_percentage = 100
  sc.render.image_settings.file_format = 'PNG'
  sc.render.image_settings.color_mode = 'RGBA'
  sc.view_settings.view_transform = 'Standard'
  sc.view_settings.look = 'None'
  sc.camera = cam
  if cfg.get("two_sided"):
    for m in bpy.data.materials:
      m.use_backface_culling = False
  yr, pr = math.radians(-30), math.radians(15)
  d = Vector((math.sin(yr) * math.cos(pr), -math.cos(yr) * math.cos(pr), math.sin(pr)))
  for part in parts or cfg["rules"]:
    ob = bpy.data.objects[f"{cfg['name']}_{part}"]
    for o in bpy.data.objects:
      if o.type == 'MESH':
        o.hide_render = o is not ob
    P = L._verts_np(ob)
    if part in cfg.get("icon_single", ()):  # par muito afastado: o ícone mostra só um lado
      full = ob
      ob = full.copy()
      ob.data = full.data.copy()
      ob.name = "_ICON_SINGLE"
      sc.collection.objects.link(ob)
      bm = bmesh.new()
      bm.from_mesh(ob.data)
      bmesh.ops.delete(bm, geom=[v for v in bm.verts if v.co.x > 0], context='VERTS')
      bm.to_mesh(ob.data)
      bm.free()
      full.hide_render = True
      P = P[P[:, 0] <= 0]
    c = Vector((P.min(0) + P.max(0)) / 2)
    cam.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
    R = np.array(cam.rotation_euler.to_matrix())
    uv = (P - np.array(c)) @ R[:, :2]
    ctr = (uv.max(0) + uv.min(0)) / 2
    cam.location = c + d * 5 + Vector(R[:, 0] * ctr[0] + R[:, 1] * ctr[1])
    cam.data.ortho_scale = float((uv.max(0) - uv.min(0)).max()) * 1.12
    sc.render.filepath = f"{out_dir(cfg, 'icons')}/ICO_{cfg['short']}_{cfg['tag']}_{part}.png"
    bpy.ops.render.render(write_still=True)
    if ob.name.startswith("_ICON_SINGLE"):
      bpy.data.objects.remove(ob, do_unlink=True)


def _world_from_basis(o):
  """Matriz de mundo pela cadeia de pais. Objeto recém-carregado de outro .blend ainda não foi avaliado:
  o matrix_world dele vale a identidade."""
  m = o.matrix_basis.copy()
  if o.parent:
    m = _world_from_basis(o.parent) @ o.matrix_parent_inverse @ m
  return m


def add_extras(cfg):
  """Elmo/cabelos entregues depois: mesma transformação do prep (escala, Z0 e deslocamento medido na peça `ref`),
  pesos amostrados do corpo + cabeça já riggados, regra por peça. Mechas de cabelo não viram ilha rígida."""
  ex = cfg["extras"]
  arm = bpy.data.objects["root"]
  names = [b.name for b in arm.data.bones]
  in_place = ex.get("in_place", False)
  src = f"{L.ART_ROOT}/{cfg['name'].lower()}_{cfg['tag'].lower()}/{ex['src']}"
  ref_part, ref_src = ex.get("ref", (None, None))
  want = ([] if in_place else [ref_src]) + list(ex["pieces"].values())
  with bpy.data.libraries.load(src) as (df, dt):
    dt.objects = [n for n in df.objects if n in want]
  body = bpy.data.objects[f"{cfg['name']}_Body"]
  col = body.users_collection[0]
  got = {o.name: o for o in dt.objects if o}
  for o in got.values():
    col.objects.link(o)
    mw = _world_from_basis(o)  # peça presa a um vazio (ex.: Sketchfab_model do .glb): mantém a posição no mundo
    o.parent = None
    o.matrix_world = mw
    _only(o)
    bpy.ops.object.make_single_user(object=True, obdata=True)
    if o.data.shape_keys:  # expressões de pacote (mouthOpen...): não seguem a transformação e viram morph quebrado
      o.shape_key_clear()
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
  if in_place:  # o artista já encaixou as peças sobre o personagem riggado
    S, off = Matrix.Identity(4), Vector((0, 0, 0))
    rep = {"deslocamento": [0, 0, 0], "in_place": True}
  else:
    k, z0 = bpy.context.scene["umbra_scale"], bpy.context.scene["umbra_z0"]
    S = Matrix.Scale(k, 4) @ Matrix.Translation((0, 0, -z0))
    ref = got[ref_src]
    ref.data.transform(S)
    bpy.context.view_layer.update()
    a_mn, a_mx = L.world_bbox([ref])
    b_mn, b_mx = L.world_bbox([bpy.data.objects[f"{cfg['name']}_{ref_part}"]])
    off = (b_mn - a_mn + b_mx - a_mx) / 2
    rep = {"deslocamento": [round(x, 4) for x in off], "erro_ref_mm": round(((b_mn - a_mn) - (b_mx - a_mx)).length * 1000, 2)}
    bpy.data.objects.remove(ref, do_unlink=True)
  head_bvh = _head_bvh(bpy.data.objects[f"{cfg['name']}_Head"])
  BV, BT, BW, n0 = [], [], [], 0
  for o in (body, bpy.data.objects[f"{cfg['name']}_Head"]):
    BV.append(L._verts_np(o))
    BT.append(tris_np(o) + n0)
    BW.append(read_w(o, names))
    n0 += len(o.data.vertices)
  BV, BT, BW = np.concatenate(BV), np.concatenate(BT), np.concatenate(BW)
  for part, srcn in ex["pieces"].items():
    ob = got[srcn]
    old = bpy.data.objects.get(f"{cfg['name']}_{part}")
    if old:  # rodar de novo substitui a peça
      bpy.data.objects.remove(old, do_unlink=True)
    ob.name = ob.data.name = f"{cfg['name']}_{part}"
    ob.data.transform(Matrix.Translation(off) @ S)
    ob.data.update()
    bpy.context.view_layer.update()  # sem isto a malha avaliada (bbox/amostragem) ainda vê a posição de origem
    weld(ob)
    rule = ex["rules"][part]
    GV = L._verts_np(ob)
    W = gear_rule(sample_w(GV, BV, BT, BW), names, rule)
    adj = _adj_lib(ob)
    for _ in range(6 if rule == "hair" else 2):
      W = 0.5 * W + 0.5 * np.array([W[a].mean(0) if a else W[i] for i, a in enumerate(adj)])
    W = gear_rule(W, names, rule)
    if rule != "hair":
      for c in islands_np(ob):
        if len(c) <= RIGID_ISLAND:
          W[c] = W[c].mean(0)
    write_w(ob, names, W)
    bind(ob, arm)
    mn, mx = L.world_bbox([ob])
    top = [names[j] for j in np.argsort(-W.sum(0))[:4] if W[:, j].sum() > 0]
    rep[part] = {"verts": len(ob.data.vertices), "z": [round(mn.z, 3), round(mx.z, 3)], "ossos": top}
    if rule == "hair" or part.startswith("Hair"):
      rep[part]["hairgrad"] = ensure_hair_grad(ob, head_bvh)
  return rep


def _head_bvh(head):
  """BVH da cabeça riggada em coordenadas de mundo (pose de repouso)."""
  M = head.matrix_world
  return BVHTree.FromPolygons([M @ v.co for v in head.data.vertices], [tuple(p.vertices) for p in head.data.polygons])


def ensure_hair_grad(ob, head_bvh):
  """M_Umbra_Hair lê a cor de vértice R `HairGrad` (0 = raiz, 1 = ponta). Se a malha não trouxer, gera pela
  distância até a cabeça (o 98º percentil vira 1) e deixa a camada ativa para o FBX."""
  me = ob.data
  if "HairGrad" in me.color_attributes:
    return "da origem"
  M = ob.matrix_world
  d = np.array([head_bvh.find_nearest(M @ v.co)[3] or 0.0 for v in me.vertices], dtype=np.float32)
  top = float(np.percentile(d, 98)) or 1.0
  g = np.clip(d / top, 0.0, 1.0)
  ca = me.color_attributes.new("HairGrad", 'FLOAT_COLOR', 'POINT')
  col = np.stack([g, g, g, np.ones_like(g)], 1).ravel()
  ca.data.foreach_set("color", col)
  me.color_attributes.active_color = ca
  me.color_attributes.render_color_index = me.color_attributes.find("HairGrad")
  return {"gerada": True, "dist_max_cm": round(top * 100, 1), "media": round(float(g.mean()), 2)}


def main():
  cls, stage, *rest = sys.argv[sys.argv.index("--") + 1:]
  cfg = CLASSES[cls]
  blend = f"{L.ART_ROOT}/{cls}_{cfg['tag'].lower()}/{cfg.get('rig_blend', cls + '_rig.blend')}"
  if stage == "rig":
    keep, k = prep(cfg)
    body, arm, names, rep = rig(cfg, keep)
    rep["escala"] = k
    rep["slots"] = finish_body(cfg, keep, body, arm)
    rep["tecido"] = add_cloth(cfg, keep, arm, names)
    for o in bpy.data.collections["REF_Mannequin"].objects:
      o.hide_render = True
      o.hide_set(True)
    L.save(blend)
  elif stage == "extras":
    rep = add_extras(CLASSES[cls])
    L.save(blend)
  elif stage == "qa":
    qa(cfg, rest[0], hide=rest[1].split(",") if len(rest) > 1 else ())
    rep = {}
  else:
    parts = rest[0].split(",") if rest else None
    rep = {"export": export, "textures": textures, "icons": icons}[stage](cfg, parts)
  print("REPORT " + json.dumps(rep, ensure_ascii=False, default=str))


if __name__ == "__main__":
  main()
