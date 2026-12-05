# build_terrain_editavel.py — material de landscape EDITÁVEL À MÃO (roda DENTRO do UE via MCP, uma vez).
#
# Monta, em /Game/Environment/Terrain/Editavel:
#   Functions/MF_Umbra_Camada  textura de chão: Cor/Normal/ORM (assets do Fab/Megascans direto), escala, tint,
#                              repetição maior à distância (disfarça o ladrilho)
#   Functions/MF_Umbra_Rocha   rocha com projeção pelos 3 eixos (não estica em paredão)
#   Functions/MF_Umbra_Bioma   base -> encosta -> rocha pelo ângulo do chão, borda irregular por ruído
#   M_Umbra_LandscapeEditavel  LandscapeLayerBlend (pintura): Base + 8 biomas + Estrada + Trilha + Rocha
#                              (Base: fundo neutro p/ Fill Layer; vem cinza fosco, texturas trocáveis na MI)
#   MI_Umbra_LandscapeEditavel o painel: por bioma, texturas (miniatura, arrastar do Content Browser),
#                              escalas, ângulos e cores
# Depois de montado, TUDO se ajusta no editor (MI, grafo, pintura). O script não precisa rodar de novo.
#
#   UMBRA_ED_ARGS = {"steps": ["funcoes", "material"]}     # monta (não liga no landscape)
#   UMBRA_ED_ARGS = {"steps": ["aplicar"]}                 # põe a MI no landscape
#   exec(open(r"D:/UmbraServerV2/tools/ue/build_terrain_editavel.py", encoding="utf-8").read())
import json

import unreal

CONFIG_PATH = r"D:/UmbraServerV2/tools/ue/terrain_biomes.json"
ARGS = globals().get("UMBRA_ED_ARGS", {}) or {}
STEPS = ARGS.get("steps", ["funcoes", "material"])
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
S = unreal.MaterialSamplerType
SHARED = unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS
FIT = unreal.FunctionInputType

with open(CONFIG_PATH, encoding="utf-8") as _f:
    CFG = json.load(_f)
AUTO = CFG["auto"]
ROOT = "/Game/Environment/Terrain/Editavel"
FN_DIR = f"{ROOT}/Functions"
BIOMAS = AUTO["biomas"]
CAMADAS = ["Base"] + BIOMAS + ["Estrada", "Trilha", "Rocha"]
TEX_DIR = f"{ROOT}/Textures"
# padrão da camada Base: cinza médio (sRGB 128) e ORM fosco (AO 1, rugosidade ~0,92, metálico 0)
BASE_TEX = {"T_Umbra_Base_Cor": ((128, 128, 128), True), "T_Umbra_Base_ORM": ((255, 235, 0), False)}


def log(msg):
    print("[editavel] " + msg)


class Graph:
    def __init__(self, owner, is_function):
        self.owner = owner
        self.fn = is_function

    def node(self, cls, x, y, **props):
        e = (MEL.create_material_expression_in_function(self.owner, cls, x, y) if self.fn
             else MEL.create_material_expression(self.owner, cls, x, y))
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def link(self, a, a_out, b, b_in):
        if not MEL.connect_material_expressions(a, a_out, b, b_in):
            raise RuntimeError(f"falha ao ligar {a.get_class().get_name()}[{a_out}] -> {b.get_class().get_name()}"
                               f"[{b_in}]; entradas: {list(MEL.get_material_expression_input_names(b))}")

    def op(self, cls, a, b, x, y, a_out="", b_out=""):
        e = self.node(cls, x, y)
        self.link(a, a_out, e, "A")
        self.link(b, b_out, e, "B")
        return e

    def mask(self, src, ch, x, y, out=""):
        e = self.node(unreal.MaterialExpressionComponentMask, x, y, r="r" in ch, g="g" in ch, b="b" in ch, a="a" in ch)
        self.link(src, out, e, "")
        return e


def tex_paths(set_name):
    e = CFG["ue_imports"][set_name]
    return e["color"], e["normal"], e["mask"]


def load_set(set_name):
    return [unreal.load_asset(p) for p in tex_paths(set_name)]


PREVIEW = None


def preview_set():
    global PREVIEW
    if PREVIEW is None:
        PREVIEW = load_set("MS Wild Grass 1")
    return PREVIEW


def recreate_function(name):
    full = f"{FN_DIR}/{name}"
    if EAL.does_asset_exist(full):
        old = unreal.load_asset(full)
        unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).close_all_editors_for_asset(old)
        old = None
        unreal.SystemLibrary.collect_garbage()
        if not EAL.delete_asset(full):
            f = unreal.load_asset(full)
            MEL.delete_all_material_expressions_in_function(f)
            prefix = f.get_path_name() + "."
            for e in [e for e in unreal.ObjectIterator(unreal.MaterialExpression) if e.get_path_name().startswith(prefix)]:
                MEL.delete_material_expression_in_function(f, e)
            return f
    return TOOLS.create_asset(name, FN_DIR, unreal.MaterialFunction, unreal.MaterialFunctionFactoryNew())


def fn_input(g, name, itype, x, y, prio, preview=None, stype=None):
    e = g.node(unreal.MaterialExpressionFunctionInput, x, y, input_name=name, input_type=itype, sort_priority=prio)
    if preview is None:
        return e
    if isinstance(preview, unreal.Texture):
        p = g.node(unreal.MaterialExpressionTextureObject, x - 260, y, texture=preview, sampler_type=stype)
    elif len(preview) == 1:
        p = g.node(unreal.MaterialExpressionConstant, x - 260, y, r=float(preview[0]))
    else:
        p = g.node(unreal.MaterialExpressionConstant3Vector, x - 260, y,
                   constant=unreal.LinearColor(*(float(c) for c in preview[:3]), 0.0))
    g.link(p, "", e, "Preview")
    return e


def sample(g, tex_in, uv, stype, x, y):
    s = g.node(unreal.MaterialExpressionTextureSample, x, y, sampler_type=stype, sampler_source=SHARED)
    g.link(tex_in, "", s, "Tex")
    g.link(uv, "", s, "UVs")
    return s


def make_attrs(g, x, y, color, normal, orm):
    ao = g.mask(orm, "r", x - 200, y + 150)
    rough = g.mask(orm, "g", x - 200, y + 250)
    ma = g.node(unreal.MaterialExpressionMakeMaterialAttributes, x, y)
    g.link(color, "", ma, "BaseColor")
    g.link(normal, "", ma, "Normal")
    g.link(rough, "", ma, "Roughness")
    g.link(ao, "", ma, "AmbientOcclusion")
    return ma


# ---------------------------------------------------------------- functions

def build_camada():
    f = recreate_function("MF_Umbra_Camada")
    f.set_editor_property("description", "Textura de chão do terreno: Cor, Normal e ORM (R oclusão, G rugosidade) "
                          "direto do Fab/Megascans. Longe/DistanciaCm: a partir dessa distância mistura a mesma "
                          "textura numa escala maior, o que disfarça a repetição.")
    g = Graph(f, True)
    pc, pn, po = preview_set()
    cor = fn_input(g, "Cor", FIT.FUNCTION_INPUT_TEXTURE2D, -1400, -300, 0, pc, S.SAMPLERTYPE_COLOR)
    nor = fn_input(g, "Normal", FIT.FUNCTION_INPUT_TEXTURE2D, -1400, -100, 1, pn, S.SAMPLERTYPE_NORMAL)
    orm = fn_input(g, "ORM", FIT.FUNCTION_INPUT_TEXTURE2D, -1400, 100, 2, po, S.SAMPLERTYPE_MASKS)
    esc = fn_input(g, "EscalaCm", FIT.FUNCTION_INPUT_SCALAR, -1400, 300, 3, [300.0])
    tint = fn_input(g, "CorMult", FIT.FUNCTION_INPUT_VECTOR3, -1400, 400, 4, [1.0, 1.0, 1.0])
    longe = fn_input(g, "Longe", FIT.FUNCTION_INPUT_SCALAR, -1400, 500, 5, [4.0])
    dist = fn_input(g, "DistanciaCm", FIT.FUNCTION_INPUT_SCALAR, -1400, 600, 6, [3000.0])
    wp = g.node(unreal.MaterialExpressionWorldPosition, -1200, 300)
    xy = g.mask(wp, "rg", -1050, 300)
    uv1 = g.op(unreal.MaterialExpressionDivide, xy, esc, -900, 300)
    uv2 = g.op(unreal.MaterialExpressionDivide, uv1, longe, -900, 420)
    depth = g.node(unreal.MaterialExpressionPixelDepth, -1200, 650)
    dsub = g.op(unreal.MaterialExpressionSubtract, depth, dist, -1050, 650)
    ddiv = g.op(unreal.MaterialExpressionDivide, dsub, dist, -900, 650)
    a = g.node(unreal.MaterialExpressionSaturate, -750, 650)
    g.link(ddiv, "", a, "")
    out = []
    for i, (tin, st) in enumerate(((cor, S.SAMPLERTYPE_COLOR), (nor, S.SAMPLERTYPE_NORMAL), (orm, S.SAMPLERTYPE_MASKS))):
        s1 = sample(g, tin, uv1, st, -600, -300 + i * 300)
        s2 = sample(g, tin, uv2, st, -600, -150 + i * 300)
        lp = g.node(unreal.MaterialExpressionLinearInterpolate, -350, -250 + i * 300)
        g.link(s1, "RGB", lp, "A")
        g.link(s2, "RGB", lp, "B")
        g.link(a, "", lp, "Alpha")
        out.append(lp)
    col = g.op(unreal.MaterialExpressionMultiply, out[0], tint, -200, -250)
    ma = make_attrs(g, 100, 0, col, out[1], out[2])
    o = g.node(unreal.MaterialExpressionFunctionOutput, 350, 0, output_name="Resultado")
    g.link(ma, "", o, "")
    MEL.update_material_function(f)
    EAL.save_loaded_asset(f)
    return f


def build_rocha():
    f = recreate_function("MF_Umbra_Rocha")
    f.set_editor_property("description", "Rocha do terreno projetada pelos 3 eixos (não estica em paredão). "
                          "Contraste: quanto maior, mais seca a troca entre as projeções.")
    g = Graph(f, True)
    pc, pn, po = preview_set()
    cor = fn_input(g, "Cor", FIT.FUNCTION_INPUT_TEXTURE2D, -1600, -300, 0, pc, S.SAMPLERTYPE_COLOR)
    nor = fn_input(g, "Normal", FIT.FUNCTION_INPUT_TEXTURE2D, -1600, -100, 1, pn, S.SAMPLERTYPE_NORMAL)
    orm = fn_input(g, "ORM", FIT.FUNCTION_INPUT_TEXTURE2D, -1600, 100, 2, po, S.SAMPLERTYPE_MASKS)
    esc = fn_input(g, "EscalaCm", FIT.FUNCTION_INPUT_SCALAR, -1600, 300, 3, [800.0])
    tint = fn_input(g, "CorMult", FIT.FUNCTION_INPUT_VECTOR3, -1600, 400, 4, [1.0, 1.0, 1.0])
    con = fn_input(g, "Contraste", FIT.FUNCTION_INPUT_SCALAR, -1600, 500, 5, [4.0])
    wp = g.node(unreal.MaterialExpressionWorldPosition, -1400, 650)
    vn = g.node(unreal.MaterialExpressionVertexNormalWS, -1400, 800)
    ab = g.node(unreal.MaterialExpressionAbs, -1250, 800)
    g.link(vn, "", ab, "")
    pw = g.node(unreal.MaterialExpressionPower, -1100, 800)
    g.link(ab, "", pw, "Base")
    g.link(con, "", pw, "Exp")
    one3 = g.node(unreal.MaterialExpressionConstant3Vector, -1100, 900, constant=unreal.LinearColor(1, 1, 1, 0))
    sm = g.node(unreal.MaterialExpressionDotProduct, -950, 900)
    g.link(pw, "", sm, "A")
    g.link(one3, "", sm, "B")
    wn = g.op(unreal.MaterialExpressionDivide, pw, sm, -800, 800)
    ws = [g.mask(wn, c, -650, 700 + i * 100) for i, c in enumerate("rgb")]
    planes = [g.op(unreal.MaterialExpressionDivide, g.mask(wp, ch, -1250, 500 + i * 60), esc, -1100, 500 + i * 60)
              for i, ch in enumerate(("gb", "rb", "rg"))]
    out = []
    for i, (tin, st) in enumerate(((cor, S.SAMPLERTYPE_COLOR), (nor, S.SAMPLERTYPE_NORMAL), (orm, S.SAMPLERTYPE_MASKS))):
        acc = None
        for p in range(3):
            s = sample(g, tin, planes[p], st, -500, -400 + i * 450 + p * 140)
            w = g.op(unreal.MaterialExpressionMultiply, s, ws[p], -300, -400 + i * 450 + p * 140, a_out="RGB")
            acc = w if acc is None else g.op(unreal.MaterialExpressionAdd, acc, w, -150, -400 + i * 450 + p * 140)
        out.append(acc)
    col = g.op(unreal.MaterialExpressionMultiply, out[0], tint, 0, -400)
    ma = make_attrs(g, 300, 0, col, out[1], out[2])
    o = g.node(unreal.MaterialExpressionFunctionOutput, 550, 0, output_name="Resultado")
    g.link(ma, "", o, "")
    MEL.update_material_function(f)
    EAL.save_loaded_asset(f)
    return f


def build_bioma():
    f = recreate_function("MF_Umbra_Bioma")
    f.set_editor_property("description", "Bioma: Base -> Encosta -> Rocha pelo ângulo do chão (graus). "
                          "RuidoGraus deixa a borda da rocha irregular em vez de seguir a curva de nível.")
    g = Graph(f, True)
    MA = FIT.FUNCTION_INPUT_MATERIAL_ATTRIBUTES
    base = fn_input(g, "Base", MA, -1200, -300, 0)
    enc = fn_input(g, "Encosta", MA, -1200, -150, 1)
    roc = fn_input(g, "Rocha", MA, -1200, 0, 2)
    e0 = fn_input(g, "EncostaInicioGraus", FIT.FUNCTION_INPUT_SCALAR, -1200, 150, 3, [22.0])
    e1 = fn_input(g, "EncostaFimGraus", FIT.FUNCTION_INPUT_SCALAR, -1200, 250, 4, [34.0])
    r0 = fn_input(g, "RochaInicioGraus", FIT.FUNCTION_INPUT_SCALAR, -1200, 350, 5, [40.0])
    r1 = fn_input(g, "RochaFimGraus", FIT.FUNCTION_INPUT_SCALAR, -1200, 450, 6, [48.0])
    nz = fn_input(g, "Ruido", FIT.FUNCTION_INPUT_TEXTURE2D, -1200, 550, 7,
                  unreal.load_asset(f"{CFG['ue_root']}/Textures/_Shared/T_Umbra_TerrainNoise"), S.SAMPLERTYPE_MASKS)
    ng = fn_input(g, "RuidoGraus", FIT.FUNCTION_INPUT_SCALAR, -1200, 650, 8, [6.0])
    ne = fn_input(g, "RuidoEscalaCm", FIT.FUNCTION_INPUT_SCALAR, -1200, 750, 9, [1500.0])
    vn = g.node(unreal.MaterialExpressionVertexNormalWS, -1000, 200)
    z = g.mask(vn, "b", -850, 200)
    ac = g.node(unreal.MaterialExpressionArccosine, -700, 200)
    g.link(z, "", ac, "")
    deg = g.node(unreal.MaterialExpressionMultiply, -550, 200, const_b=57.2958)
    g.link(ac, "", deg, "A")
    wp = g.node(unreal.MaterialExpressionWorldPosition, -1000, 700)
    uv = g.op(unreal.MaterialExpressionDivide, g.mask(wp, "rg", -850, 700), ne, -700, 700)
    ns = sample(g, nz, uv, S.SAMPLERTYPE_MASKS, -550, 600)
    nb = g.mask(ns, "b", -350, 600, out="RGB")
    nc = g.node(unreal.MaterialExpressionSubtract, -200, 600, const_b=0.5)
    g.link(nb, "", nc, "A")
    jit = g.op(unreal.MaterialExpressionMultiply, nc, ng, -50, 600)
    deg2 = g.op(unreal.MaterialExpressionAdd, deg, jit, 100, 300)
    aE = g.node(unreal.MaterialExpressionSmoothStep, 300, 150)
    g.link(e0, "", aE, "Min")
    g.link(e1, "", aE, "Max")
    g.link(deg2, "", aE, "Value")
    aR = g.node(unreal.MaterialExpressionSmoothStep, 300, 400)
    g.link(r0, "", aR, "Min")
    g.link(r1, "", aR, "Max")
    g.link(deg2, "", aR, "Value")
    b1 = g.node(unreal.MaterialExpressionBlendMaterialAttributes, 550, -150)
    g.link(base, "", b1, "A")
    g.link(enc, "", b1, "B")
    g.link(aE, "", b1, "Alpha")
    b2 = g.node(unreal.MaterialExpressionBlendMaterialAttributes, 800, -50)
    g.link(b1, "", b2, "A")
    g.link(roc, "", b2, "B")
    g.link(aR, "", b2, "Alpha")
    o = g.node(unreal.MaterialExpressionFunctionOutput, 1050, -50, output_name="Resultado")
    g.link(b2, "", o, "")
    MEL.update_material_function(f)
    EAL.save_loaded_asset(f)
    return f


# ---------------------------------------------------------------- master + MI

def fresh_material(name):
    full = f"{ROOT}/{name}"
    m = unreal.load_asset(full) if EAL.does_asset_exist(full) else \
        TOOLS.create_asset(name, ROOT, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    # os canais são ligados um a um (BreakMaterialAttributes); com "Use Material Attributes" marcado a saída só
    # lê a entrada única de atributos e o terreno fica preto. Asset reaproveitado pode vir com ela marcada.
    m.set_editor_property("use_material_attributes", False)
    prefix = m.get_path_name() + ":"
    for e in [e for e in unreal.ObjectIterator(unreal.MaterialExpression) if e.get_path_name().startswith(prefix)]:
        MEL.delete_material_expression(m, e)
    return m


def build_master(fns):
    camada, rocha, bioma = fns
    m = fresh_material("M_Umbra_LandscapeEditavel")
    g = Graph(m, False)
    y_row = [0]

    def texp(name, tex, stype, group, x, y):
        return g.node(unreal.MaterialExpressionTextureObjectParameter, x, y, parameter_name=name, texture=tex,
                      sampler_type=stype, group=group)

    def scal(name, v, group, x, y, desc=""):
        return g.node(unreal.MaterialExpressionScalarParameter, x, y, parameter_name=name, default_value=float(v),
                      group=group, desc=desc)

    def vec(name, v, group, x, y):
        return g.node(unreal.MaterialExpressionVectorParameter, x, y, parameter_name=name,
                      default_value=unreal.LinearColor(float(v[0]), float(v[1]), float(v[2]), 1.0), group=group)

    def call(fn, pins, x, y):
        c = g.node(unreal.MaterialExpressionMaterialFunctionCall, x, y)
        c.set_editor_property("material_function", fn)
        for k, v in pins.items():
            g.link(v, "", c, k)
        return c

    G = "00 Geral"
    longe = scal("Geral Longe (escala x)", 4.0, G, -4000, -600, "Repetição maior à distância (disfarça o ladrilho)")
    dist = scal("Geral Distancia cm", 3000.0, G, -4000, -500, "A partir daqui mistura a escala maior")
    rcon = scal("Geral Rocha Contraste", 4.0, G, -4000, -400, "Troca entre as projeções da rocha")
    rng = scal("Geral Rocha Borda Irregular graus", 6.0, G, -4000, -300)
    rne = scal("Geral Rocha Borda Escala cm", 1500.0, G, -4000, -200)
    ruido = texp("Geral Ruido", unreal.load_asset(f"{CFG['ue_root']}/Textures/_Shared/T_Umbra_TerrainNoise"),
                 S.SAMPLERTYPE_MASKS, G, -4000, -100)

    def layer_set(prefix, set_name, tile, tint, group, x, y, rock=False, tex=None):
        c, n, o = tex or load_set(set_name)
        tc = texp(f"{prefix} Cor", c, S.SAMPLERTYPE_COLOR, group, x, y)
        tn = texp(f"{prefix} Normal", n, S.SAMPLERTYPE_NORMAL, group, x, y + 110)
        to = texp(f"{prefix} ORM", o, S.SAMPLERTYPE_MASKS, group, x, y + 220)
        es = scal(f"{prefix} Escala cm", tile, group, x, y + 330)
        ti = vec(f"{prefix} Cor Mult", tint, group, x, y + 420)
        if rock:
            return call(rocha, {"Cor": tc, "Normal": tn, "ORM": to, "EscalaCm": es, "CorMult": ti, "Contraste": rcon},
                        x + 400, y + 150)
        return call(camada, {"Cor": tc, "Normal": tn, "ORM": to, "EscalaCm": es, "CorMult": ti, "Longe": longe,
                             "DistanciaCm": dist}, x + 400, y + 150)

    layer_out = {"Base": layer_set("Base", None, 400.0, [1, 1, 1], "19 Base", -3400, -1200, tex=base_textures())}
    for bi, b in enumerate(BIOMAS):
        p = AUTO["paleta"][b]
        grp = f"{bi + 1:02d} {b}"
        y = bi * 1700
        tb = p.get("tint_base", [1, 1, 1])
        base = layer_set(f"{b} Base", p["base"][0], p["base"][1], tb, grp, -3400, y)
        enc = layer_set(f"{b} Encosta", p["sec"][0], p["sec"][1], tb, grp, -3400, y + 560)
        roc = layer_set(f"{b} Rocha", p["paredao"][0], p["paredao"][1], p.get("tint_paredao", [1, 1, 1]), grp,
                        -3400, y + 1120, rock=True)
        sg, pg = p["sec_graus"], p["paredao_graus"]
        layer_out[b] = call(bioma, {
            "Base": base, "Encosta": enc, "Rocha": roc,
            "EncostaInicioGraus": scal(f"{b} Encosta Inicio graus", sg[0], grp, -2600, y),
            "EncostaFimGraus": scal(f"{b} Encosta Fim graus", sg[1], grp, -2600, y + 100),
            "RochaInicioGraus": scal(f"{b} Rocha Inicio graus", pg[0], grp, -2600, y + 200),
            "RochaFimGraus": scal(f"{b} Rocha Fim graus", pg[1], grp, -2600, y + 300),
            "Ruido": ruido, "RuidoGraus": rng, "RuidoEscalaCm": rne}, -2200, y + 400)
    yb = len(BIOMAS) * 1700
    pl = AUTO["paleta"]["Planicies"]
    layer_out["Estrada"] = layer_set("Estrada", pl["estrada"], pl.get("estrada_tile_cm", 400), [1, 1, 1],
                                     "20 Estrada", -3400, yb)
    layer_out["Trilha"] = layer_set("Trilha", pl.get("trilha", pl["estrada"]), pl.get("estrada_tile_cm", 400),
                                    [1, 1, 1], "21 Trilha", -3400, yb + 560)
    layer_out["Rocha"] = layer_set("Rocha Pintada", pl["paredao"][0], pl["paredao"][1], [1, 1, 1], "22 Rocha Pintada",
                                   -3400, yb + 1120, rock=True)
    lb = g.node(unreal.MaterialExpressionLandscapeLayerBlend, -1500, 0)
    ins = []
    for i, name in enumerate(CAMADAS):
        li = unreal.LayerBlendInput()
        li.set_editor_property("layer_name", name)
        li.set_editor_property("blend_type", unreal.LandscapeLayerBlendType.LB_WEIGHT_BLEND)
        li.set_editor_property("preview_weight", 1.0 if i == 0 else 0.0)
        ins.append(li)
    lb.set_editor_property("layers", ins)
    for name in CAMADAS:
        g.link(layer_out[name], "", lb, f"Layer {name}")
    final = costa_mar(g, lb, layer_set, scal, ruido, yb + 1800)
    # o Python não expõe a saída MaterialAttributes: quebra e liga cada canal
    br = g.node(unreal.MaterialExpressionBreakMaterialAttributes, -1200, 0)
    g.link(final, "", br, "Attr")
    MP = unreal.MaterialProperty
    for pin, prop in (("BaseColor", MP.MP_BASE_COLOR), ("Normal", MP.MP_NORMAL), ("Roughness", MP.MP_ROUGHNESS),
                      ("AmbientOcclusion", MP.MP_AMBIENT_OCCLUSION)):
        if not MEL.connect_material_property(br, pin, prop):
            raise RuntimeError(f"falha ao ligar {pin}")
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m)
    full = f"{ROOT}/MI_Umbra_LandscapeEditavel"
    mi = unreal.load_asset(full) if EAL.does_asset_exist(full) else TOOLS.create_asset(
        "MI_Umbra_LandscapeEditavel", ROOT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property("parent", m)
    MEL.update_material_instance(mi)
    EAL.save_loaded_asset(mi)
    log(f"M_Umbra_LandscapeEditavel + MI ({len(CAMADAS)} camadas: {', '.join(CAMADAS)})")


def costa_mar(g, lb, layer_set, scal, ruido, y0):
    """Areia na beira d'água e fundo do mar, por cima da pintura (grupo "23 Costa e Mar" da MI).
    Só age onde a pintura é Base/Planicies: o que o usuário pintar com outra camada prevalece.
    Intensidade 0 desliga cada parte."""
    G = "23 Costa e Mar"
    pl = AUTO["paleta"]
    praia_set = pl["Costa"].get("praia", "MS Rippled Sand 2")
    praia = layer_set("Praia", praia_set, 400.0, [1, 1, 1], G, -3400, y0)
    fundo = layer_set("Fundo do Mar", "MS Rippled Sand 1", 500.0, [0.55, 0.62, 0.58], G, -3400, y0 + 560)
    x = -2600
    nivel = scal("Mar Nivel cm", -19173.0, G, x, y0, "Altura da água do mar (mundo)")
    alt = scal("Praia Altura cm", 300.0, G, x, y0 + 80, "Até quantos cm acima da água vai a areia")
    suave = scal("Praia Suave cm", 150.0, G, x, y0 + 160, "Transição areia -> pintura")
    irreg = scal("Praia Borda Irregular cm", 120.0, G, x, y0 + 240, "Quanto a borda da areia ondula")
    dmax = scal("Praia Declive Max graus", 20.0, G, x, y0 + 320, "Acima disso não tem areia (encosta/rocha)")
    pint = scal("Praia Intensidade", 1.0, G, x, y0 + 400, "0 desliga a areia")
    finicio = scal("Fundo Inicio cm", 50.0, G, x, y0 + 480, "Quantos cm abaixo da água começa o fundo")
    fsuave = scal("Fundo Suave cm", 250.0, G, x, y0 + 560, "Transição areia molhada -> fundo")
    fint = scal("Fundo Intensidade", 1.0, G, x, y0 + 640, "0 desliga o fundo do mar")
    escr = scal("Praia Borda Escala cm", 2500.0, G, x, y0 + 720)
    x = -2200
    wp = g.node(unreal.MaterialExpressionWorldPosition, x, y0)
    z = g.mask(wp, "b", x + 150, y0)
    hrel = g.op(unreal.MaterialExpressionSubtract, z, nivel, x + 300, y0)
    # ruído na borda (mesma textura do terreno)
    uv = g.op(unreal.MaterialExpressionDivide, g.mask(wp, "rg", x + 150, y0 + 120), escr, x + 300, y0 + 120)
    ns = g.node(unreal.MaterialExpressionTextureSample, x + 450, y0 + 120, sampler_type=S.SAMPLERTYPE_MASKS,
                sampler_source=SHARED)
    g.link(ruido, "", ns, "Tex")
    g.link(uv, "", ns, "UVs")
    nc = g.node(unreal.MaterialExpressionSubtract, x + 650, y0 + 120, const_b=0.5)
    g.link(ns, "B", nc, "A")
    jit = g.op(unreal.MaterialExpressionMultiply, nc, irreg, x + 800, y0 + 120)
    hj = g.op(unreal.MaterialExpressionAdd, hrel, jit, x + 950, y0)
    # areia: 1 abaixo de Altura, some até Altura+Suave
    a1 = g.op(unreal.MaterialExpressionAdd, alt, suave, x + 950, y0 + 240)
    sp = g.node(unreal.MaterialExpressionSmoothStep, x + 1100, y0)
    g.link(alt, "", sp, "Min")
    g.link(a1, "", sp, "Max")
    g.link(hj, "", sp, "Value")
    praia_m = g.node(unreal.MaterialExpressionOneMinus, x + 1250, y0)
    g.link(sp, "", praia_m, "")
    # só em chão pouco inclinado
    vn = g.node(unreal.MaterialExpressionVertexNormalWS, x, y0 + 360)
    ac = g.node(unreal.MaterialExpressionArccosine, x + 300, y0 + 360)
    g.link(g.mask(vn, "b", x + 150, y0 + 360), "", ac, "")
    deg = g.node(unreal.MaterialExpressionMultiply, x + 450, y0 + 360, const_b=57.2958)
    g.link(ac, "", deg, "A")
    d1 = g.node(unreal.MaterialExpressionAdd, x + 450, y0 + 460, const_b=8.0)
    g.link(dmax, "", d1, "A")
    sd = g.node(unreal.MaterialExpressionSmoothStep, x + 650, y0 + 360)
    g.link(dmax, "", sd, "Min")
    g.link(d1, "", sd, "Max")
    g.link(deg, "", sd, "Value")
    plano = g.node(unreal.MaterialExpressionOneMinus, x + 800, y0 + 360)
    g.link(sd, "", plano, "")
    # prioridade da pintura: só onde está Base/Planicies
    sb = g.node(unreal.MaterialExpressionLandscapeLayerSample, x, y0 + 560, parameter_name="Base")
    spl = g.node(unreal.MaterialExpressionLandscapeLayerSample, x, y0 + 640, parameter_name="Planicies")
    livre = g.node(unreal.MaterialExpressionSaturate, x + 300, y0 + 600)
    g.link(g.op(unreal.MaterialExpressionAdd, sb, spl, x + 150, y0 + 600), "", livre, "")
    ap = g.op(unreal.MaterialExpressionMultiply,
              g.op(unreal.MaterialExpressionMultiply, praia_m, plano, x + 1400, y0 + 100),
              g.op(unreal.MaterialExpressionMultiply, livre, pint, x + 1250, y0 + 600), x + 1550, y0 + 200)
    # fundo: 1 a partir de Inicio+Suave abaixo da água
    neg0 = g.node(unreal.MaterialExpressionMultiply, x + 950, y0 + 800, const_b=-1.0)
    g.link(finicio, "", neg0, "A")
    neg1 = g.op(unreal.MaterialExpressionSubtract, neg0, fsuave, x + 1100, y0 + 800)
    sf = g.node(unreal.MaterialExpressionSmoothStep, x + 1250, y0 + 760)
    g.link(neg1, "", sf, "Min")
    g.link(neg0, "", sf, "Max")
    g.link(hj, "", sf, "Value")
    fundo_m = g.node(unreal.MaterialExpressionOneMinus, x + 1400, y0 + 760)
    g.link(sf, "", fundo_m, "")
    af = g.op(unreal.MaterialExpressionMultiply, fundo_m,
              g.op(unreal.MaterialExpressionMultiply, livre, fint, x + 1400, y0 + 880), x + 1550, y0 + 800)
    b1 = g.node(unreal.MaterialExpressionBlendMaterialAttributes, -1700, 300)
    g.link(lb, "", b1, "A")
    g.link(praia, "", b1, "B")
    g.link(ap, "", b1, "Alpha")
    b2 = g.node(unreal.MaterialExpressionBlendMaterialAttributes, -1450, 300)
    g.link(b1, "", b2, "A")
    g.link(fundo, "", b2, "B")
    g.link(af, "", b2, "Alpha")
    return b2


def _png_rgb(path, rgb, size=64):
    """PNG liso de cor única (só stdlib: o Python do UE não traz PIL)."""
    import struct
    import zlib
    row = b"\x00" + bytes(rgb) * size
    raw = zlib.compress(row * size, 9)

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 2, 0, 0, 0))
                + chunk(b"IDAT", raw) + chunk(b"IEND", b""))


def base_textures():
    """Cor/Normal/ORM padrão da camada Base (cria as 2 texturas na 1ª vez; Normal = FlatNormal do engine)."""
    import os
    import tempfile
    out = []
    for name, (rgb, srgb) in BASE_TEX.items():
        full = f"{TEX_DIR}/{name}"
        if not EAL.does_asset_exist(full):
            src = os.path.join(tempfile.gettempdir(), f"{name}.png")
            _png_rgb(src, rgb)
            task = unreal.AssetImportTask()
            for k, v in (("filename", src), ("destination_path", TEX_DIR), ("destination_name", name),
                         ("automated", True), ("replace_existing", True), ("save", False)):
                task.set_editor_property(k, v)
            TOOLS.import_asset_tasks([task])
            t = unreal.load_asset(full)
            t.set_editor_property("srgb", srgb)
            t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT if srgb
                                  else unreal.TextureCompressionSettings.TC_MASKS)
            EAL.save_loaded_asset(t)
        out.append(unreal.load_asset(full))
    return out[0], unreal.load_asset("/Engine/EngineMaterials/FlatNormal"), out[1]


def landscape_actor():
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    return [a for a in sub.get_all_level_actors() if isinstance(a, unreal.Landscape)][0]


def apply_material():
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    land = [a for a in sub.get_all_level_actors() if isinstance(a, unreal.Landscape)][0]
    mi = unreal.load_asset(f"{ROOT}/MI_Umbra_LandscapeEditavel")
    old = land.get_editor_property("landscape_material")
    land.set_editor_property("landscape_material", mi)
    # o material editável não usa o RVT: tira o landscape do RVT (não desenha páginas à toa)
    land.set_editor_property("runtime_virtual_textures", [])
    log(f"landscape: {old.get_name() if old else None} -> {mi.get_name()} (salve o level depois de conferir)")


def main():
    if "funcoes" in STEPS or "material" in STEPS:
        names = ("MF_Umbra_Camada", "MF_Umbra_Rocha", "MF_Umbra_Bioma")
        if "funcoes" in STEPS:
            fns = (build_camada(), build_rocha(), build_bioma())
            log("functions montadas")
        else:
            fns = tuple(unreal.load_asset(f"{FN_DIR}/{n}") for n in names)
        if "material" in STEPS:
            # não recompilar o material que está no landscape com o grafo pela metade (derruba o editor na iGPU):
            # solta o landscape, remonta e religa no fim
            land = landscape_actor()
            em_uso = land.get_editor_property("landscape_material")
            if em_uso is not None:
                land.set_editor_property("landscape_material", None)
            build_master(fns)
            if em_uso is not None:
                land.set_editor_property("landscape_material", em_uso)
                log(f"landscape religado em {em_uso.get_name()} (salve o level)")
    if "aplicar" in STEPS:
        apply_material()


main()
