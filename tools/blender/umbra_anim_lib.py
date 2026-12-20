
# umbra_anim_lib — helpers de pose para o SKM_Quinn_Simple (esqueleto UE5)
# Convencao dos deltas (graus, eixos do armature; personagem olha para -Y, esquerda = +X):
#   coluna/cabeca:  +X = flexiona p/ frente | +Z = gira p/ esquerda | +Y = inclina p/ esquerda
#   membros p/ baixo: -X = leva p/ frente   | +X = leva p/ tras
import bpy, math
from mathutils import Quaternion, Euler, Vector
ARM = bpy.data.objects['root']

def rest_q(name):
    return ARM.data.bones[name].matrix_local.to_quaternion()

def dq(x=0.0, y=0.0, z=0.0):
    return Euler((math.radians(x), math.radians(y), math.radians(z)), 'XYZ').to_quaternion()

def axis_q(axis, deg):
    return Quaternion(Vector(axis).normalized(), math.radians(deg))

def set_rot(name, q):
    pb = ARM.pose.bones[name]
    r = rest_q(name)
    pb.rotation_mode = 'QUATERNION'
    pb.rotation_quaternion = r.inverted() @ q @ r

def set_loc(name, v):
    pb = ARM.pose.bones[name]
    pb.location = rest_q(name).inverted() @ Vector(v)

def reset_pose():
    for pb in ARM.pose.bones:
        pb.rotation_mode = 'QUATERNION'
        pb.rotation_quaternion = Quaternion()
        pb.location = Vector()
        pb.scale = Vector((1, 1, 1))

def head(name):
    return ARM.data.bones[name].head_local.copy()

FINGERS = ('index', 'middle', 'ring', 'pinky')

def fist_axes(side):
    """Eixo de fechamento dos dedos (lateral da mao), com sinal que leva a ponta para a palma."""
    lat = head('pinky_metacarpal_' + side) - head('index_metacarpal_' + side)
    axes = {}
    for f in FINGERS:
        a = lat.normalized()
        base = head(f + '_01_' + side); tip = head(f + '_03_' + side)
        palm = head('thumb_01_' + side)
        def dist(sign):
            q = axis_q(a * sign, 60)
            return ((q @ (tip - base)) + base - palm).length
        axes[f] = a if dist(1) < dist(-1) else -a
    return axes

def fist(side, amount=1.0):
    """Retorna dict bone->Quaternion fechando a mao (amount 0..1)."""
    out = {}
    axes = fist_axes(side)
    for f, a in axes.items():
        out[f + '_01_' + side] = axis_q(a, 70 * amount)
        out[f + '_02_' + side] = axis_q(a, 85 * amount)
        out[f + '_03_' + side] = axis_q(a, 50 * amount)
    a = axes['index']
    out['thumb_02_' + side] = axis_q(a, 25 * amount)
    out['thumb_03_' + side] = axis_q(a, 35 * amount)
    return out

def apply_pose(pose):
    """pose: {bone: (x,y,z) graus | Quaternion, 'pelvis_loc': (x,y,z) cm}"""
    reset_pose()
    for k, v in pose.items():
        if k == 'pelvis_loc':
            set_loc('pelvis', v)
        elif isinstance(v, Quaternion):
            set_rot(k, v)
        else:
            set_rot(k, dq(*v))

def key_pose(action_bones, frame, pose):
    apply_pose(pose)
    for name in action_bones:
        pb = ARM.pose.bones[name]
        pb.keyframe_insert('rotation_quaternion', frame=frame, group=name)
        if name == 'pelvis':
            pb.keyframe_insert('location', frame=frame, group=name)


# ---------------------------------------------------------------------------
# Machado de duas maos: a pose define o MACHADO e os dois bracos sao resolvidos
# por IK analitico de 2 ossos (sem constraint: as tails do FBX nao ficam no pulso).
# Espaco "personagem": c(r, f, u) = (direita, frente, cima) em cm -> armature (-r, -f, u).
from mathutils import Matrix
GRIP_SPACING = 22.0   # cm entre as maos no cabo (direita em cima, esquerda na base)

def c(r, f, u):
    return Vector((-r, -f, u))

def _frame(a, b):
    a = a.normalized(); b = (b - b.project(a)).normalized()
    return Matrix((a, b, a.cross(b))).transposed()

def _hand_frame(side):
    hd = head('index_metacarpal_' + side) - head('pinky_metacarpal_' + side)   # pinky -> index
    fd = head('middle_01_' + side) - head('middle_metacarpal_' + side)          # dorso/nos dos dedos
    return _frame(hd, fd)

GRIP_PALM_CM = 3.2    # quanto o cabo fica para dentro da palma (centro do punho)
GRIP_BACK_CM = 1.0

def _grip_point(side):
    base = head('middle_01_' + side)
    fd = (base - head('middle_metacarpal_' + side)).normalized()
    a = fist_axes(side)['middle']
    v = head('middle_03_' + side) - base
    palm = axis_q(a, 90) @ v
    palm = (palm - palm.project(fd)).normalized()
    return base + palm * GRIP_PALM_CM - fd * GRIP_BACK_CM

def hand_target(side, grip, up, edge):
    """Matriz (armature) do osso hand_<side> para segurar o cabo em 'grip' com o cabo apontando 'up'."""
    F = _hand_frame(side)
    R = _frame(up, edge) @ F.inverted()
    rest = ARM.data.bones['hand_' + side].matrix_local
    hp = grip - R @ (_grip_point(side) - rest.translation)
    return Matrix.Translation(hp) @ (R @ rest.to_3x3()).to_4x4()

POLE_REST = {'l': Vector((60, 30, 100)), 'r': Vector((-60, 30, 100))}   # atras/fora do cotovelo, preso ao spine_05

def solve_arm(side, tgt, pole_offset=(0, 0, 0), unwrap=0):
    P = ARM.pose.bones
    bpy.context.view_layer.update()
    T = tgt.translation
    sp = ARM.data.bones['spine_05'].matrix_local
    pole = P['spine_05'].matrix @ sp.inverted() @ (POLE_REST[side] + c(*pole_offset))
    up_n, lo_n, ha_n = 'upperarm_' + side, 'lowerarm_' + side, 'hand_' + side
    S = P[up_n].head.copy()
    S0 = head(up_n); E0 = head(lo_n); H0 = head(ha_n)
    a = (E0 - S0).length; b = (H0 - E0).length
    dist = (T - S).length
    d = min(dist, a + b - 0.01)
    u = (T - S).normalized()
    v = pole - S; v = (v - v.project(u)).normalized()
    x = (a*a - b*b + d*d) / (2*d); h = math.sqrt(max(a*a - x*x, 0.0))
    E = S + u*x + v*h
    Tc = S + u*d
    n0 = (E0 - S0).cross(H0 - E0); n = (E - S).cross(Tc - E)
    R_up = _frame(E - S, n) @ _frame(E0 - S0, n0).inverted()
    # antebraco: metade da torcao da mao, para nao "torcer o pulso" na malha
    Rh = tgt.to_3x3() @ ARM.data.bones[ha_n].matrix_local.to_3x3().inverted()
    fa = (Tc - E).normalized()
    b_plane = n.normalized(); b_hand = Rh @ n0.normalized()
    b_hand = (b_hand - b_hand.project(fa))
    b_mix = (b_plane + b_hand.normalized()) if b_hand.length > 1e-4 else b_plane
    if unwrap and b_hand.length > 1e-4:
        # torcao continua: escolhe o ramo do angulo (+1: [-90, 270), -1: (-270, 90]) e o antebraco leva a metade
        bh = b_hand.normalized(); phi = math.atan2(b_plane.cross(bh).dot(fa), b_plane.dot(bh))
        if unwrap > 0 and phi < -math.pi / 2: phi += 2 * math.pi
        if unwrap < 0 and phi > math.pi / 2: phi -= 2 * math.pi
        b_mix = Quaternion(fa, phi / 2) @ b_plane
    R_lo = _frame(Tc - E, fa.cross(b_mix).cross(fa) if False else b_mix) @ _frame(H0 - E0, n0).inverted()
    for name, R, hp in ((up_n, R_up, S), (lo_n, R_lo, E)):
        rest = ARM.data.bones[name].matrix_local
        P[name].matrix = Matrix.Translation(hp) @ (R @ rest.to_3x3()).to_4x4()
        bpy.context.view_layer.update()
        P[name].location = Vector()
    P[ha_n].matrix = Matrix.Translation(Tc) @ tgt.to_3x3().to_4x4()
    bpy.context.view_layer.update()
    P[ha_n].location = Vector()
    return round(dist - d, 1)

def solve_axe(axe):
    """axe = {'grip': c(...), 'up': c(...), 'edge': c(...), 'pole_r': (r,f,u), 'pole_l': (r,f,u)}
    grip e relativo ao pelvis_loc (acompanha o corpo)."""
    bpy.context.view_layer.update()   # pelvis do frame ATUAL (senao le o frame anterior)
    if 'attach' in axe:
        # machado preso a um osso (ex.: costas no spine_05): grip/up/edge em coords de repouso do armature
        bn = axe['attach']
        M = ARM.pose.bones[bn].matrix @ ARM.data.bones[bn].matrix_local.inverted()
        grip = M @ axe['grip']
        up = (M.to_3x3() @ axe['up']).normalized()
        axe = dict(axe); axe['edge'] = M.to_3x3() @ axe['edge']
    else:
        pl = ARM.pose.bones['pelvis'].matrix.translation - ARM.data.bones['pelvis'].head_local
        grip = axe['grip'] + pl
        up = axe['up'].normalized()
    tR = hand_target('r', grip, up, axe['edge'])
    gapR = solve_arm('r', tR, axe.get('pole_r', (0, 0, 0)), axe.get('unwrap_r', 0))
    if axe.get('one_hand'):
        lt = axe.get('left')
        if lt:   # mao esquerda livre com alvo de IK (relativo ao pelvis_loc, como o grip)
            pl_ = ARM.pose.bones['pelvis'].matrix.translation - ARM.data.bones['pelvis'].head_local
            tL = hand_target('l', Vector(lt['grip']) + pl_, Vector(lt['up']).normalized(), Vector(lt['edge']))
            gfl = solve_arm('l', tL, lt.get('pole', (0, 0, 0)))
            ww = min(1.0, max(0.0, lt.get('wrist_w', 0.0)))
            if ww > 0:   # mao livre: alinha com o antebraco (pulso solto)
                hb = ARM.pose.bones['hand_l']; hb.rotation_quaternion = hb.rotation_quaternion.slerp(Quaternion(), ww)
            return {'gap_r': gapR, 'gap_l': 0.0, 'gap_free_l': gfl}
        return {'gap_r': gapR, 'gap_l': 0.0}   # mao esquerda livre (FK do dict)
    gripL = ARM.pose.bones['hand_r'].matrix @ ARM.data.bones['hand_r'].matrix_local.inverted() @ _grip_point('r')
    gripL = gripL - up * axe.get('spacing', GRIP_SPACING)   # maos deslizam no cabo (anim.)
    tL = hand_target('l', gripL, up, axe['edge'])   # dorsos alinhados (pegada de 2 maos)
    gapL = solve_arm('l', tL, axe.get('pole_l', (0, 0, 0)), axe.get('unwrap_l', 0))
    return {'gap_r': gapR, 'gap_l': gapL}

ARM_BONES = ('upperarm_r', 'lowerarm_r', 'hand_r', 'upperarm_l', 'lowerarm_l', 'hand_l')

def pose_axe(pose):
    p = {k: v for k, v in pose.items() if k not in ('axe', 'feet')}
    apply_pose(p)
    gaps = {}
    if 'feet' in pose and FEET_REF:
        for s in ('l', 'r'):
            gaps['leg_' + s] = solve_leg(s, pose['feet'].get(s, {}))
    if pose.get('axe') is None:
        info = {'gap_r': 0.0, 'gap_l': 0.0}
    else:
        info = solve_axe(pose['axe'])
    info.update(gaps)
    return info

def key_pose_axe(action_bones, frame, pose):
    info = pose_axe(pose)
    for name in set(action_bones) | set(ARM_BONES):
        pb = ARM.pose.bones[name]
        pb.keyframe_insert('rotation_quaternion', frame=frame, group=name)
        if name == 'pelvis':
            pb.keyframe_insert('location', frame=frame, group=name)
    return info


# ---------------------------------------------------------------------------
# Bake frame a frame: interpola corpo + machado entre as poses-chave, resolve o
# IK das duas maos em cada frame e grava tudo (interpolacao LINEAR).
EASE = {
    'linear': lambda t: t,
    'inout': lambda t: t * t * (3 - 2 * t),
    'in': lambda t: t * t * t,                 # acelera (descida do golpe)
    'out': lambda t: 1 - (1 - t) ** 3,         # desacelera (assentar)
}

def _lerp_val(a, b, t):
    if isinstance(a, Quaternion) or isinstance(b, Quaternion):
        qa = a if isinstance(a, Quaternion) else dq(*a)
        qb = b if isinstance(b, Quaternion) else dq(*b)
        return qa.slerp(qb, t)
    return tuple(x + (y - x) * t for x, y in zip(a, b))

def _slerp_dir(a, b, t):
    a = a.normalized(); b = b.normalized()
    return a.rotation_difference(b).slerp(Quaternion(), 1 - t) @ a if False else Quaternion().slerp(a.rotation_difference(b), t) @ a

def _axe_blendable(a, b):
    xa, xb = a.get('axe'), b.get('axe')
    if xa is None or xb is None: return False
    if ('attach' in xa) != ('attach' in xb): return False
    if bool(xa.get('one_hand')) != bool(xb.get('one_hand')): return False
    return True

def blend_pose(a, b, t):
    out = {}
    for k in set(a) | set(b):
        if k in ('axe', 'feet'): continue
        out[k] = _lerp_val(a.get(k, (0, 0, 0)), b.get(k, (0, 0, 0)), t)
    if 'feet' in a or 'feet' in b:
        fa, fb = a.get('feet', {}), b.get('feet', {})
        out['feet'] = {}
        for s in ('l', 'r'):
            sa, sb = fa.get(s, {}), fb.get(s, {})
            out['feet'][s] = {
                'offset': _lerp_val(sa.get('offset', (0, 0, 0)), sb.get('offset', (0, 0, 0)), t),
                'yaw': sa.get('yaw', 0.0) + (sb.get('yaw', 0.0) - sa.get('yaw', 0.0)) * t,
                'heel': sa.get('heel', 0.0) + (sb.get('heel', 0.0) - sa.get('heel', 0.0)) * t,
                'knee': _lerp_val(sa.get('knee', (0, 0, 0)), sb.get('knee', (0, 0, 0)), t)}
    if _axe_blendable(a, b):
        xa, xb = a['axe'], b['axe']
        out['axe'] = {
            'grip': xa['grip'].lerp(xb['grip'], t),
            'up': _slerp_dir(xa['up'], xb['up'], t),
            'edge': _slerp_dir(xa['edge'], xb['edge'], t),
            'pole_r': _lerp_val(xa.get('pole_r', (0, 0, 0)), xb.get('pole_r', (0, 0, 0)), t),
            'pole_l': _lerp_val(xa.get('pole_l', (0, 0, 0)), xb.get('pole_l', (0, 0, 0)), t),
            'spacing': xa.get('spacing', GRIP_SPACING) + (xb.get('spacing', GRIP_SPACING) - xa.get('spacing', GRIP_SPACING)) * t,
        }
        if 'attach' in xa: out['axe']['attach'] = xa['attach']
        for k_ in ('unwrap_r', 'unwrap_l'):
            if xa.get(k_) or xb.get(k_): out['axe'][k_] = xa.get(k_, 0) if t < 0.5 else xb.get(k_, 0)
        if xa.get('one_hand'): out['axe']['one_hand'] = True
        la_, lb_ = xa.get('left'), xb.get('left')
        if la_ and lb_:   # alvo da mao esquerda livre
            out['axe']['left'] = {'grip': Vector(la_['grip']).lerp(Vector(lb_['grip']), t),
                                  'up': _slerp_dir(Vector(la_['up']), Vector(lb_['up']), t),
                                  'edge': _slerp_dir(Vector(la_['edge']), Vector(lb_['edge']), t),
                                  'pole': _lerp_val(la_.get('pole', (0, 0, 0)), lb_.get('pole', (0, 0, 0)), t),
                                  'wrist_w': la_.get('wrist_w', 0.0) + (lb_.get('wrist_w', 0.0) - la_.get('wrist_w', 0.0)) * t}
        elif la_ or lb_:
            out['axe']['left'] = la_ if (la_ and t < 0.5) or not lb_ else lb_
    return out

def _fcurves(act):
    try:
        return list(act.fcurves)
    except AttributeError:
        out = []
        for layer in act.layers:
            for strip in layer.strips:
                for cb in strip.channelbags:
                    out += list(cb.fcurves)
        return out

def _solved_arm_quats(pose):
    pose_axe(pose)
    return {bn: ARM.pose.bones[bn].rotation_quaternion.copy() for bn in ARM_BONES}

def bake_axe_action(name, keys):
    """keys: [(frame, pose, ease_ate_o_proximo), ...]  ease em EASE.
    Passo 1 resolve cada frame SEM action ligada (senao o depsgraph reaplica as
    keys ja gravadas por cima do IK); passo 2 grava as keys."""
    ARM.animation_data_create()
    ARM.animation_data.action = None
    bones = set(ARM_BONES) | {'pelvis'}
    for _, p, _ in keys:
        bones |= {k for k in p if k not in ('axe', 'pelvis_loc', 'feet')}
        if 'feet' in p: bones |= set(LEG_BONES)
    frames = {}
    gaps = []
    for i in range(len(keys) - 1):
        f0, p0, e = keys[i]; f1, p1, _ = keys[i + 1]
        last = (i == len(keys) - 2)
        mixed = not _axe_blendable(p0, p1)
        if mixed:
            qa = _solved_arm_quats(p0); qb = _solved_arm_quats(p1)
        for f in range(f0, f1 + (1 if last else 0)):
            tt = EASE[e]((f - f0) / (f1 - f0))
            if mixed:
                bp = blend_pose(p0, p1, tt); bp['axe'] = None
                info = pose_axe(bp)
                for bn in ARM_BONES:
                    q0 = qa[bn]; q1 = qb[bn]
                    if q0.dot(q1) < 0: q1 = -q1
                    ARM.pose.bones[bn].rotation_quaternion = q0.slerp(q1, tt)
                bpy.context.view_layer.update()
            else:
                info = pose_axe(blend_pose(p0, p1, tt))
            gaps.append(max(info['gap_r'], info['gap_l']))
            frames[f] = {bn: ARM.pose.bones[bn].rotation_quaternion.copy() for bn in bones}
            frames[f]['__pelvis_loc'] = ARM.pose.bones['pelvis'].location.copy()
    old = bpy.data.actions.get(name)
    if old: bpy.data.actions.remove(old)
    act = bpy.data.actions.new(name); act.use_fake_user = True
    ARM.animation_data.action = act
    # escreve as F-curves direto (keyframe_insert respeita Visual Keying/prefs e pode gravar a pose avaliada)
    fl = sorted(frames)
    prev = {}
    series = {bn: [] for bn in bones}
    for f in fl:
        for bn in bones:
            q = frames[f][bn]
            if bn in prev and prev[bn].dot(q) < 0:
                q = -q
            prev[bn] = q
            series[bn].append(q)
    def write(path, idx, group, values):
        fc = act.fcurve_ensure_for_datablock(ARM, path, index=idx, group_name=group)
        fc.keyframe_points.clear()
        fc.keyframe_points.add(len(values))
        for kp, f, v in zip(fc.keyframe_points, fl, values):
            kp.co = (f, v); kp.interpolation = 'LINEAR'
        fc.update()
    for bn in bones:
        path = 'pose.bones["%s"].rotation_quaternion' % bn
        for i in range(4):
            write(path, i, bn, [q[i] for q in series[bn]])
    for i in range(3):
        write('pose.bones["pelvis"].location', i, 'pelvis', [frames[f]['__pelvis_loc'][i] for f in fl])
    act.frame_range = (keys[0][0], keys[-1][0]); act.use_frame_range = True
    sc = bpy.context.scene
    sc.frame_start, sc.frame_end = keys[0][0], keys[-1][0]
    return {'action': name, 'frames': len(frames), 'bones': len(bones), 'max_gap_cm': max(gaps)}

# ---------------------------------------------------------------------------
# QA: folga braco x tronco e altura da lamina
def _seg_dist(p, a, b):
    ab = b - a
    t = max(0.0, min(1.0, (p - a).dot(ab) / max(ab.length_squared, 1e-9)))
    return (a + ab * t - p).length

def arm_clearance():
    """Menor distancia (cm) de antebraco/mao (2 lados) ao eixo do tronco (spine_01 -> neck_01)."""
    P = ARM.pose.bones
    a = P['spine_01'].head; b = P['neck_01'].head
    best = (1e9, '')
    for s in ('l', 'r'):
        pts = [('lowerarm_' + s, P['lowerarm_' + s].head, P['hand_' + s].head),
               ('hand_' + s, P['hand_' + s].head, P['middle_02_' + s].head)]
        for name, p0, p1 in pts:
            for i in range(9):
                q = p0.lerp(p1, i / 8)
                d = _seg_dist(q, a, b)
                if d < best[0]: best = (d, name)
    return round(best[0], 1), best[1]

def blade_min_z():
    axe = bpy.data.objects.get('PREVIEW_Axe')
    if not axe: return None
    bpy.context.view_layer.update()
    return min((axe.matrix_world @ v.co).z for v in axe.data.vertices) * 100.0

def ground_axe(pose, target_z=0.0, iters=3):
    """Ajusta grip.u para a parte mais baixa da lamina ficar em target_z (cm)."""
    for _ in range(iters):
        pose_axe(pose)
        dz = target_z - blade_min_z()
        g = pose['axe']['grip']
        pose['axe']['grip'] = Vector((g.x, g.y, g.z + dz))
        if abs(dz) < 0.3: break
    return pose


def wrist_angles():
    """Angulo (graus) antebraco x nos dos dedos, (L, R). Repouso ~5; natural <= ~65."""
    B = ARM.data.bones; PB = ARM.pose.bones; out = []
    for s in ('l', 'r'):
        fa = (PB['hand_'+s].head - PB['lowerarm_'+s].head).normalized()
        M = PB['hand_'+s].matrix @ B['hand_'+s].matrix_local.inverted()
        fd = (M @ B['middle_01_'+s].head_local - M @ B['middle_metacarpal_'+s].head_local).normalized()
        out.append(round(math.degrees(fa.angle(fd))))
    return tuple(out)

def qa_pose(pose):
    info = pose_axe(pose)
    return {'gap': max(info['gap_r'], info['gap_l']), 'wrist': wrist_angles(), 'clear': arm_clearance()[0], 'blade_z': round(blade_min_z())}


# ---------------------------------------------------------------------------
# Export UE: bake ik_* + FBX (so armature, range a partir do f0) + verificacao ida/volta
IK_MAP = [('ik_hand_gun', 'hand_r'), ('ik_hand_r', 'hand_r'), ('ik_hand_l', 'hand_l'),
          ('ik_foot_l', 'foot_l'), ('ik_foot_r', 'foot_r')]

def bake_ik_bones(act):
    import bpy
    sc = bpy.context.scene
    ARM.animation_data.action = act
    B = ARM.data.bones; P = ARM.pose.bones
    f0, f1 = int(act.frame_range[0]), int(act.frame_range[1])
    frames = list(range(f0, f1 + 1))
    data = {ik: [] for ik, _ in IK_MAP}
    for ik, _ in IK_MAP: P[ik].rotation_mode = 'QUATERNION'
    for f in frames:
        sc.frame_set(f)
        for ik, src in IK_MAP:
            P[ik].matrix = P[src].matrix @ B[src].matrix_local.inverted() @ B[ik].matrix_local
            bpy.context.view_layer.update()
            data[ik].append((P[ik].rotation_quaternion.copy(), P[ik].location.copy()))
    def write(path, idx, group, values):
        fc = act.fcurve_ensure_for_datablock(ARM, path, index=idx, group_name=group)
        fc.keyframe_points.clear(); fc.keyframe_points.add(len(values))
        for kp, f, v in zip(fc.keyframe_points, frames, values):
            kp.co = (f, v); kp.interpolation = 'LINEAR'
        fc.update()
    for ik, _ in IK_MAP:
        prev = None; qs = []
        for q, _l in data[ik]:
            if prev is not None and prev.dot(q) < 0: q = -q
            qs.append(q); prev = q
        for i in range(4): write('pose.bones["%s"].rotation_quaternion' % ik, i, ik, [q[i] for q in qs])
        for i in range(3): write('pose.bones["%s"].location' % ik, i, ik, [l[i] for _q, l in data[ik]])

def export_action_fbx(act_name, from_zero=True):
    """from_zero=True: repete o 1o frame no f0 (golpes: impacto em ms exatos). Loops: from_zero=False."""
    import bpy, os
    sc = bpy.context.scene
    act = bpy.data.actions[act_name]
    bake_ik_bones(act)
    ARM.animation_data.action = act
    f_end = int(act.frame_range[1])
    out_dir = os.path.join(os.path.dirname(bpy.data.filepath), 'UmbraAnimExport')
    os.makedirs(out_dir, exist_ok=True)
    path = os.path.join(out_dir, act_name + '.fbx')
    prev = (sc.frame_start, sc.frame_end, ARM.hide_get())
    sc.frame_start, sc.frame_end = (0 if from_zero else int(act.frame_range[0])), f_end
    ARM.hide_set(False)
    for o in bpy.context.view_layer.objects: o.select_set(False)
    ARM.select_set(True); bpy.context.view_layer.objects.active = ARM
    bpy.ops.export_scene.fbx(
        filepath=path, use_selection=True, object_types={'ARMATURE'},
        apply_unit_scale=True, apply_scale_options='FBX_SCALE_NONE', global_scale=1.0,
        axis_forward='-Z', axis_up='Y', primary_bone_axis='Y', secondary_bone_axis='X',
        add_leaf_bones=False, use_armature_deform_only=False,
        bake_anim=True, bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False,
        bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True,
        bake_anim_step=1.0, bake_anim_simplify_factor=0.0)
    sc.frame_start, sc.frame_end = prev[0], prev[1]
    ARM.hide_set(prev[2])
    # verificacao ida/volta (o importador do Blender desloca 1 frame)
    main = bpy.context.window.scene
    bones = ('pelvis', 'hand_r', 'hand_l', 'foot_l', 'head', 'ik_hand_gun', 'ik_foot_r')
    ref = {}
    for f in range(0, f_end + 1, max(1, f_end // 6)):
        main.frame_set(f)
        ref[f] = {b: (ARM.matrix_world @ ARM.pose.bones[b].head).copy() for b in bones}
    bo = set(bpy.data.objects); ba = set(bpy.data.actions); bm = set(bpy.data.armatures)
    tmp = bpy.data.scenes.new('ZZ_fbx_check'); bpy.context.window.scene = tmp
    bpy.ops.import_scene.fbx(filepath=path)
    arm2 = next(o for o in bpy.data.objects if o not in bo and o.type == 'ARMATURE')
    errs = []
    for shift in (0, 1, -1):
        e_ = 0.0
        for f in ref:
            if from_zero is False and f < act.frame_range[0]: continue
            tmp.frame_set(f + shift)
            e_ = max(e_, max((arm2.matrix_world @ arm2.pose.bones[b].head - ref[f][b]).length for b in bones))
        errs.append(e_)
    err = min(errs)
    bpy.context.window.scene = main
    for o in set(bpy.data.objects) - bo: bpy.data.objects.remove(o, do_unlink=True)
    for a in set(bpy.data.actions) - ba: bpy.data.actions.remove(a)
    for a in set(bpy.data.armatures) - bm: bpy.data.armatures.remove(a)
    bpy.data.scenes.remove(tmp)
    return {'fbx': path, 'frames_exportados': f_end + 1, 'erro_ida_volta_cm': round(err * 100, 3)}


# ---------------------------------------------------------------------------
# Pernas: IK analitico de 2 ossos com pes plantados (pose 'feet').
# 'feet': {'l': {...}, 'r': {...}} com offset (r,f,u) cm, yaw (graus, + = gira p/ esquerda),
# heel (graus, + = calcanhar sobe pivotando na ponta do pe). Base = pes da pose de referencia.
LEG_BONES = ('thigh_l', 'calf_l', 'foot_l', 'ball_l', 'thigh_r', 'calf_r', 'foot_r', 'ball_r')
FEET_REF = {}

def capture_feet(ref_pose):
    """Grava a matriz de foot/ball da pose de referencia (pernas em FK) como pes plantados."""
    apply_pose({k: v for k, v in ref_pose.items() if k != 'axe'})
    bpy.context.view_layer.update()
    for s in ('l', 'r'):
        FEET_REF[s] = {'foot': ARM.pose.bones['foot_' + s].matrix.copy(),
                       'ball': ARM.pose.bones['ball_' + s].matrix.copy()}

def _foot_targets(side, spec):
    base_f = FEET_REF[side]['foot']; base_b = FEET_REF[side]['ball']
    off = c(*spec.get('offset', (0, 0, 0)))
    pivot = base_b.translation.copy()           # gira/levanta em torno da bola do pe
    yaw = Matrix.Rotation(math.radians(spec.get('yaw', 0.0)), 4, 'Z')
    M_yaw = Matrix.Translation(pivot + off) @ yaw @ Matrix.Translation(-pivot)
    foot = M_yaw @ base_f
    ball = M_yaw @ base_b
    heel = spec.get('heel', 0.0)
    if abs(heel) > 1e-3:
        lat = (foot.to_3x3() @ Vector((1, 0, 0)))
        fwd = (ball.translation - foot.translation); fwd.z = 0; fwd.normalize()
        axis = Vector((0, 0, 1)).cross(fwd).normalized()   # lateral horizontal
        piv = ball.translation.copy()
        R = Matrix.Translation(piv) @ Matrix.Rotation(math.radians(-heel), 4, axis) @ Matrix.Translation(-piv)
        foot = R @ foot                                     # ball fica no chao (rotacao so do pe)
    return foot, ball

def solve_leg(side, spec):
    P = ARM.pose.bones
    bpy.context.view_layer.update()
    foot_t, ball_t = _foot_targets(side, spec)
    T = foot_t.translation
    up_n, lo_n, ft_n = 'thigh_' + side, 'calf_' + side, 'foot_' + side
    S = P[up_n].head.copy()
    S0 = head(up_n); E0 = head(lo_n); H0 = head(ft_n)
    a = (E0 - S0).length; b = (H0 - E0).length
    dist = (T - S).length
    d = min(dist, a + b - 0.05)
    u = (T - S).normalized()
    fwd = (ball_t.translation - foot_t.translation); fwd.z = 0
    fwd = fwd.normalized() if fwd.length > 1e-4 else c(0, 1, 0)
    pole = (S + T) * 0.5 + fwd * 60 + c(*spec.get('knee', (0, 0, 0)))
    v = pole - S; v = (v - v.project(u)).normalized()
    x = (a*a - b*b + d*d) / (2*d); h = math.sqrt(max(a*a - x*x, 0.0))
    E = S + u*x + v*h
    Tc = S + u*d
    n0 = (E0 - S0).cross(H0 - E0)
    if n0.length < 1e-4: n0 = Vector((1, 0, 0))
    n = (E - S).cross(Tc - E)
    R_up = _frame(E - S, n) @ _frame(E0 - S0, n0).inverted()
    R_lo = _frame(Tc - E, n) @ _frame(H0 - E0, n0).inverted()
    for name, R, hp in ((up_n, R_up, S), (lo_n, R_lo, E)):
        rest = ARM.data.bones[name].matrix_local
        P[name].matrix = Matrix.Translation(hp) @ (R @ rest.to_3x3()).to_4x4()
        bpy.context.view_layer.update()
        P[name].location = Vector()
    P[ft_n].matrix = Matrix.Translation(Tc) @ foot_t.to_3x3().to_4x4()
    bpy.context.view_layer.update(); P[ft_n].location = Vector()
    P['ball_' + side].matrix = Matrix.Translation(P['ball_' + side].head) @ ball_t.to_3x3().to_4x4()
    bpy.context.view_layer.update(); P['ball_' + side].location = Vector()
    return round(dist - d, 1)

def knee_angles():
    """Flexao do joelho (graus) L, R: 0 = perna reta."""
    P = ARM.pose.bones; out = []
    for s in ('l', 'r'):
        a = P['calf_' + s].head - P['thigh_' + s].head; b = P['foot_' + s].head - P['calf_' + s].head
        out.append(round(math.degrees(a.angle(b))))
    return tuple(out)


# ---------------------------------------------------------------------------
# Corpo com rotacao distribuida + busca automatica do machado (regras de QA)
def body2(yaw, lean=6, drop=-8, shift=0.0, back=0.0, side=0.0, feet=None):
    """yaw: giro total do tronco (+ = p/ esquerda); quadril leva 45%, coluna 55%.
    drop: afundar quadril (cm, negativo); shift: + = peso p/ esquerda; back: + = quadril p/ tras."""
    sp = yaw * 0.55 / 3.0
    p = {'pelvis_loc': (shift, back, drop), 'pelvis': (lean * 0.4, side * 0.5, 12 + yaw * 0.45),
         'spine_01': (lean, side * 0.3, sp), 'spine_03': (lean, side * 0.3, sp), 'spine_05': (lean * 0.6, 0, sp),
         'neck_01': (-lean * 0.4, 0, -(yaw + 12) * 0.4), 'head': (-lean * 0.4, 0, -(yaw + 12) * 0.4)}
    p['feet'] = feet or {'l': {}, 'r': {}}
    p.update(fist('r', 1.0)); p.update(fist('l', 1.0))
    return p

def axe_spec(grip, head_deg, pitch, roll, sp, pole, es=1):
    h = math.radians(head_deg)
    d = c(math.cos(h), math.sin(h), pitch).normalized()
    e = Quaternion(d, math.radians(roll)) @ c(-math.sin(h) * es, math.cos(h) * es, 0)
    return {'grip': c(*grip), 'up': d, 'edge': e, 'spacing': sp,
            'pole_r': (-pole[0], pole[1], pole[2]), 'pole_l': pole}

def fit_axe(body, grs, gfs, gus, hds, pitches, rolls, sps, ess=(1,), poles=((25,0,-20), (40,10,0), (45,20,-15)), min_clear=16, max_wrist=60):
    import itertools
    best = None
    for gr, gf, gu, hd, pitch, roll, sp, es, pole in itertools.product(grs, gfs, gus, hds, pitches, rolls, sps, ess, poles):
        pose = dict(body); pose['axe'] = axe_spec((gr, gf, gu), hd, pitch, roll, sp, pole, es)
        info = pose_axe(pose)
        if max(info['gap_r'], info['gap_l']) > 1: continue
        w = max(wrist_angles()); cl = arm_clearance()[0]
        score = max(0, w - max_wrist) * 2 + max(0, min_clear - cl) * 10 + w * 0.1 - cl * 0.05
        if best is None or score < best[0]:
            best = (score, (gr, gf, gu, hd, pitch, roll, sp, pole, es), {'wrist': wrist_angles(), 'clear': cl})
    return best


# ---------------------------------------------------------------------------
# Folga real pela malha: menor distancia (cm) entre vertices de antebraco/mao e do tronco.
_MC_CACHE = {}
def mesh_clear(mesh_name='SKM_Quinn_Simple_LOD2'):
    from mathutils.kdtree import KDTree
    me = bpy.data.objects[mesh_name]
    if 'idx' not in _MC_CACHE:
        vg = {g.index: g.name for g in me.vertex_groups}
        armn = {'lowerarm_l','lowerarm_r','hand_l','hand_r','lowerarm_twist_01_l','lowerarm_twist_02_l','lowerarm_twist_01_r','lowerarm_twist_02_r'}
        torn = {'spine_01','spine_02','spine_03','spine_04','spine_05','pelvis'}
        A = []; T = []
        for v in me.data.vertices:
            if not v.groups: continue
            n = vg.get(max(v.groups, key=lambda x: x.weight).group, '')
            if n in armn: A.append(v.index)
            elif n in torn: T.append(v.index)
        _MC_CACHE['idx'] = (A, T[::2])
    A, T = _MC_CACHE['idx']
    dg = bpy.context.evaluated_depsgraph_get()
    ob = me.evaluated_get(dg); m = ob.to_mesh(); mw = ob.matrix_world
    kd = KDTree(len(T))
    for i, vi in enumerate(T): kd.insert(mw @ m.vertices[vi].co, i)
    kd.balance()
    d = min(kd.find(mw @ m.vertices[vi].co)[2] for vi in A[::2])
    ob.to_mesh_clear()
    return round(d * 100, 1)

def fit_axe2(body, grs, gfs, gus, hds, pitches, rolls, sps, ess=(1,), poles=((25,0,-20), (40,10,0), (45,20,-15), (55,30,0)), max_wrist=60, min_mesh=3.0, top=10):
    """Busca rapida pelo eixo + confirmacao pela malha nos melhores candidatos."""
    import itertools
    cands = []
    for gr, gf, gu, hd, pitch, roll, sp, es, pole in itertools.product(grs, gfs, gus, hds, pitches, rolls, sps, ess, poles):
        pose = dict(body); pose['axe'] = axe_spec((gr, gf, gu), hd, pitch, roll, sp, pole, es)
        info = pose_axe(pose)
        if max(info['gap_r'], info['gap_l']) > 1: continue
        w = max(wrist_angles()); cl = arm_clearance()[0]
        cands.append((max(0, w - max_wrist) * 2 + w * 0.1 - cl * 0.3, (gr, gf, gu, hd, pitch, roll, sp, pole, es)))
    cands.sort(key=lambda r: r[0])
    best = None
    for sc_, prm in cands[:top]:
        gr, gf, gu, hd, pitch, roll, sp, pole, es = prm
        pose = dict(body); pose['axe'] = axe_spec((gr, gf, gu), hd, pitch, roll, sp, pole, es)
        pose_axe(pose)
        mc = mesh_clear(); w = wrist_angles()
        score = max(0, max(w) - max_wrist) * 2 + max(0, min_mesh - mc) * 20 + max(w) * 0.1 - mc * 0.2
        if best is None or score < best[0]:
            best = (round(score, 2), prm, {'wrist': w, 'mesh_cm': mc, 'axis_cm': arm_clearance()[0]})
    return best


# ---------------------------------------------------------------------------
# Mãos: lado da palma, pegada e dedos vêm de umbra_anim_hands.py (o cálculo antigo, acima, errava nos corpos V2).
import os as _os
import sys as _sys
_sys.path.insert(0, _os.path.dirname(_os.path.abspath(__file__)))
import umbra_anim_hands as H  # noqa: E402

fist, _grip_point, _hand_frame = H.fist, H.grip_point, H.frame
