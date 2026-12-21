# make_vfx_meshes.py — malhas-base do kit de VFX (UmbraEternum).
# Roda em segundo plano, sem tocar na cena aberta:
#   blender -b --factory-startup --python tools/blender/make_vfx_meshes.py -- D:/UmbraArt/vfx/meshes
# Unidade: 1 m no Blender = 100 cm no UE (raio 1 = 1 m). UVs pensadas para o material do kit:
#   U = ao longo do contorno (varredura/rolagem), V = de dentro para fora ou de baixo para cima.
import math
import os
import sys

import bmesh
import bpy

OUT = sys.argv[sys.argv.index("--") + 1] if "--" in sys.argv else "D:/UmbraArt/vfx/meshes"
os.makedirs(OUT, exist_ok=True)


def clear():
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete()
    for m in list(bpy.data.meshes):
        bpy.data.meshes.remove(m)


def grid_mesh(name, cols, rows, pos_fn, closed_u=False):
    """Malha em grade: pos_fn(u, v) -> (x, y, z), u e v em [0, 1]. UV = (u, v)."""
    bm = bmesh.new()
    uv = bm.loops.layers.uv.new("UVMap")
    verts = [[bm.verts.new(pos_fn(c / cols, r / rows)) for c in range(cols + 1)] for r in range(rows + 1)]
    for r in range(rows):
        for c in range(cols):
            f = bm.faces.new((verts[r][c], verts[r][c + 1], verts[r + 1][c + 1], verts[r + 1][c]))
            for loop, (uu, vv) in zip(f.loops, ((c, r), (c + 1, r), (c + 1, r + 1), (c, r + 1))):
                loop[uv].uv = (uu / cols, vv / rows)
    if closed_u:
        # Costura: une a última coluna à primeira na posição (mantém a UV de 0 a 1).
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    obj = bpy.data.objects.new(name, me)
    bpy.context.collection.objects.link(obj)
    for p in me.polygons:
        p.use_smooth = True
    return obj


def export(obj):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    path = os.path.join(OUT, obj.name + ".fbx")
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={"MESH"},
                             mesh_smooth_type="FACE", add_leaf_bones=False, bake_anim=False,
                             axis_forward="-Y", axis_up="Z")
    return path


def arc(name, deg, r_in, r_out, cols=64, rows=3):
    half = math.radians(deg) / 2.0

    def pos(u, v):
        a = -half + u * 2 * half
        r = r_in + (r_out - r_in) * v
        # Centro do arco aponta para +Y no Blender = frente (+X) no UE com axis_forward -Y.
        return (math.sin(a) * r, math.cos(a) * r, 0.0)
    return grid_mesh(name, cols, rows, pos)


def ring(name, r_in, r_out, cols=72, rows=2):
    def pos(u, v):
        a = u * 2 * math.pi
        r = r_in + (r_out - r_in) * v
        return (math.cos(a) * r, math.sin(a) * r, 0.0)
    return grid_mesh(name, cols, rows, pos)


def disc(name, cols=48, rows=8):
    # UV planar (centro = 0,5) para texturas de runas/rachaduras.
    obj = ring(name, 0.0, 1.0, cols, rows)
    uv = obj.data.uv_layers.active.data
    for poly in obj.data.polygons:
        for li in poly.loop_indices:
            co = obj.data.vertices[obj.data.loops[li].vertex_index].co
            uv[li].uv = (co.x * 0.5 + 0.5, co.y * 0.5 + 0.5)
    return obj


def surface(name, cols, rows, radius_fn, height, twist_deg=0.0):
    def pos(u, v):
        a = u * 2 * math.pi + math.radians(twist_deg) * v
        r = radius_fn(v)
        return (math.cos(a) * r, math.sin(a) * r, v * height)
    return grid_mesh(name, cols, rows, pos)


def spike(name):
    bm = bmesh.new()
    uv = bm.loops.layers.uv.new("UVMap")
    n = 5
    base = [bm.verts.new((math.cos(i * 2 * math.pi / n) * 0.15, math.sin(i * 2 * math.pi / n) * 0.15, 0.0))
            for i in range(n)]
    tip = bm.verts.new((0.0, 0.0, 1.0))
    for i in range(n):
        f = bm.faces.new((base[i], base[(i + 1) % n], tip))
        for loop, co in zip(f.loops, ((i / n, 0.0), ((i + 1) / n, 0.0), ((i + 0.5) / n, 1.0))):
            loop[uv].uv = co
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    obj = bpy.data.objects.new(name, me)
    bpy.context.collection.objects.link(obj)
    return obj


clear()
made = [
    arc("SM_VFX_SlashArc", 200.0, 0.55, 1.0),
    arc("SM_VFX_SlashThin", 160.0, 0.85, 1.0),
    ring("SM_VFX_Ring", 0.8, 1.0),
    disc("SM_VFX_Disc"),
    surface("SM_VFX_Dome", 48, 12, lambda v: math.cos(v * math.pi / 2), 1.0),
    surface("SM_VFX_Cylinder", 48, 6, lambda v: 1.0, 2.0),
    surface("SM_VFX_Twist", 48, 12, lambda v: 0.3 + 0.7 * v, 2.0, twist_deg=200.0),
    spike("SM_VFX_Spike"),
]
# A cúpula sobe pela altura do seno (meia esfera de raio 1).
dome = bpy.data.objects["SM_VFX_Dome"]
for vtx in dome.data.vertices:
    vtx.co.z = math.sin(vtx.co.z * math.pi / 2)
print("VFX_MESHES", [export(o) for o in made])
