# umbra_barbarian_v2_fix.py — correções da Barbarian V2 (olho sem peso, emenda do pescoço, saia com proxy)
#
# Uso (background, sobre uma CÓPIA do .blend já com rig):
#   blender.exe -b barbarian_src.blend --python tools/blender/umbra_barbarian_v2_fix.py -- <prefixo_png_qa>
#
# Salva D:/UmbraArt/characters/barbarian_f/v2/barbarian_rig.blend e exporta Body, Head e Pants em export_v2/.
# Guia: docs_main/GUIA_SAIA_TECIDO_CHAOS_UE561.md

import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import umbra_char_lib as L  # noqa: E402
import umbra_gear_rig as G  # noqa: E402

import bpy  # noqa: E402
import numpy as np  # noqa: E402
from mathutils import Matrix, Vector  # noqa: E402

ROOT = "D:/UmbraArt/characters/barbarian_f"
# Alturas em metros (a malha já está na escala final); ver G.CLASSES.
CLOTH_Z = {"cut": 0.985, "pin": 0.955, "hem": 0.68, "island_top": 1.03}


def ring(ob, other, dist=0.0012):
  """Pares (i, j): vértices de borda de `ob` encostados na borda de `other`."""
  def border(o):
    n = {}
    for p in o.data.polygons:
      for e in p.edge_keys:
        n[e] = n.get(e, 0) + 1
    return np.array(sorted({i for e, c in n.items() if c == 1 for i in e}))
  a, b = border(ob), border(other)
  d = np.linalg.norm(L._verts_np(ob)[a][:, None] - L._verts_np(other)[b][None], axis=2)
  ok = d.min(1) < dist
  return a[ok], b[d.argmin(1)[ok]]


def fix_head_weights(head, names):
  """Ilhas sem peso (olho esquerdo) ficavam presas na raiz: vão para o osso head."""
  W = G.read_w(head, names)
  bad = W.sum(1) < 0.5
  W[bad] = 0
  W[bad, names.index("head")] = 1
  G.write_w(head, names, W)
  return int(bad.sum())


def fix_neck(body, head, arm, names):
  """Corpo e cabeça recebem o mesmo campo de pesos (função só da posição) em volta da emenda."""
  ref_mesh, ref_arm = bpy.data.objects[L.GENDERS["female"]["ref_mesh"]], bpy.data.objects["REF_root"]
  for o in (ref_mesh, ref_arm):
    o.hide_set(False)
  L.pose_ref_to_rig(ref_arm, arm)
  P, T = L._eval_positions(ref_mesh)
  RW = G.read_w(ref_mesh, names)
  for pb in ref_arm.pose.bones:
    pb.matrix_basis = Matrix.Identity(4)
  bpy.context.view_layer.update()

  hi, bi = ring(head, body)
  VB, VH = L._verts_np(body), L._verts_np(head)
  z0 = VB[bi, 2].min()
  for ob, V in ((body, VB), (head, VH)):
    W = G.read_w(ob, names)
    if ob is body:  # some para os ombros e para baixo
      s = L._smoothstep(z0 - 0.07, z0 - 0.005, V[:, 2]) * (1 - L._smoothstep(0.075, 0.13, np.abs(V[:, 0])))
    else:  # some ao chegar no queixo
      s = 1 - L._smoothstep(z0 + 0.04, z0 + 0.075, V[:, 2])
    ids = np.nonzero(s > 0)[0]
    W[ids] = (1 - s[ids, None]) * W[ids] + s[ids, None] * G.sample_w(V[ids], P, T, RW)
    G.write_w(ob, names, W)
  # anel: mesma posição, mesmo peso e mesma normal dos dois lados
  WB, WH = G.read_w(body, names), G.read_w(head, names)
  WH[hi] = WB[bi]
  # queixo/nuca: a amostragem salta do pescoço para a mandíbula; difunde pela malha com o anel fixo
  adj = G._adj_lib(head)
  f = 1 - L._smoothstep(z0 + 0.075, z0 + 0.125, VH[:, 2])
  f[hi] = 0
  for _ in range(40):
    M = np.array([WH[a].mean(0) if a else WH[i] for i, a in enumerate(adj)])
    WH += 0.6 * f[:, None] * (M - WH)
  G.write_w(head, names, WH)
  inv = head.matrix_world.inverted()
  nb, nh = corner_normals(body), corner_normals(head)
  vb, vh = loop_verts(body), loop_verts(head)
  RB, RH = np.array(body.matrix_world.to_3x3().normalized()), np.array(head.matrix_world.to_3x3().normalized())
  for j in np.unique(bi):
    hs = hi[bi == j]
    mb, mh = vb == j, np.isin(vh, hs)
    n = (nb[mb] @ RB.T).mean(0) + (nh[mh] @ RH.T).mean(0)
    n /= max(np.linalg.norm(n), 1e-9)
    nb[mb], nh[mh] = n @ RB, n @ RH
    for h in hs:
      head.data.vertices[h].co = inv @ Vector(VB[j])
  head.data.update()
  body.data.normals_split_custom_set(nb.tolist())
  head.data.normals_split_custom_set(nh.tolist())
  return {"anel": len(hi)}


def corner_normals(ob):
  n = np.empty(len(ob.data.loops) * 3, dtype=np.float32)
  ob.data.corner_normals.foreach_get("vector", n)
  return n.reshape(-1, 3).astype(float)


def loop_verts(ob):
  v = np.empty(len(ob.data.loops), dtype=np.int64)
  ob.data.loops.foreach_get("vertex_index", v)
  return v


def components(tri):
  p = {int(i): int(i) for i in np.unique(tri)}

  def f(a):
    while p[a] != a:
      p[a] = p[p[a]]
      a = p[a]
    return a
  for a, b, c in tri.tolist():
    p[f(a)] = f(b)
    p[f(b)] = f(c)
  out = {}
  for i in p:
    out.setdefault(f(i), []).append(i)
  return sorted(out.values(), key=len, reverse=True)


def skirt(ob, arm, names):
  """Refaz a seção Cloth (abas + enfeites pendurados) e cria a ClothProxy."""
  z, me = CLOTH_Z, ob.data
  V, W = L._verts_np(ob), G.read_w(ob, names)
  isl = sorted(G.islands_np(ob), key=len, reverse=True)
  main = np.zeros(len(V), bool)
  main[isl[0]] = True
  sheet_v = main & (V[:, 2] < z["cut"])
  loose = sheet_v.copy()
  for c in isl[1:]:  # presas, rebites e tira pendurados seguem o pano; fivela e cinto não
    if V[c, 2].max() < z["island_top"] and V[c, 2].min() < z["pin"] - 0.02:
      loose[c] = True
  band = np.where(main, L._smoothstep(z["cut"] + 0.06, z["cut"], V[:, 2]), loose.astype(float))
  F = G.skirt_field(V, arm, names, z)
  G.write_w(ob, names, (1 - band[:, None]) * W + band[:, None] * F)
  for p in me.polygons:
    p.material_index = 1 if all(loose[i] for i in p.vertices) else 0

  tri = G.tris_np(ob)
  tri = tri[sheet_v[tri].all(1)]
  yc = L.bone_world(arm, "pelvis").y
  front = np.zeros(len(V), bool)  # painel central da frente: grade própria
  for top in np.arange(z["cut"], 0.84, -0.01):  # perto do cinto as abas se juntam: descer até o painel se soltar
    comps = components(tri[(V[tri, 2] < top).all(1)])
    for c in comps:
      if np.abs(V[c, 0]).max() < 0.13 and V[c, 1].max() < yc - 0.04 and V[c, 2].min() < 0.6:
        front[c] = True
    if front.any():
      break
  rib, sheet = tri[front[tri].all(1)], tri[~front[tri].any(1)]
  pv, pq = G.build_proxy(V, sheet, yc, z["cut"] - 0.005, V[np.unique(sheet), 2].min() + 0.003, [rib] if len(rib) else [])
  pm = bpy.data.meshes.new(ob.name + "_Proxy")
  pm.from_pydata(pv, [], pq)
  pm.materials.append(bpy.data.materials.new("ClothProxy"))
  pm.uv_layers.new(name=me.uv_layers[0].name)
  for p in pm.polygons:
    p.use_smooth = True
  px = bpy.data.objects.new(ob.name + "_Proxy", pm)
  ob.users_collection[0].objects.link(px)
  PV = np.array(pv)
  G.write_w(px, names, G.skirt_field(PV, arm, names, z))
  for o, vz in ((ob, V[:, 2]), (px, PV[:, 2])):
    md = G.max_dist(vz, z)
    if o is ob:
      md = np.where(loose, md, 0.0)
    for a in list(o.data.color_attributes):
      o.data.color_attributes.remove(a)
    at = o.data.color_attributes.new("ClothMask", 'FLOAT_COLOR', 'POINT')
    c = np.zeros((len(vz), 4), dtype=np.float32)
    c[:, 0], c[:, 3] = md, 1
    at.data.foreach_set("color", c.ravel())
    o.data.color_attributes.active_color = at
  G.bind(px, arm)
  area = [p.area * 1e4 for p in pm.polygons]
  return {"componentes": [len(c) for c in comps], "painel_frente": [int(front.sum()), round(float(top), 3)], "verts_cloth": int(loose.sum()),
          "proxy": [len(pv), len(pq)], "area_min_cm2": round(min(area), 2)}


def neck_gap(body, head, arm, hi, bi):
  """Maior abertura da emenda (mm) em poses de cabeça e pescoço."""
  def ev(o):
    e = o.evaluated_get(bpy.context.evaluated_depsgraph_get())
    m = e.to_mesh()
    r = np.array([e.matrix_world @ v.co for v in m.vertices])
    e.to_mesh_clear()
    return r
  out = {}
  for n, pose in (("rest", []), ("cabeca_tras", [("head", 'X', -30)]), ("cabeca_lado", [("head", 'Z', 50)]),
                  ("pescoco", [("neck_01", 'X', 25), ("head", 'X', 20)]),
                  ("clavicula", [("clavicle_l", 'Y', -25), ("clavicle_r", 'Y', 25)])):
    for pb in arm.pose.bones:
      pb.matrix_basis = Matrix.Identity(4)
    bpy.context.view_layer.update()
    for q in pose:
      G._rot(arm, *q)
    out[n] = round(float(np.linalg.norm(ev(head)[hi] - ev(body)[bi], axis=1).max() * 1000), 3)
  for pb in arm.pose.bones:
    pb.matrix_basis = Matrix.Identity(4)
  bpy.context.view_layer.update()
  return out


def export(arm, parts):
  rep = {}
  for part in parts:
    ob = bpy.data.objects["Barbarian_" + part]
    px = bpy.data.objects.get(ob.name + "_Proxy")
    cp = []
    for s in (ob, px):
      if s:
        c = s.copy()
        c.data = s.data.copy()
        ob.users_collection[0].objects.link(c)
        cp.append(c)
    G._only(cp[0])
    if px:
      cp[1].select_set(True)
      bpy.ops.object.join()
    tmp = cp[0]
    tmp.name = "SK_UmbraF_Barbarian_" + part
    path = f"{ROOT}/export_v2/{tmp.name}.fbx"
    L.export_fbx_ue(arm, [tmp], path, colors_type='LINEAR')
    W = np.array([sum(g.weight for g in v.groups) for v in tmp.data.vertices])
    rep[part] = {"tris": L.tri_count(tmp), "slots": [m.name for m in tmp.data.materials],
                 "sem_peso": int((W < 0.99).sum()), **L.roundtrip_check(path, arm, tmp)}
    bpy.data.objects.remove(tmp, do_unlink=True)
  return rep


def main():
  out = sys.argv[sys.argv.index("--") + 1]
  arm = bpy.data.objects["root"]
  names = [b.name for b in arm.data.bones]
  body, head, pants = (bpy.data.objects["Barbarian_" + n] for n in ("Body", "Head", "Pants"))
  hi, bi = ring(head, body)
  rep = {"antes_mm": neck_gap(body, head, arm, hi, bi), "olho": fix_head_weights(head, names)}
  rep["pescoco"] = fix_neck(body, head, arm, names)
  rep["depois_mm"] = neck_gap(body, head, arm, hi, bi)
  rep["saia"] = skirt(pants, arm, names)
  for o in list(bpy.data.objects):
    if o.name.startswith(("REF_root", "SKM_Quinn")):
      o.hide_set(True)
      o.hide_render = True
  bpy.ops.wm.save_as_mainfile(filepath=f"{ROOT}/v2/barbarian_rig.blend")
  if out != "-":
    G.qa({"name": "Barbarian"}, out)
  rep["export"] = export(arm, ("Body", "Head", "Pants"))
  print("REPORT " + json.dumps(rep, ensure_ascii=False, default=str))


if __name__ == "__main__":
  main()
