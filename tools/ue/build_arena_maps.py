# build_arena_maps.py — monta/corrige os mapas da arena no Unreal Editor (Python do editor, via MCP ou Output Log).
# Guia: docs_main/GUIA_INSTANCIA_CEU_ARENAS_UE561.md.
#
# Uso (no editor, sem PIE rodando):
#   exec(open(r"D:/UmbraServerV2/tools/ue/build_arena_maps.py", encoding="utf-8").read())
#   fix_coliseum()   # piso do Coliseu até debaixo da arquibancada (fecha as fendas pretas na base do muro)
#   build_grand()    # cria/recria o Lvl_Arena_Grand01 (Grande Arena, ~110 m) do zero
#   nav_export()     # recalcula a navmesh do level aberto e exporta o .navgeo (Umbra.Nav.Export)
#
# Coordenadas LOCAIS (chão em z = 0). Os levels de arena não têm luz/céu/Player Start: entram como level instance
# no Lvl_Arena_Hub, e o céu vem do molde da instância (Manager → Instâncias → Céu da instância).
import math
import unreal

CUBE = "/Engine/BasicShapes/Cube.Cube"          # 100 uu, centrado
CYL = "/Engine/BasicShapes/Cylinder.Cylinder"   # Ø 100, altura 100, centrado
MAT_FLOOR = "/Game/Megascans/Surfaces/Flagstone_Floor_vl1iaf0lw/MI_Flagstone_Floor_vl1iaf0lw_2K.MI_Flagstone_Floor_vl1iaf0lw_2K"
MAT_WALL = "/Game/ModularOldTown/Materials/MI_FlatStoneWall.MI_FlatStoneWall"

COLISEUM = "/Game/Maps/Arena/Lvl_Arena_Coliseum01"
GRAND = "/Game/Maps/Arena/Lvl_Arena_Grand01"

_les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
_eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def _spawn(label, mesh, mat, loc, scale, yaw=0.0, folder="Arena", tags=None):
    a = _eas.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*loc), unreal.Rotator(0, 0, yaw))
    a.set_actor_label(label)
    a.set_actor_scale3d(unreal.Vector(*scale))
    smc = a.static_mesh_component
    smc.set_static_mesh(unreal.load_asset(mesh))
    smc.set_material(0, unreal.load_asset(mat))
    a.set_folder_path(folder)
    if tags:
        a.tags = [unreal.Name(t) for t in tags]
    return a


def _ring(prefix, r_center, depth, z_center, height, seg_deg, outer_r, skip_angles, mat, folder, tags=None):
    """Anel de caixas (segmentos tangentes). Comprimento pela corda externa +3% para fechar as frestas."""
    n = int(round(360.0 / seg_deg))
    half = math.radians(seg_deg / 2.0)
    length = 2.0 * outer_r * math.tan(half) * 1.03
    k = 0
    for i in range(n):
        ang = i * seg_deg
        if any(abs(((ang - s + 180.0) % 360.0) - 180.0) < seg_deg / 2.0 for s in skip_angles):
            continue
        k += 1
        rad = math.radians(ang)
        _spawn("%s%02d" % (prefix, k), CUBE, mat,
               (r_center * math.cos(rad), r_center * math.sin(rad), z_center),
               (depth / 100.0, length / 100.0, height / 100.0), yaw=ang, folder=folder, tags=tags)
    return k


def _find(label):
    for a in _eas.get_all_level_actors():
        if a.get_actor_label() == label:
            return a
    return None


def _save():
    _les.save_current_level()


def nav_export():
    """Recalcula a navmesh do level aberto e grava data/navmesh/<Level>.navgeo."""
    world = unreal.EditorLevelLibrary.get_editor_world()
    unreal.SystemLibrary.execute_console_command(world, "RebuildNavigation")
    unreal.SystemLibrary.execute_console_command(world, "Umbra.Nav.Export")
    return "nav ok"


def fix_coliseum():
    """Piso do Coliseu até a borda de fora da arquibancada (r 4400): os muros retos deixavam fendas para o vazio."""
    _les.load_level(COLISEUM)
    piso = _find("Col_Piso")
    if not piso:
        raise RuntimeError("Col_Piso não encontrado")
    piso.set_actor_scale3d(unreal.Vector(88.0, 88.0, 0.2))   # Ø 8800, topo em z = 0
    piso.set_actor_location(unreal.Vector(0, 0, -10), False, False)
    _save()
    return "coliseu ok"


def build_grand():
    """Grande Arena (~110 m, pensada para 5x5). Recria o level inteiro."""
    R = 5500.0            # raio do piso jogável (face de dentro do muro)
    SEG = 7.5             # 48 segmentos
    ENT = [0.0, 180.0]    # entradas em +X e −X
    if unreal.EditorAssetLibrary.does_asset_exist(GRAND):
        _les.load_level(GRAND)
        for a in _eas.get_all_level_actors():
            if a.get_class().get_name() in ("StaticMeshActor", "NavMeshBoundsVolume"):
                _eas.destroy_actor(a)
    else:
        _les.new_level(GRAND)

    # Piso único até debaixo da arquibancada (sem fresta para o vazio).
    _spawn("Grd_Piso", CYL, MAT_FLOOR, (0, 0, -10), (142.0, 142.0, 0.2))
    # Tablado central baixo (sobe andando; 30 uu < degrau máximo).
    _spawn("Grd_Tablado", CYL, MAT_WALL, (0, 0, 15), (16.0, 16.0, 0.3))

    # Muro: face de dentro em r = R, 3,5 m de altura.
    _ring("Grd_Muro", R + 30, 60, 175, 350, SEG, R + 60, ENT, MAT_WALL, "Arena/Muro")

    # Arquibancada (tag arena_stands): plataforma r 5560..6800 com topo em z 600, mureta, 2 degraus e fundo.
    st = ["arena_stands"]
    _ring("Arq_Plat", 6180, 1240, 300, 600, SEG, 6800, ENT, MAT_FLOOR, "Arena/Arquibancada", st)
    _ring("Arq_Mureta", 5600, 50, 660, 120, SEG, 5625, ENT, MAT_WALL, "Arena/Arquibancada", st)
    _ring("Arq_Degrau1_", 6575, 450, 650, 100, SEG, 6800, ENT, MAT_WALL, "Arena/Arquibancada", st)
    _ring("Arq_Degrau2_", 6700, 200, 750, 100, SEG, 6800, ENT, MAT_WALL, "Arena/Arquibancada", st)
    _ring("Arq_Fundo", 6825, 50, 650, 1300, SEG, 6850, ENT, MAT_WALL, "Arena/Arquibancada", st)

    # Entradas: corredor (vão de ~700) com laterais, arco e portão fechado (decorativo).
    for side, sx in (("L", 1.0), ("O", -1.0)):
        f = "Arena/Entradas"
        _spawn("Ent%s_LadoN" % side, CUBE, MAT_WALL, (sx * 6200, 400, 450), (14.0, 1.0, 9.0), folder=f)
        _spawn("Ent%s_LadoS" % side, CUBE, MAT_WALL, (sx * 6200, -400, 450), (14.0, 1.0, 9.0), folder=f)
        _spawn("Ent%s_Arco" % side, CUBE, MAT_WALL, (sx * 6200, 0, 1000), (14.0, 9.0, 2.0), folder=f)
        _spawn("Ent%s_Portao" % side, CUBE, MAT_WALL, (sx * 6850, 0, 350), (0.5, 7.0, 7.0), folder=f)

    # Cobertura: 4 pilares grandes e ruínas baixas (150 uu: dá para se esconder agachado do feixe/projétil).
    for i, (x, y) in enumerate(((2200, 2200), (-2200, 2200), (-2200, -2200), (2200, -2200)), 1):
        _spawn("Grd_Pilar%d" % i, CYL, MAT_WALL, (x, y, 250), (4.0, 4.0, 5.0), folder="Arena/Cobertura")
    ruins = [(3900, 45, 600), (3900, 135, 600), (3900, 225, 600), (3900, 315, 600), (2600, 90, 800), (2600, 270, 800)]
    for i, (r, ang, ln) in enumerate(ruins, 1):
        rad = math.radians(ang)
        _spawn("Grd_Ruina%d" % i, CUBE, MAT_WALL, (r * math.cos(rad), r * math.sin(rad), 75), (0.8, ln / 100.0, 1.5),
               yaw=ang, folder="Arena/Cobertura")

    # Navmesh: só o piso de dentro (o topo da arquibancada, z 600, fica fora para os bots).
    vol = _eas.spawn_actor_from_class(unreal.NavMeshBoundsVolume, unreal.Vector(0, 0, 100))
    vol.set_actor_label("NavMeshBounds_Grand")
    vol.set_actor_scale3d(unreal.Vector(56.0, 56.0, 4.0))   # 11200 x 11200 x 800
    vol.set_folder_path("Arena")
    _save()
    return "grand ok"
