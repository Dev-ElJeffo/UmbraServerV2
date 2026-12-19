# umbra_basemesh_lib.py — refino de basemeshes de personagem (Blender 5.x, via MCP ou Text Editor).
# Generico: serve para qualquer malha de corpo "quase pronta" (uma peca, quads, simetrica).
# Etapas: prep_copy (transform/origem/frente/simetria) -> find_wrist_loop -> rebuild_hand (mao nova
# com 5 dedos separados, costurada ao anel do pulso) -> QA. Unidades: metros (cena), Z para cima,
# frente para -Y (igual ao SKM_Quinn/Manny), lado direito do personagem em -X.
import bpy, bmesh, math
from mathutils import Vector, Matrix
from mathutils.kdtree import KDTree

COLL = 'Basemesh'


def _coll():
    c = bpy.data.collections.get(COLL)
    if c is None:
        c = bpy.data.collections.new(COLL); bpy.context.scene.collection.children.link(c)
    return c


# ---------------------------------------------------------------- etapa 1: preparar a copia
def prep_copy(src_name, name):
    """Copia src para 'name': aplica o transform, pes em Z=0, centro em X/Y, frente para -Y e simetria."""
    src = bpy.data.objects[src_name]
    old = bpy.data.objects.get(name)
    if old is not None:
        me_old = old.data; bpy.data.objects.remove(old)
        if me_old.users == 0: bpy.data.meshes.remove(me_old)
    me = src.data.copy(); me.name = name
    me.transform(src.matrix_world)
    ob = bpy.data.objects.new(name, me); _coll().objects.link(ob)
    vs = [v.co for v in me.vertices]
    H = max(v.z for v in vs) - min(v.z for v in vs)
    zmin = min(v.z for v in vs)
    # frente: os dedos dos pes ficam a frente do tornozelo
    toes = [v for v in vs if v.z < zmin + 0.03 * H]
    ankle = [v for v in vs if zmin + 0.05 * H < v.z < zmin + 0.07 * H]
    ty = sum(v.y for v in toes) / len(toes); ay = sum(v.y for v in ankle) / len(ankle)
    if ty > ay:   # olhando para +Y: gira 180 graus
        me.transform(Matrix.Rotation(math.pi, 4, 'Z'))
    vs = [v.co for v in me.vertices]
    cx = (min(v.x for v in vs) + max(v.x for v in vs)) / 2
    hip = [v for v in vs if abs(v.z - (zmin + 0.53 * H)) < 0.02 * H]
    cy = (min(v.y for v in hip) + max(v.y for v in hip)) / 2
    me.transform(Matrix.Translation((-cx, -cy, -zmin)))
    n0 = len(me.vertices)
    bm = bmesh.new(); bm.from_mesh(me)
    for v in bm.verts:
        if abs(v.co.x) < 1e-4: v.co.x = 0.0
    bmesh.ops.symmetrize(bm, input=bm.verts[:] + bm.edges[:] + bm.faces[:], direction='-X', dist=1e-4)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(me); bm.free(); me.update()
    src.hide_set(True)
    return {'object': name, 'height': round(H, 4), 'flipped': ty > ay, 'verts_before': n0, 'verts_after': len(me.vertices)}


# ---------------------------------------------------------------- aneis (edge loops)
def walk_loop(e0):
    """Anda o edge loop a partir de e0 por vertices de valencia 4. Retorna a lista de vertices se fechar."""
    va, vb = e0.verts
    loop = [va, vb]; e = e0; v = vb
    for _ in range(400):
        if len(v.link_edges) != 4: return None
        fset = set(e.link_faces)
        nxt = [x for x in v.link_edges if x is not e and not (set(x.link_faces) & fset)]
        if len(nxt) != 1: return None
        e = nxt[0]; v = e.other_vert(v)
        if v is va: return loop
        loop.append(v)
    return None


def find_wrist_loop(bm, side='r'):
    """Anel do pulso: o loop fechado de menor perimetro no trecho final do braco, antes da mao."""
    s = -1.0 if side == 'r' else 1.0
    xs = [v.co.x * s for v in bm.verts]
    reach = max(xs)
    zmin = min(v.co.z for v in bm.verts); H = max(v.co.z for v in bm.verts) - zmin
    arm = [v for v in bm.verts if v.co.x * s > 0.45 * reach and v.co.z > zmin + 0.35 * H]   # fora as pernas
    tip = max(arm, key=lambda v: v.co.dot(Vector((s, 0, -1))))      # ponta da mao (mais para fora e para baixo)
    loops, seen = [], set()
    for v in arm:
        for e in v.link_edges:
            if e.index in seen: continue
            lp = walk_loop(e)
            if not lp: continue
            for a, b in zip(lp, lp[1:] + lp[:1]):
                ed = bm.edges.get((a, b))
                if ed: seen.add(ed.index)
            if any(x.co.x * s < 0.45 * reach or x.co.z < zmin + 0.35 * H for x in lp): continue
            c = sum((x.co for x in lp), Vector()) / len(lp)
            per = sum((a.co - b.co).length for a, b in zip(lp, lp[1:] + lp[:1]))
            loops.append({'verts': lp, 'center': c, 'perim': per, 'dist_tip': (c - tip.co).length})
    # so anéis que separam a ponta da mao do tronco (o dos dedos nao separa a mao inteira)
    core = min(bm.verts, key=lambda v: abs(v.co.x) + abs(v.co.z - (zmin + 0.6 * H)))
    total = len(bm.verts)
    sep = []
    for l in loops:
        comp = _flood(tip, set(l['verts']))
        if core in comp: continue
        l['comp'] = len(comp); sep.append(l)
    # contagem do anel do antebraco = a mais comum entre os anéis que separam mais de 3% da malha
    big = [l for l in sep if l['comp'] > 0.03 * total]
    counts = {}
    for l in big: counts[len(l['verts'])] = counts.get(len(l['verts']), 0) + 1
    arm_n = max(counts, key=counts.get)
    chain = [l for l in big if len(l['verts']) == arm_n]
    chain.sort(key=lambda l: l['comp'])                 # do mais distal para o mais proximal
    near = chain[:max(2, len(chain) // 2)]               # metade distal do braco
    wrist = min(near, key=lambda l: l['perim'])
    return wrist, sep, tip


# ---------------------------------------------------------------- etapa 2: mao nova
# Referencial local da mao: u = do pulso para os dedos, w = atravessado (+ = lado do polegar),
# n = normal da palma (+ = lado da palma). Dedos com anel de 6, polegar com anel de 8.
FINGERS = ('index', 'middle', 'ring', 'pinky')
HAND = {
    'len_h': 0.108,                     # comprimento da mao / altura do corpo
    'palm': 0.50,                       # pulso -> nos dos dedos (fracao do comprimento)
    'finger_len': (0.46, 0.50, 0.48, 0.38),   # fracao do comprimento da mao
    'finger_w': (0.70, 0.235, -0.235, -0.70), # centro dos dedos em w (fracao da meia-largura da palma)
    'finger_r': (0.215, 0.225, 0.215, 0.19),  # meia-largura do dedo (fracao da meia-largura da palma)
    'spread': (3.0, 0.0, -3.0, -7.0),         # abertura dos dedos (graus, em torno de n)
    'curl': (10.0, 18.0, 12.0),               # flexao MCP, PIP, DIP (graus)
    'palm_w': 1.32, 'palm_b': 0.80,           # meia-largura/espessura da palma em relacao ao pulso
    'thumb_len': 0.40, 'thumb_r': 0.105,      # polegar (fracao do comprimento da mao)
    'thumb_dir': (0.55, 0.70, 0.45),          # direcao do polegar em (u, w, n)
}
_RT = (0.0, 0.14, 0.30, 0.45, 0.60, 0.75, 0.88, 1.0)      # aneis ao longo do dedo (PIP 0,45; DIP 0,75)
_RS = (1.0, 0.98, 0.95, 0.93, 0.90, 0.86, 0.78, 0.45)     # afinamento


def hand_frame(bm, wrist, side):
    s = -1.0 if side == 'r' else 1.0
    WL = set(wrist['verts']); c = wrist['center']
    zmin = min(v.co.z for v in bm.verts); H = max(v.co.z for v in bm.verts) - zmin
    tipv = max((v for v in bm.verts if v not in WL and v.co.z > zmin + 0.35 * H), key=lambda v: v.co.dot(Vector((s, 0, -1))))
    old = _flood(tipv, WL)
    oc = sum((v.co for v in old), Vector()) / len(old)
    u = (oc - c).normalized()
    # normal da palma: menor variancia da mao antiga (fora o eixo u)
    pts = [v.co - oc for v in old]
    import numpy as np
    A = np.array([[p.x, p.y, p.z] for p in pts]); C = A.T @ A
    ev, evec = np.linalg.eigh(C)
    n = Vector(evec[:, 0].tolist()); n = (n - n.project(u)).normalized()
    if n.dot(Vector((-s, 0, 0))) < 0: n = -n          # palma voltada para o corpo
    w = n.cross(u).normalized()
    if w.y > 0: w = -w                                 # polegar para a frente (-Y)
    n = u.cross(w).normalized() if u.cross(w).dot(n) > 0 else -u.cross(w).normalized()
    return u, w, n, old


def _flood(start, stop):
    seen = {start}; st = [start]
    while st:
        x = st.pop()
        for e in x.link_edges:
            y = e.other_vert(x)
            if y not in seen and y not in stop:
                seen.add(y); st.append(y)
    return seen


def _palm_ring(a, b, fw, fr, blend=1.0):
    """24 pontos (w, n): 0 = lado do polegar, 1..11 dorso (+w -> -w), 12 = lado do mindinho, 13..23 palma (-w -> +w).
    blend = 1: colunas na posicao dos dedos (fileira dos nos); 0: colunas uniformes (perto do pulso)."""
    fcols = []
    for i in range(4):
        fcols += [fw[i] + fr[i], fw[i] - fr[i]]
        if i < 3: fcols.append(((fw[i] - fr[i]) + (fw[i + 1] + fr[i + 1])) / 2)
    ucols = [0.9 - 1.8 * k / 10 for k in range(11)]
    cols = [x * blend + y * (1 - blend) for x, y in zip(fcols, ucols)]
    ring = [(a, 0.0)]
    ring += [(x * a, -b * (1 - 0.18 * x * x)) for x in cols]
    ring += [(-a, 0.0)]
    ring += [(x * a, b * (1 - 0.10 * x * x)) for x in reversed(cols)]
    return ring


def rebuild_hand(obj_name, side='r', P=None, mirror=True):
    P = dict(HAND, **(P or {}))
    ob = bpy.data.objects[obj_name]; me = ob.data
    bm = bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table(); bm.edges.ensure_lookup_table()
    H = max(v.co.z for v in bm.verts) - min(v.co.z for v in bm.verts)
    wrist, _, _ = find_wrist_loop(bm, side)
    u, w, n, old = hand_frame(bm, wrist, side)
    c = wrist['center']
    WL = wrist['verts']
    a_w = max(abs((v.co - c).dot(w)) for v in WL); b_w = max(abs((v.co - c).dot(n)) for v in WL)
    L = P['len_h'] * H; Pl = P['palm'] * L
    a_p = P['palm_w'] * a_w; b_p = P['palm_b'] * b_w
    fw = P['finger_w']; fr = P['finger_r']
    P3 = lambda uu, ww, nn: c + u * uu + w * ww + n * nn
    # apaga a mao antiga
    bmesh.ops.delete(bm, geom=list(old), context='VERTS')
    # anel limpo logo depois do pulso (a transicao de contagem fica dentro da palma, longe da dobra)
    WLs = sorted(WL, key=lambda v: math.atan2((v.co - c).dot(n), (v.co - c).dot(w)), reverse=True)
    W1 = [bm.verts.new(v.co + u * (0.15 * Pl) + ((v.co - c) - u * (v.co - c).dot(u)) * 0.04) for v in WLs]
    W2 = [bm.verts.new(v.co + u * (0.30 * Pl) + ((v.co - c) - u * (v.co - c).dot(u)) * 0.10) for v in WLs]
    # fileiras da palma (A, B, C, R)
    rows_u = (0.50, 0.66, 0.83, 1.0)
    rows = []
    for k, t in enumerate(rows_u):
        a = a_w * 1.15 + (a_p - a_w * 1.15) * min(1.0, (t - 0.5) / 0.33)
        b = b_w + (b_p - b_w) * min(1.0, t / 0.6)
        ring = _palm_ring(a, b, fw, fr, blend=(0.0, 0.0, 0.5, 1.0)[k])
        row = []
        for (ww, nn) in ring:
            uu = Pl * t
            if k == 3: uu += -0.05 * L * ((ww / a_p - 0.1) ** 2)      # arco dos nos dos dedos
            row.append(bm.verts.new(P3(uu, ww, nn)))
        rows.append(row)
    new_faces = []
    def quad(*vs):
        f = bm.faces.new(vs); new_faces.append(f); return f
    for r0, r1 in zip(rows, rows[1:]):
        for i in range(24):
            quad(r0[i], r0[(i + 1) % 24], r1[(i + 1) % 24], r1[i])
    # buraco do polegar: patch 3x3 (fileiras A-C, colunas 22, 23, 0)
    hole_faces = [f for f in new_faces if set(f.verts) <= {rows[r][cidx] for r in (0, 1, 2) for cidx in (22, 23, 0)}]
    inner = rows[1][23]
    for f in hole_faces: new_faces.remove(f)
    bmesh.ops.delete(bm, geom=[inner], context='VERTS')
    hole = [rows[0][22], rows[0][23], rows[0][0], rows[1][0], rows[2][0], rows[2][23], rows[2][22], rows[1][22]]
    # pulso -> anel limpo (1:1) -> fileira A (24)
    nW = len(WLs)
    for r0, r1 in ((WLs, W1), (W1, W2)):
        for i in range(nW):
            quad(r0[i], r0[(i + 1) % nW], r1[(i + 1) % nW], r1[i])
    _bridge_reduce(bm, rows[0], W2, c + u * (0.30 * Pl), u, w, n, quad)
    # dedos
    R = rows[3]
    dors = R[1:12]; palm = list(reversed(R[13:24]))     # palm[i] alinhado com dors[i] (mesmo w)
    webs = []
    for i in range(3):
        gi = 3 * i + 2
        a_d, b_d = dors[gi - 1], dors[gi + 1]
        wpos = (a_d.co + b_d.co + palm[gi - 1].co + palm[gi + 1].co) / 4 + u * (0.07 * L) + n * (0.15 * b_p)
        W = bm.verts.new(wpos); webs.append(W)
        quad(dors[gi - 1], dors[gi], dors[gi + 1], W)
        quad(palm[gi + 1], palm[gi], palm[gi - 1], W)
    for i in range(4):
        d_plus, d_minus = dors[3 * i], dors[3 * i + 1]
        p_plus, p_minus = palm[3 * i], palm[3 * i + 1]
        sL = R[0] if i == 0 else webs[i - 1]
        sR = R[12] if i == 3 else webs[i]
        base = [d_plus, d_minus, sR, p_minus, p_plus, sL]
        _finger(bm, base, i, L, a_p, u, w, n, P, quad)
    _thumb(bm, hole, L, u, w, n, P, quad)
    # relaxa a palma (sem mexer no anel do pulso nem nos dedos)
    palm_v = [v for row in rows for v in row if v.is_valid]
    bmesh.ops.smooth_vert(bm, verts=palm_v, factor=0.25, use_axis_x=True, use_axis_y=True, use_axis_z=True)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    if mirror:
        for v in bm.verts:
            if abs(v.co.x) < 1e-4: v.co.x = 0.0
        bmesh.ops.symmetrize(bm, input=bm.verts[:] + bm.edges[:] + bm.faces[:], direction='-X', dist=1e-4)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(me); bm.free(); me.update()
    return {'wrist_n': len(WL), 'hand_len': round(L, 4), 'palm_half': [round(a_p, 4), round(b_p, 4)], 'old_removed': len(old)}


def _bridge_reduce(bm, U, Lr, c, u, w, n, quad):
    """Liga o anel U (maior) ao anel Lr (menor) so com quads (padrao 3->1); diferenca impar usa 1 triangulo."""
    K, N = len(U), len(Lr)
    ang = lambda v: math.atan2((v.co - c).dot(n), (v.co - c).dot(w))
    Lr = sorted(Lr, key=ang, reverse=True)                # mesmo sentido do anel da palma
    d = K - N; npat, ntri = d // 2, d % 2; nsing = N - npat - ntri
    units = ['S'] * nsing
    slots = [2, 4, 8, 11, 6][:npat + ntri]                # longe do polegar (indice 0)
    kinds = ['P'] * npat + ['T'] * ntri
    for s_, k_ in sorted(zip(slots, kinds)):
        units.insert(min(s_, len(units)), k_)
    span = {'S': 1, 'P': 3, 'T': 2}
    # escolhe o deslocamento do anel menor que melhor alinha os angulos
    def mapping(off):
        out = []; ui = 0
        for j, k_ in enumerate(units):
            out.append((ui, (j + off) % N, k_)); ui += span[k_]
        return out
    def cost(off):
        tot = 0.0
        for ui, li, _ in mapping(off):
            dv = ang(U[ui % K]) - ang(Lr[li]); tot += abs(math.atan2(math.sin(dv), math.cos(dv)))
        return tot
    off = min(range(N), key=cost)
    for ui, li, k_ in mapping(off):
        L0, L1 = Lr[li], Lr[(li + 1) % N]
        if k_ == 'S':
            quad(U[ui % K], U[(ui + 1) % K], L1, L0)
        elif k_ == 'T':
            U0, U1, U2 = (U[(ui + q) % K] for q in range(3))
            f = bm.faces.new((U0, U1, L0)); quad(U1, U2, L1, L0)
        else:
            U0, U1, U2, U3 = (U[(ui + q) % K] for q in range(4))
            M1 = bm.verts.new(U1.co * 0.45 + L0.co.lerp(L1.co, 1 / 3) * 0.55)
            M2 = bm.verts.new(U2.co * 0.45 + L0.co.lerp(L1.co, 2 / 3) * 0.55)
            quad(U0, U1, M1, L0); quad(U1, U2, M2, M1); quad(U2, U3, L1, M2); quad(M1, M2, L1, L0)


def _bend(d, k, deg):
    """gira d em direcao a k (k perpendicular a d); devolve (d', k')."""
    a = math.radians(deg); ca, sa = math.cos(a), math.sin(a)
    return (d * ca + k * sa).normalized(), (k * ca - d * sa).normalized()


def _finger(bm, base, i, L, a_p, u, w, n, P, quad):
    flen = P['finger_len'][i] * L
    rw = P['finger_r'][i] * a_p * 0.92; rn = rw * 0.82
    c0 = sum((v.co for v in base), Vector()) / 6
    d, fw = _bend(u, w, P['spread'][i]); fn = n.copy()          # abertura: + vai para o lado do polegar
    d, fn = _bend(d, fn, P['curl'][0])                          # MCP: flexiona para a palma
    joints = ((0.45, P['curl'][1]), (0.75, P['curl'][2]))
    off = [(0.55, -1.0), (-0.55, -1.0), (-1.0, 0.0), (-0.55, 0.95), (0.55, 0.95), (1.0, 0.0)]
    prev = base; pos = c0; tprev = 0.0
    for t, sc in zip(_RT[1:], _RS[1:]):
        for tj, ang in joints:
            if abs(tprev - tj) < 1e-6: d, fn = _bend(d, fn, ang)
        pos = pos + d * (flen * (t - tprev)); tprev = t
        ring = [bm.verts.new(pos + fw * (ox * rw * sc) + fn * (oy * rn * sc)) for ox, oy in off]
        for k in range(6):
            quad(prev[k], prev[(k + 1) % 6], ring[(k + 1) % 6], ring[k])
        prev = ring
    quad(prev[0], prev[1], prev[2], prev[3]); quad(prev[3], prev[4], prev[5], prev[0])


def _thumb(bm, hole, L, u, w, n, P, quad):
    tl = P['thumb_len'] * L; rt = P['thumb_r'] * L * 0.5
    c0 = sum((v.co for v in hole), Vector()) / len(hole)
    tu, tw, tn = P['thumb_dir']
    d = (u * tu + w * tw + n * tn).normalized()
    e1 = (n - n.project(d)).normalized(); e2 = d.cross(e1)
    phis = [math.atan2((v.co - c0).dot(e2), (v.co - c0).dot(e1)) for v in hole]
    T = (0.16, 0.34, 0.50, 0.66, 0.80, 0.92, 1.0)
    S = (1.35, 1.15, 1.05, 1.0, 0.95, 0.82, 0.45)
    joints = ((0.50, 10.0), (0.80, 12.0))
    prev = hole; pos = c0; tprev = 0.0
    for t, sc in zip(T, S):
        for tj, ang in joints:
            if abs(tprev - tj) < 1e-6:
                d, e1 = _bend(d, e1, ang); e2 = d.cross(e1)
        pos = pos + d * (tl * (t - tprev)); tprev = t
        ring = [bm.verts.new(pos + (e1 * math.cos(ph) * 0.92 + e2 * math.sin(ph)) * rt * sc) for ph in phis]
        for k in range(8):
            quad(prev[k], prev[(k + 1) % 8], ring[(k + 1) % 8], ring[k])
        prev = ring
    quad(prev[0], prev[1], prev[2], prev[3]); quad(prev[4], prev[5], prev[6], prev[7]); quad(prev[0], prev[3], prev[4], prev[7])


def mesh_stats(obj_name):
    me = bpy.data.objects[obj_name].data
    bm = bmesh.new(); bm.from_mesh(me)
    fs = [len(f.verts) for f in bm.faces]
    r = {'verts': len(bm.verts), 'tris': sum(k - 2 for k in fs), 'quads': fs.count(4), 'tris_faces': fs.count(3),
         'ngons': sum(1 for k in fs if k > 4), 'nonmanifold': sum(1 for e in bm.edges if not e.is_manifold),
         'boundary': sum(1 for e in bm.edges if e.is_boundary)}
    bm.free(); return r


# ---------------------------------------------------------------- QA visual
def shot(path, loc, rx, rz, dist, res=(800, 800), wire=True, only=None):
    """Render OpenGL do viewport (funciona com a janela minimizada). only = objeto a isolar."""
    from mathutils import Euler
    O = bpy.data.objects
    vis = {x.name: x.hide_get() for x in O}
    if only:
        for x in O:
            if x.type in ('MESH', 'ARMATURE'): x.hide_set(x.name != only)
    sc = bpy.context.scene
    area = next(a for a in bpy.context.screen.areas if a.type == 'VIEW_3D')
    region = next(r for r in area.regions if r.type == 'WINDOW')
    sp = area.spaces.active; r3 = sp.region_3d
    r3.view_perspective = 'PERSP'; r3.view_location = Vector(loc)
    r3.view_rotation = Euler((math.radians(rx), 0, math.radians(rz)), 'XYZ').to_quaternion(); r3.view_distance = dist
    sp.overlay.show_wireframes = wire
    old = (sc.render.resolution_x, sc.render.resolution_y); sc.render.resolution_x, sc.render.resolution_y = res
    with bpy.context.temp_override(window=bpy.context.window, area=area, region=region):
        bpy.ops.render.opengl(view_context=True)
    bpy.data.images['Render Result'].save_render(path)
    sc.render.resolution_x, sc.render.resolution_y = old
    sp.overlay.show_wireframes = False
    for n_, h in vis.items(): O[n_].hide_set(h)
    return path


# ---------------------------------------------------------------- etapa 3: loops nas regioes que deformam
# Juntas do lado direito: (nome, osso da junta, osso pai, osso filho). O eixo do membro na junta e a
# media das direcoes pai->junta e junta->filho; t = posicao ao longo do eixo (cm, + = para o filho).
JOINTS = (('ombro', 'upperarm_r', 'clavicle_r', 'lowerarm_r'),
          ('cotovelo', 'lowerarm_r', 'upperarm_r', 'hand_r'),
          ('pulso', 'hand_r', 'lowerarm_r', 'middle_01_r'),
          ('quadril', 'thigh_r', 'pelvis', 'calf_r'),
          ('joelho', 'calf_r', 'thigh_r', 'foot_r'),
          ('tornozelo', 'foot_r', 'calf_r', 'ball_r'))


def all_loops(bm, max_n=60):
    out, seen = [], set()
    for e in bm.edges:
        lp = walk_loop(e)
        if not lp or len(lp) > max_n: continue
        key = frozenset(v.index for v in lp)
        if key in seen: continue
        seen.add(key)
        import numpy as np
        P = np.array([[v.co.x, v.co.y, v.co.z] for v in lp]); c = P.mean(0)
        ev, evec = np.linalg.eigh((P - c).T @ (P - c))
        out.append({'verts': lp, 'c': Vector(c.tolist()), 'nrm': Vector(evec[:, 0].tolist()),
                    'r': float(np.linalg.norm(P - c, axis=1).mean())})
    return out


def analyze_joints(obj_name, J, loops=None):
    """J = cabecas dos ossos (mundo). Devolve, por junta, anéis proximos e polos na zona de dobra."""
    me = bpy.data.objects[obj_name].data
    bm = bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table(); bm.edges.ensure_lookup_table()
    loops = all_loops(bm)
    rep = {}
    for name, jb, pb, cb in JOINTS:
        j, p, ch = (Vector([float(x) for x in J[k]]) for k in (jb, pb, cb))
        d = ((j - p).normalized() + (ch - j).normalized()).normalized()
        near = []
        for l in loops:
            t = (l['c'] - j).dot(d)
            radial = ((l['c'] - j) - d * t).length
            if abs(t) > 0.12 or abs(l['nrm'].dot(d)) < 0.6 or radial > 0.6 * max(l['r'], 0.02): continue
            near.append((round(t * 100, 1), len(l['verts']), round(math.degrees(math.acos(min(1, abs(l['nrm'].dot(d))))), 0), round(l['r'] * 100, 1)))
        near.sort()
        rad = min((x[3] for x in near if abs(x[0]) < 4), default=None)
        R = (rad or 5.0) / 100 * 1.3
        poles = []
        for v in bm.verts:
            if len(v.link_edges) == 4: continue
            dv = v.co - j
            if dv.length < R:
                poles.append((len(v.link_edges), round(dv.dot(d) * 100, 1)))
        ts = [x[0] for x in near]
        gaps = [round(b - a, 1) for a, b in zip(ts, ts[1:])]
        at_joint = min((abs(x) for x in ts), default=None)
        rep[name] = {'loops_t_cm': ts, 'gaps_cm': gaps, 'raio_cm': rad, 'loop_mais_perto_cm': at_joint,
                     'inclinacao_graus': [x[2] for x in near], 'polos': sorted(poles, key=lambda x: x[1])}
    bm.free()
    return rep


# ---------------------------------------------------------------- cortes de anel nas juntas
def edge_ring(e0):
    """Edge ring a partir de e0 (atravessa quads pela aresta oposta). Devolve (arestas, fechado)."""
    def walk(e, f):
        out = []
        while True:
            if len(f.verts) != 4: return out, False
            opp = [x for x in f.edges if not (set(x.verts) & set(e.verts))]
            if not opp: return out, False
            e = opp[0]
            if e is e0: return out, True
            out.append(e)
            nf = [x for x in e.link_faces if x is not f]
            if not nf: return out, False
            f = nf[0]
    fs = list(e0.link_faces)
    if not fs: return [e0], False
    a, closed = walk(e0, fs[0])
    if closed: return [e0] + a, True
    b, _ = walk(e0, fs[1]) if len(fs) > 1 else ([], False)
    return list(reversed(b)) + [e0] + a, False


def add_joint_loop(bm, j, d, t_cm, max_spread_cm=4.0, max_r=0.12):
    """Insere um anel cortando o membro no plano t = t_cm (cm) a partir da junta j, eixo d."""
    tt = t_cm / 100.0
    best = None
    for e in bm.edges:
        a, b = e.verts
        ta, tb = (a.co - j).dot(d), (b.co - j).dot(d)
        if not (min(ta, tb) < tt < max(ta, tb)): continue
        if abs((b.co - a.co).normalized().dot(d)) < 0.6: continue
        mid = (a.co + b.co) / 2
        if ((mid - j) - d * (mid - j).dot(d)).length > max_r: continue
        ring, closed = edge_ring(e)
        if not closed or len(ring) < 6: continue
        ts = [((x.verts[0].co + x.verts[1].co) / 2 - j).dot(d) for x in ring]
        spread = max(ts) - min(ts); dev = abs(sum(ts) / len(ts) - tt)
        if spread * 100 > max_spread_cm or len(ring) > 40: continue
        if any(((((x.verts[0].co + x.verts[1].co) / 2) - j) - d * tx).length > max_r for x, tx in zip(ring, ts)): continue
        score = 0.3 * spread + 2 * dev
        if best is None or score < best[0]: best = (score, ring, spread)
    if best is None: return None
    bmesh.ops.subdivide_edgering(bm, edges=best[1], cuts=1, interp_mode='SURFACE', smooth=1.0)
    return {'arestas': len(best[1]), 'spread_cm': round(best[2] * 100, 1)}


CUTS = {'cotovelo': ('lowerarm_r', 'upperarm_r', 'hand_r', (-1.5, 2.8)),
        'joelho': ('calf_r', 'thigh_r', 'foot_r', (-0.4, 3.6)),
        'tornozelo': ('foot_r', 'calf_r', 'ball_r', (1.5,))}


def add_deform_loops(obj_name, J, cuts=CUTS, mirror=True):
    me = bpy.data.objects[obj_name].data
    bm = bmesh.new(); bm.from_mesh(me)
    rep = {}
    for name, (jb, pb, cb, ts) in cuts.items():
        j, p, ch = (Vector([float(x) for x in J[k]]) for k in (jb, pb, cb))
        d = ((j - p).normalized() + (ch - j).normalized()).normalized()
        rep[name] = []
        for t in ts:
            bm.edges.ensure_lookup_table()
            rep[name].append(add_joint_loop(bm, j, d, t, max_spread_cm=(4.0 if name == 'cotovelo' else 12.0)))
    if mirror:
        for v in bm.verts:
            if abs(v.co.x) < 1e-4: v.co.x = 0.0
        bmesh.ops.symmetrize(bm, input=bm.verts[:] + bm.edges[:] + bm.faces[:], direction='-X', dist=1e-4)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(me); bm.free(); me.update()
    return rep


# ---------------------------------------------------------------- etapa 4: cabeca + costuras + UV
import heapq


def _perp_basis(d):
    a = Vector((1, 0, 0)) if abs(d.x) < 0.9 else Vector((0, 1, 0))
    e1 = (a - a.project(d)).normalized()
    return e1, d.cross(e1).normalized()


def ring_path(bm, p0, d, rmax, band=0.035, k=8.0):
    """Ciclo de arestas em volta do eixo (p0, d), o mais perto possivel do plano por p0 normal a d.
    Dijkstra em duas camadas: cruzar o meio-plano theta=pi no sentido positivo leva da camada 0 a 1."""
    d = d.normalized(); e1, e2 = _perp_basis(d)
    def info(v):
        r = v.co - p0; t = r.dot(d); rr = r - d * t
        return t, rr.length, math.atan2(rr.dot(e2), rr.dot(e1))
    cand = {}
    for v in bm.verts:
        t, rad, th = info(v)
        if abs(t) < band and rad < rmax: cand[v] = (t, th)
    if not cand: return None
    s = min(cand, key=lambda v: abs(cand[v][0]) + 0.02 * abs(cand[v][1]))
    dist = {(s, 0): 0.0}; prev = {}; pq = [(0.0, id(s), s, 0)]
    while pq:
        c, _, v, L_ = heapq.heappop(pq)
        if (v, L_) == (s, 1): break
        if c > dist.get((v, L_), 1e9): continue
        for e in v.link_edges:
            w_ = e.other_vert(v)
            if w_ not in cand: continue
            dth = cand[w_][1] - cand[v][1]
            L2 = L_
            if dth < -math.pi: L2 = L_ + 1          # cruzou +pi -> -pi (sentido positivo)
            elif dth > math.pi: L2 = L_ - 1
            if L2 not in (0, 1): continue
            cost = e.calc_length() * (1 + k * (abs(cand[v][0]) + abs(cand[w_][0])) / (2 * band))
            nc = c + cost
            if nc < dist.get((w_, L2), 1e9):
                dist[(w_, L2)] = nc; prev[(w_, L2)] = (v, L_)
                heapq.heappush(pq, (nc, id(w_), w_, L2))
    if (s, 1) not in prev: return None
    path = []; node = (s, 1)
    while node != (s, 0):
        path.append(node[0]); node = prev[node]
    return list(reversed(path))


def line_path(bm, a, b, cost_v):
    """Caminho de arestas de a ate b; custo da aresta = comprimento * media de cost_v nos dois vertices."""
    dist = {a: 0.0}; prev = {}; pq = [(0.0, id(a), a)]
    while pq:
        c, _, v = heapq.heappop(pq)
        if v is b: break
        if c > dist.get(v, 1e9): continue
        for e in v.link_edges:
            w_ = e.other_vert(v)
            nc = c + e.calc_length() * 0.5 * (cost_v(v) + cost_v(w_))
            if nc < dist.get(w_, 1e9):
                dist[w_] = nc; prev[w_] = v; heapq.heappush(pq, (nc, id(w_), w_))
    if b not in prev: return None
    path = [b]
    while path[-1] is not a: path.append(prev[path[-1]])
    return list(reversed(path))


def _mark(bm, verts, closed=False):
    n = 0
    pairs = list(zip(verts, verts[1:])) + ([(verts[-1], verts[0])] if closed else [])
    for a, b in pairs:
        e = bm.edges.get((a, b))
        if e: e.seam = True; n += 1
    return n


def _terminator(bm, faces, direction, iters=4):
    """Divide a ilha em dois lados (frente/verso em relacao a direction) e costura a fronteira.
    O rotulo por normal e suavizado por votacao entre vizinhos e cada lado fica conexo
    (pedacos soltos trocam de lado), para a costura sair limpa e sem zigue-zague."""
    fs = set(faces)
    lab = {f: f.normal.dot(direction) > 0 for f in fs}
    nb = {f: [g for e in f.edges for g in e.link_faces if g is not f and g in fs] for f in fs}
    for _ in range(iters):
        new = {}
        for f in fs:
            votes = sum(1 if lab[g] else -1 for g in nb[f]) + (1 if lab[f] else -1)
            new[f] = votes > 0 if votes != 0 else lab[f]
        lab = new
    for side in (True, False):
        comps = []; seen = set()
        for f in fs:
            if lab[f] != side or f in seen: continue
            c = {f}; st = [f]; seen.add(f)
            while st:
                x = st.pop()
                for g in nb[x]:
                    if lab[g] == side and g not in seen: seen.add(g); c.add(g); st.append(g)
            comps.append(c)
        comps.sort(key=len, reverse=True)
        for c in comps[1:]:
            for f in c: lab[f] = not side
    n = 0
    for f in fs:
        for e in f.edges:
            lf = [x for x in e.link_faces if x in fs]
            if len(lf) == 2 and lab[lf[0]] != lab[lf[1]] and not e.seam:
                e.seam = True; n += 1
    return n


def _faces_from(start_face):
    """Ilha de faces ligadas por arestas SEM costura (flood por face, nao por vertice)."""
    seen = {start_face}; st = [start_face]
    while st:
        f = st.pop()
        for e in f.edges:
            if e.seam: continue
            for g in e.link_faces:
                if g not in seen: seen.add(g); st.append(g)
    return seen


def ring_try(bm, a, b, fracs, rmax, band=0.025, loops=None):
    """Anel em volta do segmento a->b perto das fracoes pedidas: primeiro um edge loop real da malha
    (alinhado ao eixo, centrado nele); se nao houver, um ciclo pelo plano (ring_path)."""
    d = (b - a); L = d.length; dn = d.normalized()
    if loops:
        best = None
        for l in loops:
            t = (l['c'] - a).dot(dn) / L
            radial = ((l['c'] - a) - dn * (t * L)).length
            if abs(l['nrm'].dot(dn)) < 0.75 or radial > 0.55 * max(l['r'], 0.02) or l['r'] > rmax: continue
            sc = min(abs(t - f) for f in fracs) + 0.002 * fracs.index(min(fracs, key=lambda f: abs(t - f)))
            if sc < 0.08 and (best is None or sc < best[0]): best = (sc, l['verts'], round(t, 2))
        if best: return best[1], best[2]
    for fr in fracs:
        r = ring_path(bm, a + (b - a) * fr, b - a, rmax, band=band)
        if r: return r, fr
    return None, None


def seams_and_head(obj_name, J, neck_t=0.45):
    """Marca costuras (aneis + linhas escondidas + silhueta de maos/pes) e a cabeca (atributo de face
    is_head acima do anel do pescoco). J = cabecas dos ossos (fit_joints)."""
    me = bpy.data.objects[obj_name].data
    bm = bmesh.new(); bm.from_mesh(me); bm.normal_update()
    bm.verts.ensure_lookup_table(); bm.edges.ensure_lookup_table()
    for e in bm.edges: e.seam = False
    P = lambda n: Vector([float(x) for x in J[n]])
    rep = {}
    # pescoco: anel limpo mais perto da altura alvo (senao, anel pelo plano)
    nk, hd = P('neck_01'), P('head')
    zt = nk.z + (hd.z - nk.z) * neck_t
    best = None
    for l in all_loops(bm, 60):
        if abs(l['nrm'].z) < 0.8 or abs(l['c'].x) > 0.01 or l['r'] > 0.12: continue
        sc = abs(l['c'].z - zt)
        if best is None or sc < best[0]: best = (sc, l['verts'])
    neck = best[1] if best and best[0] < 0.03 else ring_path(bm, Vector((0, nk.y, zt)), hd - nk, 0.12)
    rep['pescoco'] = {'vertices': len(neck), 'z': round(sum(v.co.z for v in neck) / len(neck), 3), 'loop_limpo': bool(best and best[0] < 0.03)}
    _mark(bm, neck, closed=True)
    rings = {}; fr_ = {}; LL = all_loops(bm, 60)
    for s in ('r', 'l'):
        ua, la, ha, th, ca, ft = (P(n + '_' + s) for n in ('upperarm', 'lowerarm', 'hand', 'thigh', 'calf', 'foot'))
        # ombro abaixo da axila (o plano perto da cabeca do umero corta o tronco)
        rings['ombro' + s], fr_['ombro' + s] = ring_try(bm, ua, la, (0.28, 0.33, 0.38, 0.23), 0.10, loops=LL)
        rings['pulso' + s], fr_['pulso' + s] = ring_try(bm, ha, ha + (ha - la) * 0.2, (0.0, 0.05, 0.1), 0.06, band=0.02)
        rings['quadril' + s], fr_['quadril' + s] = ring_try(bm, th, ca, (0.22, 0.27, 0.32, 0.17), 0.13, loops=LL)
        rings['tornozelo' + s], fr_['tornozelo' + s] = ring_try(bm, ca, ft, (0.80, 0.75, 0.85), 0.09, loops=LL)
    rep['fracoes'] = {k: v for k, v in fr_.items()}
    for k_, r in rings.items():
        rep[k_] = len(r) if r else None
        if r: _mark(bm, r, closed=True)
    # linhas escondidas
    def inner_line(r0, r1, inner, kk=6.0):
        a = max(r0, key=lambda v: v.normal.dot(inner)); b = max(r1, key=lambda v: v.normal.dot(inner))
        return line_path(bm, a, b, lambda v: 1 + kk * (1 - v.normal.dot(inner)) / 2)
    for s in ('r', 'l'):
        sg = -1 if s == 'r' else 1
        if rings['ombro' + s] and rings['pulso' + s]:
            p_ = inner_line(rings['ombro' + s], rings['pulso' + s], Vector((-sg, 0.25, -0.6)).normalized())
            rep['braco_linha' + s] = _mark(bm, p_) if p_ else None
        if rings['quadril' + s] and rings['tornozelo' + s]:
            p_ = inner_line(rings['quadril' + s], rings['tornozelo' + s], Vector((-sg, 0.35, 0)).normalized())
            rep['perna_linha' + s] = _mark(bm, p_) if p_ else None
    # costas: do anel do pescoco ate o fundo, pelo meio (x ~ 0, normal para +Y)
    a = max(neck, key=lambda v: v.co.y)
    hips = (rings['quadrilr'] or []) + (rings['quadrill'] or [])
    b = min((v for v in hips if v.co.y > 0), key=lambda v: abs(v.co.x) + 0.5 * v.co.z, default=None)
    if b:
        p_ = line_path(bm, a, b, lambda v: 1 + 40 * abs(v.co.x) + 3 * (1 - v.normal.y) / 2)
        rep['costas'] = _mark(bm, p_) if p_ else None
    # nuca: do pescoco ao topo da cabeca
    top = max(bm.verts, key=lambda v: v.co.z)
    p_ = line_path(bm, a, top, lambda v: 1 + 40 * abs(v.co.x) + 3 * (1 - max(v.normal.y, v.normal.z * 0.5)) / 2)
    rep['nuca'] = _mark(bm, p_) if p_ else None
    # maos e pes: silhueta (dorso x palma; peito do pe x sola)
    for s in ('r', 'l'):
        sg = -1 if s == 'r' else 1
        ha_, la_ = P('hand_' + s), P('lowerarm_' + s); dh = (ha_ - la_).normalized()
        tipv = max((v for v in bm.verts if (v.co - ha_).length < 0.25), key=lambda v: (v.co - ha_).dot(dh))
        hf = list(_faces_from(tipv.link_faces[0]))
        hand = {v for f in hf for v in f.verts}
        import numpy as np
        A = np.array([[v.co.x, v.co.y, v.co.z] for v in hand]); A = A - A.mean(0)
        nrm = Vector(np.linalg.eigh(A.T @ A)[1][:, 0].tolist())
        rep['mao' + s] = (_terminator(bm, hf, nrm), len(hf))
        toe = min((v for v in bm.verts if v.co.x * sg > 0.03 and v.co.z < 0.06), key=lambda v: v.co.y)
        ff = list(_faces_from(toe.link_faces[0]))
        rep['pe' + s] = _terminator(bm, ff, Vector((0, 0, 1)))
    # cabeca = regiao acima do anel do pescoco
    # flood antes das costuras de silhueta das maos/pes nao importa: a cabeca so e limitada pelo pescoco
    headf = _faces_from(top.link_faces[0])
    lay = bm.faces.layers.int.get('is_head') or bm.faces.layers.int.new('is_head')
    nh = 0
    for f in bm.faces:
        f[lay] = 1 if f in headf else 0; nh += f[lay]
    rep['faces_cabeca'] = nh
    bm.to_mesh(me); bm.free(); me.update()
    return rep


def unwrap_body_head(obj_name, margin=0.004):
    """Unwrap pelas costuras; corpo e cabeca em 0-1 proprios (materiais separados no UE)."""
    ob = bpy.data.objects[obj_name]; me = ob.data
    if not me.uv_layers: me.uv_layers.new(name='UVMap')
    for o in bpy.context.view_layer.objects: o.select_set(False)
    ob.hide_set(False); ob.select_set(True); bpy.context.view_layer.objects.active = ob
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.context.scene.tool_settings.use_uv_select_sync = False
    bm = bmesh.from_edit_mesh(me)
    for f in bm.faces: f.select = True
    bmesh.update_edit_mesh(me)
    try:
        bpy.ops.uv.unwrap(method='MINIMUM_STRETCH', fill_holes=True, margin=margin)
        method = 'MINIMUM_STRETCH'
    except Exception:
        bpy.ops.uv.unwrap(method='ANGLE_BASED', fill_holes=True, margin=margin); method = 'ANGLE_BASED'
    lay = bm.faces.layers.int.get('is_head')
    for val in (0, 1):
        bm = bmesh.from_edit_mesh(me)
        uvl = bm.loops.layers.uv.active
        for f in bm.faces:
            sel = (f[lay] == val) if lay else (val == 0)
            f.select = sel
        bmesh.update_edit_mesh(me)
        bpy.ops.uv.select_all(action='SELECT')
        bpy.ops.uv.average_islands_scale()
        bpy.ops.uv.pack_islands(rotate=True, margin=margin)
    bpy.ops.object.mode_set(mode='OBJECT')
    return {'metodo': method, **uv_report(obj_name)}


def uv_report(obj_name):
    """Ilhas, distorcao de area (p5/p95 da razao UV/3D normalizada) e de angulo (graus) por grupo."""
    import numpy as np
    me = bpy.data.objects[obj_name].data
    bm = bmesh.new(); bm.from_mesh(me)
    uvl = bm.loops.layers.uv.active; lay = bm.faces.layers.int.get('is_head')
    out = {}
    for val, name in ((0, 'corpo'), (1, 'cabeca')):
        fs = [f for f in bm.faces if (f[lay] == val if lay else val == 0)]
        if not fs: continue
        r, ang = [], []
        for f in fs:
            a3 = f.calc_area()
            uv = [l[uvl].uv for l in f.loops]
            a2 = 0.5 * abs(sum(uv[i].x * uv[(i + 1) % len(uv)].y - uv[(i + 1) % len(uv)].x * uv[i].y for i in range(len(uv))))
            if a3 > 1e-10: r.append(a2 / a3)
            for i, l in enumerate(f.loops):
                p, q, s_ = l.link_loop_prev, l, l.link_loop_next
                v1 = (p.vert.co - q.vert.co); v2 = (s_.vert.co - q.vert.co)
                u1 = p[uvl].uv - q[uvl].uv; u2 = s_[uvl].uv - q[uvl].uv
                if v1.length * v2.length * u1.length * u2.length > 1e-14:
                    ang.append(abs(math.degrees(v1.angle(v2)) - math.degrees(u1.angle(u2))))
        r = np.array(r); r = r / np.median(r)
        # ilhas: componentes ligadas por arestas sem costura
        seen = set(); isl = 0
        for f in fs:
            if f in seen: continue
            isl += 1; st = [f]; seen.add(f)
            while st:
                x = st.pop()
                for e in x.edges:
                    if e.seam: continue
                    for y in e.link_faces:
                        if y not in seen and ((y[lay] == val) if lay else True):
                            seen.add(y); st.append(y)
        cover = sum(0.5 * abs(sum(l[uvl].uv.x * l.link_loop_next[uvl].uv.y - l.link_loop_next[uvl].uv.x * l[uvl].uv.y for l in f.loops)) for f in fs)
        out[name] = {'ilhas': isl, 'area_p5': round(float(np.percentile(r, 5)), 2), 'area_p95': round(float(np.percentile(r, 95)), 2),
                     'angulo_med_graus': round(float(np.median(ang)), 1), 'angulo_p95_graus': round(float(np.percentile(ang, 95)), 1),
                     'ocupacao_uv': round(cover, 3)}
    bm.free()
    return out
