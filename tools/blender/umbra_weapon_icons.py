# umbra_weapon_icons.py — ícones 256 px das armas lendárias nível 50 (4 cores), sem abrir o UE (Blender 5.2)
#
# Uso (não salva .blend nenhum):
#   blender.exe -b --factory-startup --python tools/blender/umbra_weapon_icons.py -- [Classe ...] [--out <pasta>]
#
# Entrada: D:/UmbraArt/weapons/export/SM_<Classe>_<Arma>_Legend.fbx (gerados por umbra_weapons.py)
# Cores e acabamento: lidos de tools/ue/import_weapons.py (COLOR/FINISH), os mesmos das MIs do UE.
# Saída: <out>/ICO_Weapon_<Classe>_<Cor>.png (padrão D:/UmbraArt/weapons/export/icons)
# Depois: tools/ue/import_weapon_icons.py (UE) e www/umbra_api/scripts/set_level50_weapon_icons.sql
# Guia: docs_main/GUIA_ARMAS_E_ANIMACOES_UE561.md
import ast
import math
import os
import sys

import bpy
import numpy as np
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = "D:/UmbraArt/weapons/export/"
COLORS = ("Black", "Blue", "Purple", "Green")
# Peças de cada arma no ícone: a primeira é a principal; as outras ficam atrás, deslocadas para a esquerda
PIECES = {"Barbarian": ["Axe"], "DarkMage": ["Scythe"], "Alchemist": ["Mace"], "Assassin": ["Dagger", "Dagger"],
          "Templar": ["Sword", "Shield"], "Martial": ["Cestus_R", "Cestus_L"]}
SLOTS = ("Metal", "Trim", "Grip", "Glow")


def weapon_tables():
  """COLOR e FINISH de import_weapons.py (o arquivo importa unreal, então só o AST é lido)."""
  src = open(os.path.join(HERE, "..", "ue", "import_weapons.py"), encoding="utf-8").read()
  out = {}
  for node in ast.parse(src).body:
    if isinstance(node, ast.Assign) and isinstance(node.targets[0], ast.Name) and node.targets[0].id in ("COLOR", "FINISH"):
      v = node.value
      if node.targets[0].id == "COLOR":  # dict(Metal=(...), ...) por cor
        out["COLOR"] = {ast.literal_eval(k): {kw.arg: ast.literal_eval(kw.value) for kw in d.keywords}
                        for k, d in zip(v.keys, v.values)}
      else:
        out["FINISH"] = ast.literal_eval(v)
  return out["COLOR"], out["FINISH"]


def import_fbx(path):
  before = set(bpy.data.objects)
  if hasattr(bpy.ops.wm, "fbx_import"):
    bpy.ops.wm.fbx_import(filepath=path)
  else:
    bpy.ops.import_scene.fbx(filepath=path)
  obs = [o for o in bpy.data.objects if o not in before and o.type == 'MESH']
  if not obs:
    raise RuntimeError("FBX sem malha: " + path)
  if len(obs) > 1:
    for o in obs:
      o.select_set(o is not None)
    bpy.context.view_layer.objects.active = obs[0]
    bpy.ops.object.join()
  ob = obs[0]
  ob.parent = None
  ob.data.transform(ob.matrix_world)
  ob.matrix_world = Matrix()
  return ob


def verts(ob):
  a = np.empty(len(ob.data.vertices) * 3, np.float32)
  ob.data.vertices.foreach_get("co", a)
  return a.reshape(-1, 3).astype(np.float64)


POINT_UP = ("Sword",)  # espada: a guarda é a parte larga, então a regra inverte (ponta para cima)


def lay_flat(ob, piece=""):
  """Maior eixo na diagonal da tela, face mais larga virada para a câmera (que olha para +Y)."""
  P = verts(ob)
  c = P.mean(0)
  w, V = np.linalg.eigh(np.cov((P - c).T))
  e1, e2, e3 = V[:, 2], V[:, 1], V[:, 0]
  t, wid = (P - c) @ e1, np.abs((P - c) @ e2)
  if (wid[t < 0].mean() > wid[t > 0].mean()) != piece.startswith(POINT_UP):  # cabeça larga para cima; lâmina com a ponta para cima
    e1, e2 = -e1, -e2
  s = math.sqrt(.5)
  dst = np.array([[s, 0, s], [-s, 0, s], [0, -1, 0]])  # e1, e2, e3 no mundo
  R = dst.T @ np.array([e1, e2, e3])
  if np.linalg.det(R) < 0:
    R = dst.T @ np.array([e1, e2, -e3])
  M = Matrix([list(R[0]) + [0], list(R[1]) + [0], list(R[2]) + [0], [0, 0, 0, 1]]) @ Matrix.Translation(Vector(-c))
  ob.data.transform(M)


def paint(ob, cls, col, colors, finish, tag):
  if "_slots" not in ob:  # 1ª cor: guarda o slot original (MW_Metal...), depois os materiais viram _ICOMAT_*
    names = [m.name if m else "" for m in ob.data.materials]
    sl = [next((s for s in SLOTS if n.startswith("MW_" + s)), "") for n in names]
    if not all(sl):
      raise RuntimeError(f"{ob.name}: slot sem MW_*: {names}")
    ob["_slots"] = sl
  for i, sl in enumerate(ob["_slots"]):
    nm = f"_ICOMAT_{tag}_{sl}"
    mt = bpy.data.materials.get(nm) or bpy.data.materials.new(nm)
    mt.use_nodes = True
    b = next(n for n in mt.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    rgb = colors[col][sl]
    met, rough = finish[sl][0], finish[sl][1]
    b.inputs["Base Color"].default_value = (*rgb, 1)
    b.inputs["Metallic"].default_value = met
    b.inputs["Roughness"].default_value = rough
    b.inputs["Emission Color"].default_value = (*rgb, 1)
    b.inputs["Emission Strength"].default_value = 1.2 if sl == "Glow" else 0.0
    ob.data.materials[i] = mt


def scene_setup():
  sc = bpy.context.scene
  cam = bpy.data.objects.new("_ICON_CAM", bpy.data.cameras.new("_ICON_CAM"))
  sc.collection.objects.link(cam)
  cam.data.type = 'ORTHO'
  cam.data.clip_start, cam.data.clip_end = .01, 200
  cam.rotation_euler = (math.radians(90), 0, 0)  # olha para +Y
  # Mesma luz dos ícones dos conjuntos (umbra_gear_rig.icons), girada para a câmera frontal
  for n, rot, e in (("KEY", (55, 0, -35), 4.0), ("FILL", (70, 0, 140), 1.5), ("RIM", (-60, 0, 180), 2.5)):
    li = bpy.data.objects.new("_ICON_" + n, bpy.data.lights.new("_ICON_" + n, 'SUN'))
    li.data.energy = e
    li.rotation_euler = [math.radians(a) for a in rot]
    sc.collection.objects.link(li)
  w = sc.world or bpy.data.worlds.new("W")
  sc.world = w
  w.use_nodes = True
  bg = next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND')
  bg.inputs[0].default_value = (.35, .35, .38, 1)  # ambiente para o metal não ficar preto
  bg.inputs[1].default_value = .6
  sc.render.engine = 'BLENDER_EEVEE'
  sc.render.film_transparent = True
  sc.render.resolution_x = sc.render.resolution_y = 256
  sc.render.resolution_percentage = 100
  sc.render.image_settings.file_format = 'PNG'
  sc.render.image_settings.color_mode = 'RGBA'
  sc.view_settings.view_transform = 'Standard'
  sc.view_settings.look = 'None'
  sc.camera = cam
  return sc, cam


def frame(cam, obs):
  P = np.vstack([verts(o) @ np.array(o.matrix_world)[:3, :3].T + np.array(o.matrix_world.translation) for o in obs])
  lo, hi = P.min(0), P.max(0)
  c = (lo + hi) / 2
  cam.location = Vector((c[0], lo[1] - 50, c[2]))
  cam.data.ortho_scale = float(max(hi[0] - lo[0], hi[2] - lo[2])) * 1.12


def main():
  args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
  out = SRC + "icons"
  if "--out" in args:
    i = args.index("--out")
    out = args[i + 1]
    del args[i:i + 2]
  classes = args or list(PIECES)
  os.makedirs(out, exist_ok=True)
  colors, finish = weapon_tables()
  for o in list(bpy.data.objects):
    bpy.data.objects.remove(o, do_unlink=True)
  sc, cam = scene_setup()
  for cls in classes:
    obs = []
    for k, piece in enumerate(PIECES[cls]):
      ob = import_fbx(f"{SRC}SM_{cls}_{piece}_Legend.fbx")
      lay_flat(ob, piece)
      if k:  # peça secundária: atrás e à esquerda da principal
        P0, P = verts(obs[0]), verts(ob)
        ob.location = Vector((P0[:, 0].min() - P[:, 0].min() - .35 * (P[:, 0].max() - P[:, 0].min()), .5 * (P0[:, 1].max() - P0[:, 1].min()) + 1, 0))
        if cls == "Assassin":  # par espelhado na própria malha (escala negativa confunde o enquadramento)
          ob.data.transform(Matrix.Scale(-1, 4, (1, 0, 0)))
          P = verts(ob)
          ob.location = Vector((P0[:, 0].min() - P[:, 0].min() + .25 * (P0[:, 0].max() - P0[:, 0].min()), 1, 0))
      obs.append(ob)
    for o in bpy.data.objects:
      if o.type == 'MESH':
        o.hide_render = o not in obs
    bpy.context.view_layer.update()  # matrix_world das peças deslocadas
    frame(cam, obs)
    for col in COLORS:
      for k, ob in enumerate(obs):
        paint(ob, cls, col, colors, finish, f"{cls}{k}")
      sc.render.filepath = f"{out}/ICO_Weapon_{cls}_{col}.png"
      bpy.ops.render.render(write_still=True)
    for ob in obs:
      ob.hide_render = True
    print("ok", cls)


if __name__ == "__main__":
  main()
