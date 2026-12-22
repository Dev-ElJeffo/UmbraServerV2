# build_dungeon_blockout.py — monta a blocagem de uma dungeon no UE 5.6.1 a partir da planta JSON.
#
# Roda DENTRO do editor (MCP system_control.execute_python ou Output Log > Python):
#   UMBRA_DUNGEON_ARGS = {'layout': 'D:/UmbraServerV2/tools/dungeon/vael_thorn_layout.json', 'phase': 'all'}
#   exec(open('D:/UmbraServerV2/tools/ue/build_dungeon_blockout.py', encoding='utf-8').read())
#
# phase: 'all' (padrão) | 'geometry' | 'lights' | 'markers' | 'nav' | 'clear' | 'save'
# Idempotente: cada fase apaga antes os atores com a tag da fase (prefixo actor_prefix) e recria.
# Só mexe em atores com a tag 'umbra_blockout'; o que você adicionar à mão no level fica intacto.
#
# Geometria vem de tools/dungeon/dungeon_layout.py (o mesmo arquivo gera o SQL dos spawns).
# Guia: docs_main/GUIA_DUNGEON_VAEL_THORN_UE561.md
import importlib
import os
import sys

import unreal

_ARGS = globals().get('UMBRA_DUNGEON_ARGS', {}) or {}
_LAYOUT = _ARGS.get('layout', 'D:/UmbraServerV2/tools/dungeon/vael_thorn_layout.json')
_PHASE = _ARGS.get('phase', 'all')
_TAG = 'umbra_blockout'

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
    for i, l in enumerate(LAY.lights()):
        a = EAS.spawn_actor_from_class(unreal.PointLight, unreal.Vector(l['x'], l['y'], l['z']), unreal.Rotator(0, 0, 0))
        c = a.point_light_component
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


def save():
    LES.save_current_level()
    log('level salvo: ' + LEVEL)


ensure_level()
if _PHASE == 'clear':
    clear()
elif _PHASE == 'save':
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
