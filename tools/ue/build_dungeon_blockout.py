# build_dungeon_blockout.py — monta a blocagem de uma dungeon no UE 5.6.1 a partir da planta JSON.
#
# Roda DENTRO do editor (MCP system_control.execute_python ou Output Log > Python):
#   UMBRA_DUNGEON_ARGS = {'layout': 'D:/UmbraServerV2/tools/dungeon/vael_thorn_layout.json', 'phase': 'all'}
#   exec(open('D:/UmbraServerV2/tools/ue/build_dungeon_blockout.py', encoding='utf-8').read())
#
# phase: 'all' (padrão) | 'geometry' | 'lights' | 'markers' | 'nav' | 'art' | 'clear_art' | 'clear' | 'save'
# Idempotente: cada fase apaga antes os atores com a tag da fase (prefixo actor_prefix) e recria.
# Só mexe em atores com a tag 'umbra_blockout' (ou 'umbra_art'); o que você adicionar à mão fica intacto.
#
# 'art' (seção "art" da planta): paredes/piso/teto/escadas do Fantastic Dungeon Pack na grade, props
# (Necropolis, Valley_Gul, Medieval Sewer, FDP) no lugar dos blocos da legenda, tochas, braseiros,
# lustre, névoa e um PostProcessVolume limitado à dungeon. Tudo sem colisão e sem afetar a navegação
# (o .navgeo e os spawns do servidor não mudam); só o teto tem colisão, para a câmera. Os blocos de
# escada/props listados em hide_blockout_kinds ficam invisíveis, com a colisão intacta. 'all' não roda
# a arte: rode 'art' depois de 'geometry'. Para editar à mão, mova/troque os atores de
# <outliner_folder>/Arte; rodar 'art' de novo recria tudo (salve antes o que quiser manter).
#
# Geometria vem de tools/dungeon/dungeon_layout.py (o mesmo arquivo gera o SQL dos spawns).
# Guia: docs_main/GUIA_DUNGEON_VAEL_THORN_UE561.md
import importlib
import math
import os
import sys

import unreal

_ARGS = globals().get('UMBRA_DUNGEON_ARGS', {}) or {}
_LAYOUT = _ARGS.get('layout', 'D:/UmbraServerV2/tools/dungeon/vael_thorn_layout.json')
_PHASE = _ARGS.get('phase', 'all')
_TAG = 'umbra_blockout'
_ART_TAG = 'umbra_art'

sys.path.insert(0, os.path.dirname(os.path.abspath(_LAYOUT)))
import dungeon_layout as DL  # noqa: E402
importlib.reload(DL)

LAY = DL.Layout(DL.load(_LAYOUT))
PFX = LAY.d.get('actor_prefix', 'DG_')
FOLDER = LAY.d.get('outliner_folder', 'Dungeon')
LEVEL = LAY.d['level']
MAT_DIR = '/Game/Dungeons/%s/Blockout' % FOLDER
SHAPES = {'cube': '/Engine/BasicShapes/Cube', 'cylinder': '/Engine/BasicShapes/Cylinder'}
BASE_MAT = '/Engine/BasicShapes/BasicShapeMaterial'

EAS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
LES = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
UES = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)


def log(msg):
    unreal.log('[UmbraDungeonBlockout] ' + msg)
    print(msg)


def ensure_level():
    world = UES.get_editor_world()
    if world and world.get_path_name().split('.')[0] == LEVEL:
        return
    dirty = [p.get_name() for p in unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages()]
    if dirty:
        raise RuntimeError('Há level com alteração não salva (%s). Salve ou descarte antes de rodar.' % dirty)
    if unreal.EditorAssetLibrary.does_asset_exist(LEVEL):
        ok = LES.load_level(LEVEL)
    else:
        ok = LES.new_level(LEVEL)
        log('level criado: ' + LEVEL)
    if not ok:
        raise RuntimeError('não consegui abrir/criar ' + LEVEL)


_MATS = {}


def material(color):
    if not color:
        return None
    key = 'MI_%sBlock_%02x%02x%02x' % (PFX, int(color[0] * 255), int(color[1] * 255), int(color[2] * 255))
    if key in _MATS:
        return _MATS[key]
    path = '%s/%s' % (MAT_DIR, key)
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        mi = unreal.load_asset(path)
    else:
        tools = unreal.AssetToolsHelpers.get_asset_tools()
        mi = tools.create_asset(key, MAT_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        unreal.MaterialEditingLibrary.set_material_instance_parent(mi, unreal.load_asset(BASE_MAT))
        unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(
            mi, 'Color', unreal.LinearColor(color[0], color[1], color[2], 1.0))
        unreal.EditorAssetLibrary.save_loaded_asset(mi)
    _MATS[key] = mi
    return mi


def clear(phase_tag=None):
    n = 0
    for a in EAS.get_all_level_actors():
        tags = [str(t) for t in a.tags]
        if _TAG in tags and (phase_tag is None or phase_tag in tags):
            EAS.destroy_actor(a)
            n += 1
    log('removidos %d atores%s' % (n, '' if phase_tag is None else ' (' + phase_tag + ')'))


def tag(actor, phase_tag, label, sub):
    actor.tags = [unreal.Name(_TAG), unreal.Name(phase_tag)]
    actor.set_actor_label(PFX + label)
    actor.set_folder_path('%s/%s' % (FOLDER, sub))


def build_geometry():
    clear('geo')
    counts = {}
    meshes = {k: unreal.load_asset(v) for k, v in SHAPES.items()}
    for b in LAY.all_boxes():
        kind = b['kind']
        counts[kind] = counts.get(kind, 0) + 1
        (x, y, z), (sx, sy, sz) = b['center'], b['size']
        a = EAS.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(x, y, z), unreal.Rotator(0, 0, b['yaw']))
        smc = a.static_mesh_component
        smc.set_static_mesh(meshes[b['shape']])
        a.set_actor_scale3d(unreal.Vector(sx / 100.0, sy / 100.0, max(sz, 1.0) / 100.0))
        mi = material(b['color'])
        if mi:
            smc.set_material(0, mi)
        if not b['collision']:
            smc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
            smc.set_editor_property('can_ever_affect_navigation', False)
            smc.set_editor_property('cast_shadow', False)
        tag(a, 'geo', '%s_%02d' % (kind, counts[kind]), 'Blockout/' + kind)
    log('geometria: %s' % counts)


def build_lights():
    clear('light')
    units = LAY.d.get('light_units')
    for i, l in enumerate(LAY.lights()):
        a = EAS.spawn_actor_from_class(unreal.PointLight, unreal.Vector(l['x'], l['y'], l['z']), unreal.Rotator(0, 0, 0))
        c = a.point_light_component
        if units:
            c.set_editor_property('intensity_units', getattr(unreal.LightUnits, units.upper()))
        c.set_intensity(l['intensity'])
        c.set_attenuation_radius(l['radius'])
        c.set_light_color(unreal.LinearColor(l['color'][0], l['color'][1], l['color'][2], 1.0))
        c.set_cast_shadows(False)
        tag(a, 'light', 'Luz_%02d' % (i + 1), 'Luzes')
    log('luzes: %d (Point Light, sem sombra; sem Directional/Sky no level de instância)' % len(LAY.lights()))


def build_markers():
    clear('marker')
    e = LAY.entry()
    a = EAS.spawn_actor_from_class(unreal.TargetPoint, unreal.Vector(e['x'], e['y'], e['z']), unreal.Rotator(0, 0, e['yaw']))
    tag(a, 'marker', 'Entrada', 'Marcadores')
    for s in LAY.spawns():
        a = EAS.spawn_actor_from_class(unreal.TargetPoint, unreal.Vector(s['x'], s['y'], s['z']), unreal.Rotator(0, 0, s['yaw']))
        tag(a, 'marker', 'Spawn_%02d_%s_%s' % (s['index'] + 1, s['role'], s['key']), 'Marcadores/' + (s['group'] or 'geral'))
    log('marcadores: entrada + %d spawns (só referência visual; o servidor lê o SQL gerado da planta)' % len(LAY.spawns()))


def build_nav():
    clear('nav')
    bd = LAY.bounds()
    mn, mx = bd['min'], bd['max']
    center = unreal.Vector((mn[0] + mx[0]) / 2, (mn[1] + mx[1]) / 2, (mn[2] + mx[2]) / 2)
    a = EAS.spawn_actor_from_class(unreal.NavMeshBoundsVolume, center, unreal.Rotator(0, 0, 0))
    # O volume nasce com o pincel padrão (cubo de 200 cm): escala = tamanho / 200.
    org, ext = a.get_actor_bounds(False)
    base = max(ext.x, 1.0) * 2.0
    a.set_actor_scale3d(unreal.Vector((mx[0] - mn[0]) / base, (mx[1] - mn[1]) / base, (mx[2] - mn[2]) / base))
    tag(a, 'nav', 'NavMeshBounds', 'Nav')
    org, ext = a.get_actor_bounds(False)
    log('NavMeshBoundsVolume: centro %s, meia-extensão %s (pincel base %.0f cm)' % (org, ext, base))
    unreal.SystemLibrary.execute_console_command(UES.get_editor_world(), 'RebuildNavigation')


# =====================================================================================
# Fase 'art' — arte por cima da blocagem (seção "art" da planta)
# =====================================================================================
ART = LAY.d.get('art') or {}
CS = LAY.cell
HALF = CS / 2.0
# Borda de parede: (dc, dr, yaw da peça, normal para dentro da célula, eixo X local da peça).
# As peças "oneSided" do FDP são planos com normal +Y local e X de 0 a 400; yaw 0 = normal +Y.
_EDGES = (
    (0, -1, 90.0, (-1.0, 0.0), (0.0, 1.0)),    # norte (+X)
    (0, 1, -90.0, (1.0, 0.0), (0.0, -1.0)),    # sul (-X)
    (1, 0, 180.0, (0.0, -1.0), (-1.0, 0.0)),   # leste (+Y)
    (-1, 0, 0.0, (0.0, 1.0), (1.0, 0.0)),      # oeste (-Y)
)
# Piso: canto do quadrado 400x400 (pivô no canto) para cada giro de 90°.
_FLOOR_CORNER = {0: (-1, -1), 90: (1, -1), 180: (1, 1), 270: (-1, 1)}


def _rnd(c, r, salt):
    h = (c * 73856093) ^ (r * 19349663) ^ (salt * 83492791)
    h = (h ^ (h >> 13)) * 1274126177
    return ((h ^ (h >> 16)) & 0xFFFF) / 65535.0


def _rot(vec, yaw):
    th = math.radians(yaw)
    x, y = vec[0], vec[1]
    return (x * math.cos(th) - y * math.sin(th), x * math.sin(th) + y * math.cos(th), vec[2] if len(vec) > 2 else 0.0)


def _base_z(c, r):
    """Piso mais baixo da célula (escada: a ponta de baixo da corrida)."""
    i = LAY.info(c, r)
    if 'z' in i:
        return float(i['z'])
    for run in LAY.stair_runs():
        if run['c0'] <= c <= run['c1'] and run['r0'] <= r <= run['r1']:
            return min(run['zn'], run['zs'])
    return 0.0


def art_plan():
    """Lista do que a fase 'art' cria (Python puro, sem spawn). Itens: mesh | light | fx | block."""
    items = []
    ceil_z = float(ART.get('ceiling_z', LAY.wall_top))
    piece_h = float(ART.get('wall_piece_h', 600))
    floors = ART.get('floor_meshes') or []
    torch = ART.get('torch') or {}
    every = max(1, int(torch.get('every', 4)))
    props = ART.get('props') or {}
    decor = ART.get('decor') or []
    web = ART.get('cobweb') or {}
    edge_n = 0
    for r in range(LAY.h):
        for c in range(LAY.w):
            if LAY.solid(c, r):
                continue
            x, y = LAY.center(c, r)
            base = _base_z(c, r)
            stairs = LAY.stairs(c, r)
            info = LAY.info(c, r)
            # --- piso e teto
            if floors and not stairs:
                k = int(_rnd(c, r, 1) * 4) % 4 * 90
                sx, sy = _FLOOR_CORNER[k]
                items.append(dict(t='mesh', kind='Piso', mesh=floors[int(_rnd(c, r, 2) * len(floors)) % len(floors)],
                                  loc=(x + sx * HALF, y + sy * HALF, base + 1.0), rot=(0, 0, k)))
            if ART.get('ceiling_mesh'):
                items.append(dict(t='mesh', kind='Teto', mesh=ART['ceiling_mesh'], shadow=False,
                                  loc=(x - HALF, y + HALF, ceil_z - 1.0), rot=(180, 0, 0)))
            # --- paredes, rodapé e tochas
            walls = []
            for dc, dr, yaw, n, ax in _EDGES:
                if not LAY.solid(c + dc, r + dr):
                    continue
                walls.append((dc, dr, yaw, n, ax))
                ex, ey = x + (-dr) * HALF, y + dc * HALF
                ox, oy = ex - ax[0] * HALF + n[0] * 1.5, ey - ax[1] * HALF + n[1] * 1.5
                z = base
                while z < ceil_z - 1.0:
                    items.append(dict(t='mesh', kind='Parede', mesh=ART['wall_mesh'], loc=(ox, oy, z), rot=(0, 0, yaw)))
                    z += piece_h
                if ART.get('trim_mesh'):
                    items.append(dict(t='mesh', kind='Rodape', mesh=ART['trim_mesh'], loc=(ox + n[0] * 0.5, oy + n[1] * 0.5, base), rot=(0, 0, yaw)))
                edge_n += 1
                if torch.get('mesh') and not stairs and edge_n % every == 0:
                    tz = base + float(torch.get('z_above_floor', 260))
                    tx, ty = ex + n[0] * 1.0, ey + n[1] * 1.0
                    items.append(dict(t='mesh', kind='Tocha', mesh=torch['mesh'], loc=(tx, ty, tz), rot=(0, 0, yaw)))
                    if torch.get('fx'):
                        o = _rot(torch.get('fx_offset', [0, 0, 0]), yaw)
                        items.append(dict(t='fx', kind='Tocha', fx=torch['fx'], loc=(tx + o[0], ty + o[1], tz + o[2]), scale=1.0))
                    if torch.get('light'):
                        L = torch['light']
                        o = _rot(L.get('offset', [0, 0, 0]), yaw)
                        items.append(dict(t='light', kind='Tocha', loc=(tx + o[0], ty + o[1], tz + o[2]), light=L))
            # --- teia em canto interno (parede N/S + parede L/O)
            if web.get('mesh') and len(walls) >= 2 and _rnd(c, r, 5) < float(web.get('chance', 0.5)):
                ns = [w for w in walls if w[0] == 0]
                ew = [w for w in walls if w[1] == 0]
                if ns and ew:
                    dc, dr, yaw, n, ax = ns[0]
                    side = ew[0][0]  # +1 = parede a leste
                    ex, ey = x + (-dr) * HALF, y + dc * HALF
                    items.append(dict(t='mesh', kind='Teia', mesh=web['mesh'], shadow=False,
                                      loc=(ex + n[0] * 4.0, ey + side * (HALF - 118.0) + n[1] * 4.0,
                                           ceil_z - float(web.get('z_below_ceiling', 150))), rot=(0, 0, yaw)))
            # --- props no lugar dos blocos da legenda
            pname = info.get('prop')
            if pname and pname in props:
                for piece in props[pname]:
                    sc = list(piece.get('scale', [1, 1, 1]))
                    if not sc[2] and piece.get('fit_h'):
                        sc[2] = (ceil_z - base) / float(piece['fit_h'])
                    items.append(dict(t='mesh', kind=pname.title(), mesh=piece['mesh'], scale=tuple(sc),
                                      loc=(x, y, base + float(piece.get('z', 0))), rot=(0, 0, float(piece.get('yaw', 0)))))
            elif decor and walls and not stairs and _rnd(c, r, 3) < float(ART.get('decor_chance', 0.2)):
                d = decor[int(_rnd(c, r, 4) * len(decor)) % len(decor)]
                dc, dr, yaw, n, ax = walls[0]
                along = (_rnd(c, r, 6) - 0.5) * 220.0
                items.append(dict(t='mesh', kind='Detalhe', mesh=d['mesh'], scale=(d.get('scale', 1.0),) * 3,
                                  loc=(x + (-dr) * (HALF - 110.0) + ax[0] * along, y + dc * (HALF - 110.0) + ax[1] * along, base),
                                  rot=(0, 0, _rnd(c, r, 7) * 360.0)))
    # --- escadas (uma peça por linha da corrida, por coluna)
    if ART.get('stairs_mesh'):
        for run in LAY.stair_runs():
            n = run['r1'] - run['r0'] + 1
            for i in range(n):
                hn = run['zn'] + (run['zs'] - run['zn']) * i / n
                hs = run['zn'] + (run['zs'] - run['zn']) * (i + 1) / n
                top, rise = max(hn, hs), abs(hn - hs)
                sz = rise / 104.0
                for c in range(run['c0'], run['c1'] + 1):
                    x, y = LAY.center(c, run['r0'] + i)
                    if hn > hs:
                        loc, yaw = (x + HALF, y + HALF, top - 4.0 * sz), 180.0
                    else:
                        loc, yaw = (x - HALF, y - HALF, top - 4.0 * sz), 0.0
                    items.append(dict(t='mesh', kind='Escada', mesh=ART['stairs_mesh'], loc=loc, rot=(0, 0, yaw),
                                      scale=(CS / 209.0, CS / 400.0, sz)))
    # --- fixtures (lustre, braseiros, velas, névoa...)
    for f in ART.get('fixtures', []):
        spots = []
        if 'ring' in f:
            rc, rr = f['ring']['cell']
            cx, cy = LAY.center(rc, rr)
            cnt = int(f['ring'].get('count', 8))
            rad = float(f['ring'].get('radius', 600))
            for k in range(cnt):
                a = 2 * math.pi * k / cnt
                spots.append((cx + rad * math.cos(a), cy + rad * math.sin(a), _base_z(rc, rr)))
        else:
            for cell in f.get('cells', [f.get('cell')] if f.get('cell') else []):
                cx, cy = LAY.center(cell[0], cell[1])
                spots.append((cx, cy, _base_z(cell[0], cell[1])))
        yaw = float(f.get('yaw', 0))
        for (fx_, fy_, fz_) in spots:
            z = float(f['z_abs']) if 'z_abs' in f else fz_ + float(f.get('z_above_floor', 0))
            kind = 'Fixo'
            if f.get('mesh'):
                items.append(dict(t='mesh', kind=kind, mesh=f['mesh'], loc=(fx_, fy_, z), rot=(0, 0, yaw),
                                  scale=(f.get('scale', 1.0),) * 3))
            if f.get('fx'):
                o = _rot(f.get('fx_offset', [0, 0, 0]), yaw)
                items.append(dict(t='fx', kind=kind, fx=f['fx'], loc=(fx_ + o[0], fy_ + o[1], z + o[2]), scale=f.get('fx_scale', 1.0)))
            if f.get('light'):
                o = _rot(f['light'].get('offset', [0, 0, 0]), yaw)
                items.append(dict(t='light', kind=kind, loc=(fx_ + o[0], fy_ + o[1], z + o[2]), light=f['light']))
    return items


def _art_tag(actor, label, sub):
    actor.tags = [unreal.Name(_ART_TAG)]
    actor.set_actor_label(PFX + 'Art_' + label)
    actor.set_folder_path('%s/Arte/%s' % (FOLDER, sub))


def _set_blockout_hidden(hidden):
    kinds = tuple(PFX + k + '_' for k in ART.get('hide_blockout_kinds', []))
    n = 0
    for a in EAS.get_all_level_actors():
        tags = [str(t) for t in a.tags]
        if _TAG in tags and 'geo' in tags and a.get_actor_label().startswith(kinds):
            smc = a.static_mesh_component
            smc.set_editor_property('visible', not hidden)
            a.set_actor_hidden_in_game(hidden)
            n += 1
    return n


def clear_art():
    n = 0
    for a in EAS.get_all_level_actors():
        if _ART_TAG in [str(t) for t in a.tags]:
            EAS.destroy_actor(a)
            n += 1
    shown = _set_blockout_hidden(False)
    log('arte removida: %d atores; %d blocos visíveis de novo' % (n, shown))


def _box_actor(center, size, color, label, sub):
    a = EAS.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*center), unreal.Rotator(0, 0, 0))
    smc = a.static_mesh_component
    smc.set_static_mesh(unreal.load_asset(SHAPES['cube']))
    a.set_actor_scale3d(unreal.Vector(size[0] / 100.0, size[1] / 100.0, size[2] / 100.0))
    mi = material(color)
    if mi:
        smc.set_material(0, mi)
    smc.set_editor_property('can_ever_affect_navigation', False)
    _art_tag(a, label, sub)
    return a


def build_art():
    if not ART:
        log('planta sem seção "art": nada a fazer')
        return
    clear_art()
    items = art_plan()
    cache = {}
    counts = {}

    def asset(path):
        if path not in cache:
            cache[path] = unreal.load_asset(path)
            if not cache[path]:
                log('AVISO: asset não encontrado ' + path)
        return cache[path]

    units = getattr(unreal.LightUnits, 'CANDELAS')
    for it in items:
        kind = it['kind']
        counts[(it['t'], kind)] = counts.get((it['t'], kind), 0) + 1
        idx = counts[(it['t'], kind)]
        loc = unreal.Vector(*it['loc'])
        if it['t'] == 'mesh':
            sm = asset(it['mesh'])
            if not sm:
                continue
            rr = it.get('rot', (0, 0, 0))
            a = EAS.spawn_actor_from_class(unreal.StaticMeshActor, loc, unreal.Rotator(rr[0], rr[1], rr[2]))
            smc = a.static_mesh_component
            smc.set_static_mesh(sm)
            sc = it.get('scale')
            if sc:
                a.set_actor_scale3d(unreal.Vector(*sc))
            smc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
            smc.set_editor_property('can_ever_affect_navigation', False)
            if it.get('shadow') is False:
                smc.set_editor_property('cast_shadow', False)
            _art_tag(a, '%s_%03d' % (kind, idx), kind)
        elif it['t'] == 'fx':
            sysa = asset(it['fx'])
            if not sysa:
                continue
            a = EAS.spawn_actor_from_class(unreal.NiagaraActor, loc, unreal.Rotator(0, 0, 0))
            nc = a.get_editor_property('niagara_component')
            nc.set_asset(sysa)
            s = float(it.get('scale', 1.0))
            if abs(s - 1.0) > 1e-3:
                a.set_actor_scale3d(unreal.Vector(s, s, s))
            _art_tag(a, 'FX_%s_%03d' % (kind, idx), 'Efeitos')
        elif it['t'] == 'light':
            L = it['light']
            a = EAS.spawn_actor_from_class(unreal.PointLight, loc, unreal.Rotator(0, 0, 0))
            c = a.point_light_component
            c.set_editor_property('intensity_units', units)
            c.set_intensity(float(L.get('intensity', 10)))
            c.set_attenuation_radius(float(L.get('radius', 1000)))
            col = L.get('color', [1, 0.7, 0.4])
            c.set_light_color(unreal.LinearColor(col[0], col[1], col[2], 1.0))
            c.set_cast_shadows(bool(L.get('shadow', False)))
            c.set_editor_property('source_radius', float(L.get('source_radius', 8)))
            _art_tag(a, 'Luz_%s_%03d' % (kind, idx), 'Luzes')

    # Teto sólido: fecha a caixa (Lumen/sombra) e segura a câmera; não entra na navegação.
    bd = LAY.bounds(pad=float(LAY.t) + 40.0)
    mn, mx = bd['min'], bd['max']
    ceil_z = float(ART.get('ceiling_z', LAY.wall_top))
    th = float(ART.get('ceiling_thickness', 120))
    _box_actor(((mn[0] + mx[0]) / 2, (mn[1] + mx[1]) / 2, ceil_z + th / 2),
               (mx[0] - mn[0], mx[1] - mn[1], th), ART.get('ceiling_color', [0.02, 0.02, 0.02]), 'Teto_Solido', 'Teto')

    # PostProcessVolume limitado à dungeon (o level é carregado dentro do mundo do hub: nada global).
    post = ART.get('post') or {}
    if post:
        bd = LAY.bounds(pad=200.0)
        mn, mx = bd['min'], bd['max']
        center = unreal.Vector((mn[0] + mx[0]) / 2, (mn[1] + mx[1]) / 2, (mn[2] + mx[2]) / 2)
        ppv = EAS.spawn_actor_from_class(unreal.PostProcessVolume, center, unreal.Rotator(0, 0, 0))
        org, ext = ppv.get_actor_bounds(False)
        base = max(ext.x, 1.0) * 2.0
        ppv.set_actor_scale3d(unreal.Vector((mx[0] - mn[0]) / base, (mx[1] - mn[1]) / base, (mx[2] - mn[2]) / base))
        ppv.set_editor_property('unbound', False)
        ppv.set_editor_property('priority', 1.0)
        st = ppv.get_editor_property('settings')
        if 'vignette' in post:
            st.set_editor_property('override_vignette_intensity', True)
            st.set_editor_property('vignette_intensity', float(post['vignette']))
        if 'bloom' in post:
            st.set_editor_property('override_bloom_intensity', True)
            st.set_editor_property('bloom_intensity', float(post['bloom']))
        if 'exposure_bias' in post:
            st.set_editor_property('override_auto_exposure_bias', True)
            st.set_editor_property('auto_exposure_bias', float(post['exposure_bias']))
        if 'saturation' in post:
            sv = float(post['saturation'])
            st.set_editor_property('override_color_saturation', True)
            st.set_editor_property('color_saturation', unreal.Vector4(sv, sv, sv, 1.0))
        ppv.set_editor_property('settings', st)
        _art_tag(ppv, 'PostProcess', 'Luzes')

    hidden = _set_blockout_hidden(True)
    summary = {}
    for (t, k), v in counts.items():
        summary['%s:%s' % (t, k)] = v
    log('arte: %s; blocos escondidos (colisão mantida): %d' % (summary, hidden))


def save():
    LES.save_current_level()
    log('level salvo: ' + LEVEL)


ensure_level()
if _PHASE == 'clear':
    clear()
elif _PHASE == 'save':
    save()
elif _PHASE == 'art':
    build_art()
    save()
elif _PHASE == 'clear_art':
    clear_art()
    save()
else:
    if _PHASE in ('all', 'geometry'):
        build_geometry()
    if _PHASE in ('all', 'lights'):
        build_lights()
    if _PHASE in ('all', 'markers'):
        build_markers()
    if _PHASE in ('all', 'nav'):
        build_nav()
    save()
