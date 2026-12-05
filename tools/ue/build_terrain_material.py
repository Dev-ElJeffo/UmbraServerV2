# build_terrain_material.py — gera o material de landscape por biomas no UE 5.6 (via MCP execute_python).
#
# Lê tools/ue/terrain_biomes.json e cria/atualiza:
#   <ue_root>/Textures/<Set>/T_<Set>_{BH,N,ARM}       (import das texturas empacotadas)
#   <ue_root>/Functions/MF_Umbra_TerrainLayer         (camada pintável: projeção XY + tiling por distância)
#   <ue_root>/Functions/MF_Umbra_TerrainRock          (rocha: projeção triplanar para encostas)
#   <ue_root>/Materials/M_Umbra_Landscape             (LandscapeLayerBlend com height blend + rocha automática por bioma)
#   <ue_root>/Materials/MI_Umbra_Landscape_Mundo
#   (LayerInfo: criados no painel Paint do Landscape; o script só lista os que faltam)
#
# Uso (MCP execute_python, código inline):
#   UMBRA_TERRAIN_ARGS = {"reimport": False}   # "functions": False = só o master; "layer" = master + MF de camada
#   exec(open(r"D:/UmbraServerV2/tools/ue/build_terrain_material.py", encoding="utf-8").read())
#
# É idempotente: os assets são reaproveitados e o grafo é refeito do zero (as referências do landscape continuam válidas).
import json
import os

import unreal

CONFIG_PATH = r"D:/UmbraServerV2/tools/ue/terrain_biomes.json"
ARGS = globals().get("UMBRA_TERRAIN_ARGS", {}) or {}
REIMPORT = bool(ARGS.get("reimport", False))

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
ROLES = ["Base", "Sec", "Solo", "Detalhe"]  # papéis padrão; um bioma pode ter outros (as chaves de "layers" valem)
LOG = []


def log(msg):
    LOG.append(msg)
    print("[terrain] " + msg)


with open(CONFIG_PATH, encoding="utf-8") as _f:
    CFG = json.load(_f)
DEF = CFG["defaults"]
UE_ROOT = CFG["ue_root"]
# Só os biomas com "enabled": true (padrão) entram no material; os outros ficam no JSON para ligar depois.
BIOMES = [b for b in CFG["biomes"] if b.get("enabled", True)]


def set_id(set_name):
    cat, num = set_name.rsplit(" ", 1)
    return cat.replace(" ", "_") + "_" + num


def layer_cfg(v, default_tile):
    if isinstance(v, dict):
        return v["set"], float(v.get("tile_cm", default_tile))
    return v, float(default_tile)


# ---------------------------------------------------------------- texturas

def import_texture(src, dest_dir, name, kind):
    asset_path = f"{dest_dir}/{name}"
    if not REIMPORT and EAL.does_asset_exist(asset_path):
        return unreal.load_asset(asset_path)
    task = unreal.AssetImportTask()
    task.filename = src
    task.destination_path = dest_dir
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = False
    TOOLS.import_asset_tasks([task])
    tex = unreal.load_asset(asset_path)
    if tex is None:
        raise RuntimeError(f"falha ao importar {src}")
    if kind == "BH":
        tex.set_editor_property("srgb", True)
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
    elif kind == "N":
        tex.set_editor_property("srgb", False)
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property("flip_green_channel", False)
    else:
        tex.set_editor_property("srgb", False)
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD)
    EAL.save_loaded_asset(tex)
    return tex


def import_set(set_name):
    sid = set_id(set_name)
    src_dir = os.path.join(CFG["packed_root"], sid)
    dest = f"{UE_ROOT}/Textures/{sid}"
    out = {}
    for kind in ("BH", "N", "ARM"):
        src = os.path.join(src_dir, f"T_{sid}_{kind}.png")
        if not os.path.isfile(src):
            raise RuntimeError(f"textura empacotada ausente: {src} (rode pack_terrain_layers.py)")
        out[kind] = import_texture(src, dest, f"T_{sid}_{kind}", kind)
    return out


def import_noise():
    src = os.path.join(CFG["packed_root"], "_shared", "T_Umbra_TerrainNoise.png")
    if not os.path.isfile(src):
        raise RuntimeError(f"ruído ausente: {src} (rode pack_terrain_layers.py)")
    return import_texture(src, f"{UE_ROOT}/Textures/_Shared", "T_Umbra_TerrainNoise", "ARM")


# ---------------------------------------------------------------- grafo

class Graph:
    """Cria expressões num Material ou MaterialFunction e liga pinos com checagem."""

    def __init__(self, owner, is_function):
        self.owner = owner
        self.is_function = is_function

    def node(self, cls, x, y, **props):
        if self.is_function:
            e = MEL.create_material_expression_in_function(self.owner, cls, x, y)
        else:
            e = MEL.create_material_expression(self.owner, cls, x, y)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def link(self, a, a_out, b, b_in):
        ok = MEL.connect_material_expressions(a, a_out, b, b_in)
        if not ok:
            names = MEL.get_material_expression_input_names(b)
            raise RuntimeError(
                f"falha ao ligar {a.get_class().get_name()}[{a_out}] -> {b.get_class().get_name()}[{b_in}]; entradas: {list(names)}")


def get_or_create(path, name, cls, factory):
    full = f"{path}/{name}"
    if EAL.does_asset_exist(full):
        return unreal.load_asset(full)
    return TOOLS.create_asset(name, path, cls, factory)


def deep_clear_function(f):
    """Remove toda expressão que mora dentro da function. No UE5 elas pertencem ao EditorOnlyData da
    function (não à function), por isso o filtro é pelo caminho do objeto."""
    MEL.delete_all_material_expressions_in_function(f)
    prefix = f.get_path_name() + "."
    for e in [e for e in unreal.ObjectIterator(unreal.MaterialExpression) if e.get_path_name().startswith(prefix)]:
        MEL.delete_material_expression_in_function(f, e)
    return MEL.get_num_material_expressions_in_function(f)


def recreate_function(path, name):
    """Function limpa para reconstruir. O delete_all_material_expressions_in_function da API deixa
    expressões para trás (FunctionInput duplicado → pinos repetidos na call do master → material não compila).
    Tenta apagar e recriar o asset; se algo ainda o referencia (aba aberta, variável Python de execução
    anterior), limpa expressão por expressão."""
    full = f"{path}/{name}"
    if EAL.does_asset_exist(full):
        old = unreal.load_asset(full)
        unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).close_all_editors_for_asset(old)
        old = None
        unreal.SystemLibrary.collect_garbage()
        if not EAL.delete_asset(full):
            f = unreal.load_asset(full)
            left = deep_clear_function(f)
            if left:
                raise RuntimeError(f"{name}: não apagou e ainda restam {left} expressões após limpar")
            log(f"{name}: reaproveitado (limpo nó a nó)")
            return f
    f = TOOLS.create_asset(name, path, unreal.MaterialFunction, unreal.MaterialFunctionFactoryNew())
    if f is None:
        raise RuntimeError(f"não consegui criar {full}")
    return f


def release_master_refs():
    """Esvazia o master (se existir) para soltar as referências às functions antes de recriá-las."""
    full = f"{UE_ROOT}/Materials/{CFG['material_name']}"
    if EAL.does_asset_exist(full):
        m = unreal.load_asset(full)
        MEL.delete_all_material_expressions(m)
        MEL.recompile_material(m)


def fn_input(g, name, itype, x, y, prio, preview=None):
    e = g.node(unreal.MaterialExpressionFunctionInput, x, y, input_name=name, input_type=itype, sort_priority=prio)
    # PreviewValue (FVector4f) não é gravável pelo binding Python: o preview vai por um nó ligado ao pino "Preview"
    # (só a janela da function usa; o master sempre liga todas as entradas).
    if preview is None:
        return e
    if isinstance(preview, unreal.Texture):
        S = unreal.MaterialSamplerType
        stype = S.SAMPLERTYPE_NORMAL if name == "N" else (S.SAMPLERTYPE_MASKS if name == "ARM" else S.SAMPLERTYPE_COLOR)
        p = g.node(unreal.MaterialExpressionTextureObject, x - 250, y, texture=preview, sampler_type=stype)
    elif len(preview) == 1:
        p = g.node(unreal.MaterialExpressionConstant, x - 250, y, r=float(preview[0]))
    else:
        p = g.node(unreal.MaterialExpressionConstant3Vector, x - 250, y,
                   constant=unreal.LinearColor(*(float(c) for c in preview[:3]), 0.0))
    g.link(p, "", e, "Preview")
    return e


def preview_set(sid):
    base = f"{UE_ROOT}/Textures/{sid}/T_{sid}"
    return {k: unreal.load_asset(f"{base}_{k}") for k in ("BH", "N", "ARM")}


def sample(g, tex_in, uv, stype, x, y):
    s = g.node(unreal.MaterialExpressionTextureSample, x, y,
               sampler_type=stype,
               sampler_source=unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    g.link(tex_in, "", s, "Tex")
    g.link(uv, "", s, "UVs")
    return s


def world_uv(g, tile, x, y, comps=("r", "g")):
    wp = g.node(unreal.MaterialExpressionWorldPosition, x, y)
    mask = g.node(unreal.MaterialExpressionComponentMask, x + 200, y,
                  r="r" in comps, g="g" in comps, b="b" in comps, a=False)
    g.link(wp, "", mask, "")
    div = g.node(unreal.MaterialExpressionDivide, x + 400, y)
    g.link(mask, "", div, "A")
    g.link(tile, "", div, "B")
    return div


HEX_HLSL = r"""
// Hex-tiling (Mikkelsen 2022, "Practical Real-Time Hex-Tiling"): grade triangular em UV,
// deslocamento aleatório por vértice, mistura das 3 amostras com pesos realçados.
float2 st = UV * 3.46410162;
float2 sk = float2(st.x - 0.57735027 * st.y, 1.15470054 * st.y);
float2 bs = floor(sk);
float3 t = float3(frac(sk), 0.0);
t.z = 1.0 - t.x - t.y;
float s = step(0.0, -t.z);
float s2 = 2.0 * s - 1.0;
float3 w = float3(-t.z * s2, s - t.y * s2, s - t.x * s2);
float2 v1 = bs + float2(s, s);
float2 v2 = bs + float2(s, 1.0 - s);
float2 v3 = bs + float2(1.0 - s, s);
float3 p1 = frac(v1.xyx * float3(0.1031, 0.1030, 0.0973)); p1 += dot(p1, p1.yzx + 33.33);
float3 p2 = frac(v2.xyx * float3(0.1031, 0.1030, 0.0973)); p2 += dot(p2, p2.yzx + 33.33);
float3 p3 = frac(v3.xyx * float3(0.1031, 0.1030, 0.0973)); p3 += dot(p3, p3.yzx + 33.33);
float2 o1 = frac((p1.xx + p1.yz) * p1.zy);
float2 o2 = frac((p2.xx + p2.yz) * p2.zy);
float2 o3 = frac((p3.xx + p3.yz) * p3.zy);
float2 dx = ddx(UV);
float2 dy = ddy(UV);
w = pow(max(w, 1e-4), Contrast);
w /= (w.x + w.y + w.z);
// Só lê a textura das células com peso relevante: com Contrast alto, na maior parte dos pixels
// uma célula domina e cai para 1 leitura (os ddx/ddy foram tirados fora dos branches).
w = w * step(0.02, w);
w /= (w.x + w.y + w.z);
float4 c = 0;
[branch] if (w.x > 0.0) c += w.x * Tex.SampleGrad(View.MaterialTextureBilinearWrapedSampler, UV + o1, dx, dy);
[branch] if (w.y > 0.0) c += w.y * Tex.SampleGrad(View.MaterialTextureBilinearWrapedSampler, UV + o2, dx, dy);
[branch] if (w.z > 0.0) c += w.z * Tex.SampleGrad(View.MaterialTextureBilinearWrapedSampler, UV + o3, dx, dy);
"""


def hex_sample(g, tex_in, uv, contrast, kind, x, y):
    """Custom node com hex-tiling. kind "color" → float4 (RGBA); "normal" → float3 desempacotado (BC5)."""
    T = unreal.CustomMaterialOutputType
    if kind == "normal":
        code = HEX_HLSL + "float2 xy = c.rg * 2.0 - 1.0;\nreturn float3(xy, sqrt(saturate(1.0 - dot(xy, xy))));\n"
        otype = T.CMOT_FLOAT3
    else:
        code = HEX_HLSL + "return c;\n"
        otype = T.CMOT_FLOAT4
    cn = g.node(unreal.MaterialExpressionCustom, x, y, code=code, output_type=otype,
                description=f"HexTile_{kind}")
    ins = []
    for n in ("Tex", "UV", "Contrast"):
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", n)
        ins.append(ci)
    cn.set_editor_property("inputs", ins)
    g.link(tex_in, "", cn, "Tex")
    g.link(uv, "", cn, "UV")
    g.link(contrast, "", cn, "Contrast")
    return cn


def build_layer_function():
    path = f"{UE_ROOT}/Functions"
    f = recreate_function(path, "MF_Umbra_TerrainLayer")
    f.set_editor_property("description", "Camada de terreno Umbra: BH (cor + altura no alfa), N, ARM (AO, roughness). Projeção XY em espaço de mundo; hex-tiling (stochastic, Mikkelsen) contra repetição, variação macro de brilho e contraste da altura para o height blend.")
    f.set_editor_property("expose_to_library", True)
    g = Graph(f, True)
    FI = unreal.FunctionInputType
    pv = preview_set("Grass_3")
    i_bh = fn_input(g, "BH", FI.FUNCTION_INPUT_TEXTURE2D, -2200, -400, 0, pv["BH"])
    i_n = fn_input(g, "N", FI.FUNCTION_INPUT_TEXTURE2D, -2200, 0, 1, pv["N"])
    i_arm = fn_input(g, "ARM", FI.FUNCTION_INPUT_TEXTURE2D, -2200, 300, 2, pv["ARM"])
    i_tile = fn_input(g, "TileCm", FI.FUNCTION_INPUT_SCALAR, -2200, 600, 3, (600,))
    i_tint = fn_input(g, "Tint", FI.FUNCTION_INPUT_VECTOR3, -2200, 900, 4, (1, 1, 1))
    i_rough = fn_input(g, "Roughness", FI.FUNCTION_INPUT_SCALAR, -2200, 1050, 5, (1,))
    i_hc = fn_input(g, "HeightContrast", FI.FUNCTION_INPUT_SCALAR, -2200, 1200, 6, (3,))
    i_macro = fn_input(g, "MacroTint", FI.FUNCTION_INPUT_SCALAR, -2200, 1350, 7, (0.5,))
    i_mstr = fn_input(g, "MacroStrength", FI.FUNCTION_INPUT_SCALAR, -2200, 1500, 8, (0.4,))
    i_hex = fn_input(g, "HexContrast", FI.FUNCTION_INPUT_SCALAR, -2200, 1650, 9, (5,))

    uv = world_uv(g, i_tile, -1900, 600)

    # Hex-tiling: três amostras com deslocamento aleatório por célula hexagonal → sem período visível.
    s_bh = hex_sample(g, i_bh, uv, i_hex, "color", -700, -600)
    s_n = hex_sample(g, i_n, uv, i_hex, "normal", -700, 100)
    S = unreal.MaterialSamplerType
    s_arm = sample(g, i_arm, uv, S.SAMPLERTYPE_MASKS, -400, 400)
    bh_rgb = g.node(unreal.MaterialExpressionComponentMask, -150, -650, r=True, g=True, b=True, a=False)
    g.link(s_bh, "", bh_rgb, "")
    bh_a = g.node(unreal.MaterialExpressionComponentMask, -150, -550, r=False, g=False, b=False, a=True)
    g.link(s_bh, "", bh_a, "")

    # Distância: 0 perto, 1 a partir de ~100 m (só suaviza a normal ao longe).
    depth = g.node(unreal.MaterialExpressionPixelDepth, -700, -800)
    sub = g.node(unreal.MaterialExpressionSubtract, -500, -800, const_b=2500.0)
    g.link(depth, "", sub, "A")
    div = g.node(unreal.MaterialExpressionDivide, -350, -800, const_b=7500.0)
    g.link(sub, "", div, "A")
    far_t = g.node(unreal.MaterialExpressionSaturate, -200, -800)
    g.link(div, "", far_t, "")

    tinted = g.node(unreal.MaterialExpressionMultiply, 200, -450)
    g.link(bh_rgb, "", tinted, "A")
    g.link(i_tint, "", tinted, "B")
    # Variação macro de brilho: 1 + (ruído − 0,5) · 2 · MacroStrength.
    m_sub = g.node(unreal.MaterialExpressionSubtract, -100, -1000, const_b=0.5)
    g.link(i_macro, "", m_sub, "A")
    m_mul = g.node(unreal.MaterialExpressionMultiply, 50, -1000)
    g.link(m_sub, "", m_mul, "A")
    g.link(i_mstr, "", m_mul, "B")
    m_x2 = g.node(unreal.MaterialExpressionMultiply, 200, -1000, const_b=2.0)
    g.link(m_mul, "", m_x2, "A")
    m_fac = g.node(unreal.MaterialExpressionAdd, 350, -1000, const_b=1.0)
    g.link(m_x2, "", m_fac, "A")
    macro_col = g.node(unreal.MaterialExpressionMultiply, 400, -450)
    g.link(tinted, "", macro_col, "A")
    g.link(m_fac, "", macro_col, "B")

    # Contraste da altura: o pack vem com altura entre ~0,3 e 0,7; sem isso o height blend fica borrado.
    h_sub = g.node(unreal.MaterialExpressionSubtract, 150, -200, const_b=0.5)
    g.link(bh_a, "", h_sub, "A")
    h_mul = g.node(unreal.MaterialExpressionMultiply, 300, -200)
    g.link(h_sub, "", h_mul, "A")
    g.link(i_hc, "", h_mul, "B")
    h_add = g.node(unreal.MaterialExpressionAdd, 450, -200, const_b=0.5)
    g.link(h_mul, "", h_add, "A")
    height = g.node(unreal.MaterialExpressionSaturate, 600, -200)
    g.link(h_add, "", height, "")

    flat = g.node(unreal.MaterialExpressionConstant3Vector, -200, 250,
                  constant=unreal.LinearColor(0, 0, 1, 0))
    half = g.node(unreal.MaterialExpressionMultiply, -100, -650, const_b=0.6)
    g.link(far_t, "", half, "A")
    nrm = g.node(unreal.MaterialExpressionLinearInterpolate, 200, 100)
    g.link(s_n, "", nrm, "A")
    g.link(flat, "", nrm, "B")
    # Ao desenhar no RVT, PixelDepth é da câmera ortográfica do RVT (não do jogador): sem suavizar
    # (o mip do próprio RVT já cuida da distância).
    zero = g.node(unreal.MaterialExpressionConstant, -100, -500, r=0.0)
    fade = g.node(unreal.MaterialExpressionRuntimeVirtualTextureReplace, 50, -650)
    g.link(half, "", fade, "Default")
    g.link(zero, "", fade, "VirtualTextureOutput")
    g.link(fade, "", nrm, "Alpha")

    rough = g.node(unreal.MaterialExpressionMultiply, 200, 450)
    g.link(s_arm, "G", rough, "A")
    g.link(i_rough, "", rough, "B")
    rough_s = g.node(unreal.MaterialExpressionSaturate, 350, 450)
    g.link(rough, "", rough_s, "")

    make = g.node(unreal.MaterialExpressionMakeMaterialAttributes, 600, 0)
    g.link(macro_col, "", make, "BaseColor")
    g.link(nrm, "", make, "Normal")
    g.link(rough_s, "", make, "Roughness")
    g.link(s_arm, "R", make, "AmbientOcclusion")

    o_attr = g.node(unreal.MaterialExpressionFunctionOutput, 900, 0, output_name="Attributes", sort_priority=0)
    g.link(make, "", o_attr, "")
    o_h = g.node(unreal.MaterialExpressionFunctionOutput, 900, -200, output_name="Height", sort_priority=1)
    g.link(height, "", o_h, "")
    MEL.update_material_function(f)
    EAL.save_loaded_asset(f)
    log("MF_Umbra_TerrainLayer ok")
    return f


def build_rock_function():
    path = f"{UE_ROOT}/Functions"
    f = recreate_function(path, "MF_Umbra_TerrainRock")
    f.set_editor_property("description", "Rocha de encosta Umbra: projeção triplanar (YZ, XZ, XY) pesada pela normal, para não esticar em penhascos.")
    f.set_editor_property("expose_to_library", True)
    g = Graph(f, True)
    FI = unreal.FunctionInputType
    S = unreal.MaterialSamplerType
    pv = preview_set("Cave_Wall_10")
    i_bh = fn_input(g, "BH", FI.FUNCTION_INPUT_TEXTURE2D, -2000, -600, 0, pv["BH"])
    i_n = fn_input(g, "N", FI.FUNCTION_INPUT_TEXTURE2D, -2000, 0, 1, pv["N"])
    i_arm = fn_input(g, "ARM", FI.FUNCTION_INPUT_TEXTURE2D, -2000, 600, 2, pv["ARM"])
    i_tile = fn_input(g, "TileCm", FI.FUNCTION_INPUT_SCALAR, -2000, 900, 3, (800,))
    i_tint = fn_input(g, "Tint", FI.FUNCTION_INPUT_VECTOR3, -2000, 1050, 4, (1, 1, 1))
    i_rough = fn_input(g, "Roughness", FI.FUNCTION_INPUT_SCALAR, -2000, 1200, 5, (1,))

    # Pesos da projeção: |normal|^4 normalizado.
    vn = g.node(unreal.MaterialExpressionVertexNormalWS, -1700, 1400)
    ab = g.node(unreal.MaterialExpressionAbs, -1500, 1400)
    g.link(vn, "", ab, "")
    pw = g.node(unreal.MaterialExpressionPower, -1350, 1400, const_exponent=4.0)
    g.link(ab, "", pw, "Base")
    wx = g.node(unreal.MaterialExpressionComponentMask, -1150, 1300, r=True, g=False, b=False, a=False)
    wy = g.node(unreal.MaterialExpressionComponentMask, -1150, 1400, r=False, g=True, b=False, a=False)
    wz = g.node(unreal.MaterialExpressionComponentMask, -1150, 1500, r=False, g=False, b=True, a=False)
    for m in (wx, wy, wz):
        g.link(pw, "", m, "")
    s1 = g.node(unreal.MaterialExpressionAdd, -950, 1350)
    g.link(wx, "", s1, "A")
    g.link(wy, "", s1, "B")
    s2 = g.node(unreal.MaterialExpressionAdd, -800, 1400)
    g.link(s1, "", s2, "A")
    g.link(wz, "", s2, "B")
    weights = []
    for i, m in enumerate((wx, wy, wz)):
        d = g.node(unreal.MaterialExpressionDivide, -650, 1300 + i * 100)
        g.link(m, "", d, "A")
        g.link(s2, "", d, "B")
        weights.append(d)

    uvs = [world_uv(g, i_tile, -1700, -200 + i * 150, comps) for i, comps in enumerate((("g", "b"), ("r", "b"), ("r", "g")))]

    def tri(tex_in, stype, out_pin, y0):
        acc = None
        for i in range(3):
            s = sample(g, tex_in, uvs[i], stype, -900, y0 + i * 250)
            mul = g.node(unreal.MaterialExpressionMultiply, -600, y0 + i * 250)
            g.link(s, out_pin, mul, "A")
            g.link(weights[i], "", mul, "B")
            if acc is None:
                acc = mul
            else:
                add = g.node(unreal.MaterialExpressionAdd, -400, y0 + i * 250)
                g.link(acc, "", add, "A")
                g.link(mul, "", add, "B")
                acc = add
        return acc

    col = tri(i_bh, S.SAMPLERTYPE_COLOR, "RGBA", -900)
    nrm = tri(i_n, S.SAMPLERTYPE_NORMAL, "RGB", -100)
    arm = tri(i_arm, S.SAMPLERTYPE_MASKS, "RGB", 700)

    rgb = g.node(unreal.MaterialExpressionComponentMask, -200, -900, r=True, g=True, b=True, a=False)
    g.link(col, "", rgb, "")
    hgt = g.node(unreal.MaterialExpressionComponentMask, -200, -700, r=False, g=False, b=False, a=True)
    g.link(col, "", hgt, "")
    tinted = g.node(unreal.MaterialExpressionMultiply, 0, -900)
    g.link(rgb, "", tinted, "A")
    g.link(i_tint, "", tinted, "B")
    ao = g.node(unreal.MaterialExpressionComponentMask, -200, 700, r=True, g=False, b=False, a=False)
    g.link(arm, "", ao, "")
    rg = g.node(unreal.MaterialExpressionComponentMask, -200, 850, r=False, g=True, b=False, a=False)
    g.link(arm, "", rg, "")
    rough = g.node(unreal.MaterialExpressionMultiply, 0, 850)
    g.link(rg, "", rough, "A")
    g.link(i_rough, "", rough, "B")
    nn = g.node(unreal.MaterialExpressionNormalize, 0, -100)
    g.link(nrm, "", nn, "")

    make = g.node(unreal.MaterialExpressionMakeMaterialAttributes, 300, 0)
    g.link(tinted, "", make, "BaseColor")
    g.link(nn, "", make, "Normal")
    g.link(rough, "", make, "Roughness")
    g.link(ao, "", make, "AmbientOcclusion")
    o_attr = g.node(unreal.MaterialExpressionFunctionOutput, 600, 0, output_name="Attributes", sort_priority=0)
    g.link(make, "", o_attr, "")
    o_h = g.node(unreal.MaterialExpressionFunctionOutput, 600, -300, output_name="Height", sort_priority=1)
    g.link(hgt, "", o_h, "")
    MEL.update_material_function(f)
    EAL.save_loaded_asset(f)
    log("MF_Umbra_TerrainRock ok")
    return f


def layer_params(g, prefix, group, texs, tile, x, y, prio_base, height_contrast=None):
    S = unreal.MaterialSamplerType
    P = {}
    for i, (kind, stype) in enumerate((("BH", S.SAMPLERTYPE_COLOR), ("N", S.SAMPLERTYPE_NORMAL), ("ARM", S.SAMPLERTYPE_MASKS))):
        p = g.node(unreal.MaterialExpressionTextureObjectParameter, x, y + i * 160,
                   parameter_name=f"{prefix}_{kind}", group=group, sort_priority=prio_base + i,
                   texture=texs[kind], sampler_type=stype)
        P[kind] = p
    P["TileCm"] = g.node(unreal.MaterialExpressionScalarParameter, x, y + 480,
                         parameter_name=f"{prefix}_TileCm", group=group, default_value=tile, sort_priority=prio_base + 3)
    P["Tint"] = g.node(unreal.MaterialExpressionVectorParameter, x, y + 560,
                       parameter_name=f"{prefix}_Tint", group=group, default_value=unreal.LinearColor(1, 1, 1, 1),
                       sort_priority=prio_base + 4)
    P["Roughness"] = g.node(unreal.MaterialExpressionScalarParameter, x, y + 720,
                            parameter_name=f"{prefix}_Roughness", group=group, default_value=float(DEF["roughness"]),
                            sort_priority=prio_base + 5)
    if height_contrast is not None:
        P["HeightContrast"] = g.node(unreal.MaterialExpressionScalarParameter, x, y + 800,
                                     parameter_name=f"{prefix}_HeightContrast", group=group,
                                     default_value=float(height_contrast), sort_priority=prio_base + 6)
    return P


def call_fn(g, fn, params, extra, x, y):
    c = g.node(unreal.MaterialExpressionMaterialFunctionCall, x, y)
    c.set_editor_property("material_function", fn)
    for k, v in list(params.items()) + list(extra.items()):
        g.link(v, "", c, k)
    return c


def build_master(layer_fn, rock_fn, tex_by_set, rvt=None):
    path = f"{UE_ROOT}/Materials"
    m = get_or_create(path, CFG["material_name"], unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    # Igual às functions: o delete_all às vezes deixa expressões órfãs (ex.: um 2º RuntimeVirtualTextureOutput
    # → "only one Runtime Virtual Texture Output node" e o material não compila). Limpa pelo caminho do objeto.
    # Subobjeto do material: "<pacote>.<Material>:<Expressao>" (separador ":"), por isso o prefixo termina em ":".
    prefix = m.get_path_name() + ":"
    left = [e for e in unreal.ObjectIterator(unreal.MaterialExpression) if e.get_path_name().startswith(prefix)]
    for e in left:
        MEL.delete_material_expression(m, e)
    if left:
        log(f"master: {len(left)} expressões órfãs apagadas")
    g = Graph(m, False)

    hex_c = g.node(unreal.MaterialExpressionScalarParameter, -5200, -600,
                   parameter_name="HexContrast", group="00 Global", default_value=float(DEF["hex_contrast"]))
    slope_start = g.node(unreal.MaterialExpressionScalarParameter, -5200, -450,
                         parameter_name="SlopeStart", group="00 Global", default_value=float(DEF["slope_start"]))
    slope_soft = g.node(unreal.MaterialExpressionScalarParameter, -5200, -300,
                        parameter_name="SlopeSoft", group="00 Global", default_value=float(DEF["slope_soft"]))
    macro_str = g.node(unreal.MaterialExpressionScalarParameter, -5200, -900,
                       parameter_name="MacroStrength", group="00 Global", default_value=float(DEF["macro_strength"]))
    macro_cm = g.node(unreal.MaterialExpressionScalarParameter, -5200, -1050,
                      parameter_name="MacroCm", group="00 Global", default_value=float(DEF["macro_cm"]))

    # Ruído compartilhado (1 amostra para o material inteiro): R = brilho macro.
    S = unreal.MaterialSamplerType
    noise_tex = import_noise()
    n_macro = g.node(unreal.MaterialExpressionTextureSample, -4400, -1050, texture=noise_tex,
                     sampler_type=S.SAMPLERTYPE_MASKS,
                     sampler_source=unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    g.link(world_uv(g, macro_cm, -5000, -1050), "", n_macro, "UVs")
    macro_r = g.node(unreal.MaterialExpressionComponentMask, -4200, -1050, r=True, g=False, b=False, a=False)
    g.link(n_macro, "", macro_r, "")

    # Máscara de inclinação: 0 no plano, 1 na encosta (1 - normal.z).
    vn = g.node(unreal.MaterialExpressionVertexNormalWS, -5200, -150)
    nz = g.node(unreal.MaterialExpressionComponentMask, -5000, -150, r=False, g=False, b=True, a=False)
    g.link(vn, "", nz, "")
    one_minus = g.node(unreal.MaterialExpressionOneMinus, -4850, -150)
    g.link(nz, "", one_minus, "")
    # Ruído fino (canal B) desloca o início da rocha: a borda deixa de seguir a curva de nível.
    slope_noise = g.node(unreal.MaterialExpressionScalarParameter, -5200, 150,
                         parameter_name="SlopeNoise", group="00 Global", default_value=float(DEF["slope_noise"]))
    slope_noise_cm = g.node(unreal.MaterialExpressionScalarParameter, -5200, 300,
                            parameter_name="SlopeNoiseCm", group="00 Global", default_value=float(DEF["slope_noise_cm"]))
    n_slope = g.node(unreal.MaterialExpressionTextureSample, -4700, 250, texture=noise_tex,
                     sampler_type=S.SAMPLERTYPE_MASKS,
                     sampler_source=unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    g.link(world_uv(g, slope_noise_cm, -5000, 300, ("r", "g")), "", n_slope, "UVs")
    nb = g.node(unreal.MaterialExpressionComponentMask, -4500, 250, r=False, g=False, b=True, a=False)
    g.link(n_slope, "", nb, "")
    nb_c = g.node(unreal.MaterialExpressionSubtract, -4400, 250, const_b=0.5)
    g.link(nb, "", nb_c, "A")
    nb_s = g.node(unreal.MaterialExpressionMultiply, -4300, 250)
    g.link(nb_c, "", nb_s, "A")
    g.link(slope_noise, "", nb_s, "B")
    sl_n = g.node(unreal.MaterialExpressionAdd, -4800, -150)
    g.link(one_minus, "", sl_n, "A")
    g.link(nb_s, "", sl_n, "B")
    # Altitude: acima de AltitudeStart (e abaixo de DepthStart) o início da rocha desce, então
    # encostas mais suaves também viram pedra no alto das montanhas e no fundo dos buracos.
    # limiar = SlopeStart − saturate((Z − AltitudeStart)/AltitudeSoft)·AltitudeSlopeDrop
    #                     − saturate((DepthStart − Z)/DepthSoft)·DepthSlopeDrop
    def gparam(name, key, fallback, y):
        return g.node(unreal.MaterialExpressionScalarParameter, -5600, y, parameter_name=name,
                      group="00 Global", default_value=float(DEF.get(key, fallback)))
    alt_start = gparam("AltitudeStart", "altitude_start", 3000.0, -150)
    alt_soft = gparam("AltitudeSoft", "altitude_soft", 3000.0, 0)
    alt_drop = gparam("AltitudeSlopeDrop", "altitude_slope_drop", 0.3, 150)
    dep_start = gparam("DepthStart", "depth_start", -800.0, 300)
    dep_soft = gparam("DepthSoft", "depth_soft", 1500.0, 450)
    dep_drop = gparam("DepthSlopeDrop", "depth_slope_drop", 0.3, 600)
    wp_z = g.node(unreal.MaterialExpressionWorldPosition, -5600, 800)
    z = g.node(unreal.MaterialExpressionComponentMask, -5450, 800, r=False, g=False, b=True, a=False)
    g.link(wp_z, "", z, "")

    def band(a, b, soft, drop, y):
        # saturate((a − b) / soft) · drop
        d = g.node(unreal.MaterialExpressionSubtract, -5300, y)
        g.link(a, "", d, "A")
        g.link(b, "", d, "B")
        q = g.node(unreal.MaterialExpressionDivide, -5200, y)
        g.link(d, "", q, "A")
        g.link(soft, "", q, "B")
        s = g.node(unreal.MaterialExpressionSaturate, -5100, y)
        g.link(q, "", s, "")
        k = g.node(unreal.MaterialExpressionMultiply, -5000, y)
        g.link(s, "", k, "A")
        g.link(drop, "", k, "B")
        return k
    alt_k = band(z, alt_start, alt_soft, alt_drop, 900)
    dep_k = band(dep_start, z, dep_soft, dep_drop, 1000)
    th1 = g.node(unreal.MaterialExpressionSubtract, -4850, -300)
    g.link(slope_start, "", th1, "A")
    g.link(alt_k, "", th1, "B")
    threshold = g.node(unreal.MaterialExpressionSubtract, -4750, -300)
    g.link(th1, "", threshold, "A")
    g.link(dep_k, "", threshold, "B")

    sl_sub = g.node(unreal.MaterialExpressionSubtract, -4700, -150)
    g.link(sl_n, "", sl_sub, "A")
    g.link(threshold, "", sl_sub, "B")
    sl_div = g.node(unreal.MaterialExpressionDivide, -4550, -150)
    g.link(sl_sub, "", sl_div, "A")
    g.link(slope_soft, "", sl_div, "B")
    slope = g.node(unreal.MaterialExpressionSaturate, -4400, -150)
    g.link(sl_div, "", slope, "")
    rock_sharp = g.node(unreal.MaterialExpressionScalarParameter, -5200, 450,
                        parameter_name="RockEdgeSharp", group="00 Global", default_value=float(DEF["rock_edge_sharp"]))
    rock_infl = g.node(unreal.MaterialExpressionScalarParameter, -5200, 600,
                       parameter_name="RockHeightInfl", group="00 Global", default_value=float(DEF["rock_height_infl"]))

    blend_layers = []
    layer_calls = []
    rock_calls = []
    y = 0
    prio = 0
    for bi, b in enumerate(BIOMES):
        bid = b["id"]
        group = f"{bi + 1:02d} {bid}"
        # Camada em dict com "enabled": false fica de fora do material (para ligar aos poucos na GPU integrada).
        roles = [r for r, v in b["layers"].items() if not (isinstance(v, dict) and v.get("enabled") is False)]
        for role in roles:
            set_name, tile = layer_cfg(b["layers"][role], DEF["tile_cm"])
            lname = f"{bid}_{role}"
            hc = b["layers"][role].get("height_contrast", DEF["height_contrast"]) if isinstance(b["layers"][role], dict) \
                else DEF["height_contrast"]
            P = layer_params(g, lname, group, tex_by_set[set_name], tile, -4000, y, prio, hc)
            prio += 10
            c = call_fn(g, layer_fn,
                        {"BH": P["BH"], "N": P["N"], "ARM": P["ARM"], "TileCm": P["TileCm"],
                         "Tint": P["Tint"], "Roughness": P["Roughness"], "HeightContrast": P["HeightContrast"]},
                        {"MacroTint": macro_r, "MacroStrength": macro_str, "HexContrast": hex_c},
                        -3500, y + 200)
            layer_calls.append((lname, c))
            blend_layers.append(lname)
            y += 900
        rset, rtile = layer_cfg(b["rock"], DEF["rock_tile_cm"])
        P = layer_params(g, f"{bid}_Rocha", group, tex_by_set[rset], rtile, -4000, y, prio)
        prio += 10
        rc = call_fn(g, rock_fn,
                     {"BH": P["BH"], "N": P["N"], "ARM": P["ARM"], "TileCm": P["TileCm"],
                      "Tint": P["Tint"], "Roughness": P["Roughness"]}, {}, -3500, y + 200)
        rock_calls.append((bid, roles, rc))
        y += 900

    # HeightBlend escala a altura entregue ao LandscapeLayerBlend. A fórmula da engine é
    # clamp(lerp(-1, 1, peso) + altura): com altura cheia, uma camada com 10–20% de peso "fura" a outra
    # em pontinhos (sobra do pincel). Escalar a altura exige peso maior para furar e não muda a
    # proporção entre camadas em 50/50, então a transição continua recortada.
    hb = g.node(unreal.MaterialExpressionScalarParameter, -5200, 750,
                parameter_name="HeightBlend", group="00 Global",
                default_value=float(DEF.get("height_blend", 0.5)))
    # HeightWeightBias: soma peso × bias na altura. A engine faz clamp(..., 0.0001, 1) e normaliza; na borda
    # de duas camadas com altura baixa (neve, areia) as duas caem no piso 0.0001 junto com TODAS as camadas de
    # peso 0 do componente, que então aparecem em partes iguais (anel de outra textura na borda do pincel).
    # Com bias ≥ 1 a camada dominante (peso ≥ 1/3) sempre fica acima do piso.
    hwb = g.node(unreal.MaterialExpressionScalarParameter, -5200, 900,
                 parameter_name="HeightWeightBias", group="00 Global",
                 default_value=float(DEF.get("height_weight_bias", 1.0)))

    # LandscapeLayerBlend com height blend.
    lb = g.node(unreal.MaterialExpressionLandscapeLayerBlend, -2800, 0)
    inputs = []
    for i, lname in enumerate(blend_layers):
        li = unreal.LayerBlendInput()
        li.set_editor_property("layer_name", lname)
        li.set_editor_property("blend_type", unreal.LandscapeLayerBlendType.LB_HEIGHT_BLEND)
        li.set_editor_property("preview_weight", 1.0 if i == 0 else 0.0)
        inputs.append(li)
    lb.set_editor_property("layers", inputs)
    for lname, c in layer_calls:
        g.link(c, "Attributes", lb, f"Layer {lname}")
        h_scaled = g.node(unreal.MaterialExpressionMultiply, -3000, 0)
        g.link(c, "Height", h_scaled, "A")
        g.link(hb, "", h_scaled, "B")
        w_smp = g.node(unreal.MaterialExpressionLandscapeLayerSample, -3200, 100,
                       parameter_name=lname, preview_weight=0.0)
        w_bias = g.node(unreal.MaterialExpressionMultiply, -3000, 100)
        g.link(w_smp, "", w_bias, "A")
        g.link(hwb, "", w_bias, "B")
        h_final = g.node(unreal.MaterialExpressionAdd, -2900, 0)
        g.link(h_scaled, "", h_final, "A")
        g.link(w_bias, "", h_final, "B")
        g.link(h_final, "", lb, f"Height {lname}")

    # Rocha automática. A QUANTIDADE de rocha vem só da inclinação (× peso pintado total); o bioma
    # decide QUAL rocha entra: as rochas são misturadas na proporção dos pesos de cada bioma.
    # (Versão anterior: quantidade = inclinação × peso do bioma → onde dois biomas se misturavam,
    # nenhum chegava a 1 e a rocha sumia numa faixa reta na encosta.)
    # Mistura incremental: rocha_k = lerp(rocha_{k−1}, R_k, w_k / Σw_1..k) = média ponderada.
    # Cada bioma fica atrás de LandscapeLayerSwitch: nos componentes sem camada dele, as amostras
    # da rocha dele somem do shader. LandscapeLayerSwitch não aceita MaterialAttributes → por canal.
    channels = ("BaseColor", "Normal", "Roughness", "AmbientOcclusion")
    brk_lb = g.node(unreal.MaterialExpressionBreakMaterialAttributes, -2600, 0)
    g.link(lb, "", brk_lb, "Attr")
    h_init = g.node(unreal.MaterialExpressionConstant, -2600, -900, r=0.5)
    w_init = g.node(unreal.MaterialExpressionConstant, -2600, -1100, r=0.0)

    def to_world(src, pin, x, y):
        t = g.node(unreal.MaterialExpressionTransform, x, y,
                   transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_TANGENT,
                   transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
        g.link(src, pin, t, "")
        return t

    if rvt is not None:
        # RVT: a mistura das camadas (a parte cara: hex-tiling × camadas) é desenhada UMA vez nas páginas
        # do Runtime Virtual Texture e o passe principal só lê 1 RVT + calcula a rocha. A rocha fica fora
        # do RVT de propósito: o RVT é projetado de cima e esticaria em penhasco.
        # Normal em espaço de mundo (o RVT guarda assim), então o material usa Tangent Space Normal = off.
        ao_col = g.node(unreal.MaterialExpressionMultiply, -2400, -300)
        g.link(brk_lb, "BaseColor", ao_col, "A")
        g.link(brk_lb, "AmbientOcclusion", ao_col, "B")
        rvt_out = g.node(unreal.MaterialExpressionRuntimeVirtualTextureOutput, -2100, -300)
        # Só pode existir UM RVT Output; qualquer outro (sobra de geração antiga) quebra a compilação.
        for e in list(unreal.ObjectIterator(unreal.MaterialExpressionRuntimeVirtualTextureOutput)):
            if e != rvt_out and e.get_path_name().startswith(m.get_path_name() + ":"):
                MEL.delete_material_expression(m, e)
                log("master: RVT Output antigo apagado")
        g.link(ao_col, "", rvt_out, "BaseColor")
        g.link(to_world(brk_lb, "Normal", -2400, -150), "", rvt_out, "Normal")
        g.link(brk_lb, "Roughness", rvt_out, "Roughness")
        vts = g.node(unreal.MaterialExpressionRuntimeVirtualTextureSample, -2400, 400)
        vts.set_editor_property("virtual_texture", rvt)
        vts.set_editor_property("material_type", rvt.get_editor_property("material_type"))
        one = g.node(unreal.MaterialExpressionConstant, -2400, 650, r=1.0)
        base = {"BaseColor": (vts, "BaseColor"), "Normal": (vts, "Normal"),
                "Roughness": (vts, "Roughness"), "AmbientOcclusion": (one, "")}
    else:
        base = {ch: (brk_lb, ch) for ch in channels}
    m.set_editor_property("tangent_space_normal", rvt is None)
    rock = dict(base)
    rock["Height"] = (h_init, "")
    rock["W"] = (w_init, "")
    x = -2400
    for bid, roles, rc in rock_calls:
        # Peso do bioma = soma das camadas dele.
        acc = None
        for role in roles:
            smp = g.node(unreal.MaterialExpressionLandscapeLayerSample, x, -1200,
                         parameter_name=f"{bid}_{role}", preview_weight=0.0)
            if acc is None:
                acc = smp
            else:
                add = g.node(unreal.MaterialExpressionAdd, x + 150, -1200)
                g.link(acc, "", add, "A")
                g.link(smp, "", add, "B")
                acc = add
        w_src, w_pin = rock["W"]
        w_new = g.node(unreal.MaterialExpressionAdd, x + 300, -1100)
        g.link(w_src, w_pin, w_new, "A")
        g.link(acc, "", w_new, "B")
        # ratio = (w + e) / (Σw + e): com peso, ≈ w/Σw; em pixel sem pintura (Σw = 0) vira 1, então
        # o buraco do pincel ainda recebe a rocha de um bioma presente no componente.
        w_num = g.node(unreal.MaterialExpressionAdd, x + 450, -1200, const_b=0.001)
        g.link(acc, "", w_num, "A")
        w_safe = g.node(unreal.MaterialExpressionAdd, x + 450, -1100, const_b=0.001)
        g.link(w_new, "", w_safe, "A")
        ratio = g.node(unreal.MaterialExpressionDivide, x + 600, -1150)
        g.link(w_num, "", ratio, "A")
        g.link(w_safe, "", ratio, "B")

        brk_r = g.node(unreal.MaterialExpressionBreakMaterialAttributes, x + 900, 300)
        g.link(rc, "Attributes", brk_r, "Attr")
        sources = {ch: (brk_r, ch) for ch in channels}
        sources["Height"] = (rc, "Height")
        if rvt is not None:
            sources["Normal"] = (to_world(brk_r, "Normal", x + 900, 550), "")

        nxt = {}
        for ci, ch in enumerate(channels + ("Height", "W")):
            cy = ci * 250
            src, src_pin = rock[ch]
            if ch == "W":
                used, used_pin = w_new, ""
            else:
                lerp = g.node(unreal.MaterialExpressionLinearInterpolate, x + 1050, cy)
                g.link(src, src_pin, lerp, "A")
                g.link(sources[ch][0], sources[ch][1], lerp, "B")
                g.link(ratio, "", lerp, "Alpha")
                used, used_pin = lerp, ""
            # Cadeia de switches: "usado" se qualquer camada do bioma estiver no componente.
            not_used, nu_pin = src, src_pin
            sw = None
            for role in reversed(roles):
                sw = g.node(unreal.MaterialExpressionLandscapeLayerSwitch, x + 1250, cy,
                            parameter_name=f"{bid}_{role}", preview_used=False)
                g.link(used, used_pin, sw, "LayerUsed")
                g.link(not_used, nu_pin, sw, "LayerNotUsed")
                not_used, nu_pin = sw, ""
            nxt[ch] = (sw, "")
        rock = nxt
        x += 1500

    # alpha = inclinação. Componente sem nenhum bioma: rock = a própria mistura de camadas (sem efeito).
    alpha = slope
    # Height-lerp da rocha: t = saturate(((2·alpha − 1) + (h − 0,5)·RockHeightInfl)·RockEdgeSharp + 0,5).
    # alpha = 0 (plano) → t = 0; alpha = 1 (encosta) → t = 1 (vale para RockHeightInfl ≤ ~1,6);
    # no meio, o relevo da rocha recorta a borda.
    a2 = g.node(unreal.MaterialExpressionMultiply, x + 300, -950, const_b=2.0)
    g.link(alpha, "", a2, "A")
    a2m = g.node(unreal.MaterialExpressionSubtract, x + 450, -950, const_b=1.0)
    g.link(a2, "", a2m, "A")
    h_c = g.node(unreal.MaterialExpressionSubtract, x + 300, -850, const_b=0.5)
    g.link(rock["Height"][0], rock["Height"][1], h_c, "A")
    h_s = g.node(unreal.MaterialExpressionMultiply, x + 450, -850)
    g.link(h_c, "", h_s, "A")
    g.link(rock_infl, "", h_s, "B")
    h_add = g.node(unreal.MaterialExpressionAdd, x + 600, -900)
    g.link(a2m, "", h_add, "A")
    g.link(h_s, "", h_add, "B")
    h_k = g.node(unreal.MaterialExpressionMultiply, x + 750, -900)
    g.link(h_add, "", h_k, "A")
    g.link(rock_sharp, "", h_k, "B")
    h_off = g.node(unreal.MaterialExpressionAdd, x + 900, -900, const_b=0.5)
    g.link(h_k, "", h_off, "A")
    final_alpha = g.node(unreal.MaterialExpressionSaturate, x + 1050, -900)
    g.link(h_off, "", final_alpha, "")

    MP = unreal.MaterialProperty
    for ci, (ch, prop) in enumerate((("BaseColor", MP.MP_BASE_COLOR), ("Normal", MP.MP_NORMAL),
                                     ("Roughness", MP.MP_ROUGHNESS), ("AmbientOcclusion", MP.MP_AMBIENT_OCCLUSION))):
        out = g.node(unreal.MaterialExpressionLinearInterpolate, x + 1300, ci * 250)
        g.link(base[ch][0], base[ch][1], out, "A")
        g.link(rock[ch][0], rock[ch][1], out, "B")
        g.link(final_alpha, "", out, "Alpha")
        if not MEL.connect_material_property(out, "", prop):
            raise RuntimeError(f"falha ao ligar {ch} na saída do material")
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m)
    log(f"{CFG['material_name']} ok ({len(blend_layers)} camadas, {len(rock_calls)} rochas)")
    return m, blend_layers


def build_instance(master):
    path = f"{UE_ROOT}/Materials"
    name = CFG["instance_name"]
    full = f"{path}/{name}"
    if EAL.does_asset_exist(full):
        mi = unreal.load_asset(full)
    else:
        fac = unreal.MaterialInstanceConstantFactoryNew()
        mi = TOOLS.create_asset(name, path, unreal.MaterialInstanceConstant, fac)
    MEL.set_material_instance_parent(mi, master)
    EAL.save_loaded_asset(mi)
    log(f"{name} ok")


def report_layer_infos(layer_names):
    # LayerName do LandscapeLayerInfoObject é read-only no Python (UE 5.6), então os LayerInfo são criados
    # pelo painel Paint do Landscape ("+" > Weight-Blended Layer), salvando em <ue_root>/LayerInfo/.
    path = f"{UE_ROOT}/LayerInfo"
    missing = [n for n in layer_names if not EAL.does_asset_exist(f"{path}/LI_{n}") and not EAL.does_asset_exist(f"{path}/{n}_LayerInfo")]
    log(f"camadas: {', '.join(layer_names)}")
    if missing:
        log(f"LayerInfo a criar no painel Paint ({len(missing)}): {', '.join(missing)}")


def ensure_rvt():
    """Asset RVT do landscape (BaseColor + Normal + Roughness). Tamanho = 2^tile_count páginas de 2^(tile_size+6) px."""
    rc = CFG.get("rvt") or {}
    if not rc.get("enabled", False):
        return None
    path = f"{UE_ROOT}/RVT"
    name = "RVT_Umbra_Landscape"
    full = f"{path}/{name}"
    if EAL.does_asset_exist(full):
        rvt = unreal.load_asset(full)
    else:
        rvt = TOOLS.create_asset(name, path, unreal.RuntimeVirtualTexture, unreal.RuntimeVirtualTextureFactory())
    rvt.set_editor_property("material_type", unreal.RuntimeVirtualTextureMaterialType.BASE_COLOR_NORMAL_ROUGHNESS)
    rvt.set_editor_property("tile_count", int(rc.get("tile_count", 10)))
    rvt.set_editor_property("tile_size", int(rc.get("tile_size", 2)))
    EAL.save_loaded_asset(rvt)
    log(f"{name} ok ({rvt.get_size()} px de lado)")
    return rvt


def setup_rvt_level(rvt):
    """Liga o RVT no landscape do level aberto e cria/ajusta o RuntimeVirtualTextureVolume em cima dele.
    Não salva o level: o usuário salva (Ctrl+S) depois de conferir."""
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actors = sub.get_all_level_actors()
    lands = [a for a in actors if isinstance(a, unreal.Landscape)]
    if not lands:
        log("RVT: nenhum Landscape no level aberto; abra o level do mundo e rode de novo")
        return
    land = lands[0]
    land.set_editor_property("runtime_virtual_textures", [rvt])
    land.set_editor_property("virtual_texture_render_pass_type", unreal.RuntimeVirtualTextureMainPassType.ALWAYS)
    origin, extent = land.get_actor_bounds(False)
    if extent.x <= 0:
        log("RVT: bounds do landscape vazios; use 'Set Bounds' no volume")
        return
    # Altura: a faixa INTEIRA que o heightmap alcança (±256 × escala Z), não os bounds de hoje. O RVT é
    # capturado de cima com projeção ortográfica cortada na caixa do volume: relevo esculpido acima/abaixo
    # dela some do RVT e a pintura "para" naquela altura.
    margin = 1000.0
    sz = land.get_actor_scale3d().z
    lz = land.get_actor_location().z
    lo = unreal.Vector(origin.x - extent.x, origin.y - extent.y, lz - 256.0 * sz - margin)
    size = unreal.Vector(extent.x * 2, extent.y * 2, 512.0 * sz + margin * 2)
    label = "RVT_Umbra_Landscape_Volume"
    vols = [a for a in actors if isinstance(a, unreal.RuntimeVirtualTextureVolume) and a.get_actor_label() == label]
    vol = vols[0] if vols else sub.spawn_actor_from_class(unreal.RuntimeVirtualTextureVolume, lo)
    vol.set_actor_label(label)
    vol.set_actor_location_and_rotation(lo, unreal.Rotator(0, 0, 0), False, False)
    vol.set_actor_scale3d(size)  # o volume é a caixa unitária (0..1) escalada
    vol.virtual_texture_component.set_editor_property("virtual_texture", rvt)
    try:
        vol.set_editor_property("is_spatially_loaded", False)  # World Partition: sempre carregado
    except Exception:
        pass
    log(f"RVT ligado em {land.get_actor_label()} + volume {label} (salve o level)")


def open_level_has_landscape():
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    return any(isinstance(a, unreal.LandscapeProxy) for a in sub.get_all_level_actors())


def update_instance_only():
    """{"mi_only": True}: troca só texturas e TileCm na MI (parâmetros que o master já tem), sem recompilar o
    master. Seguro com o level do mundo aberto. Camada/bioma novo continua exigindo a geração completa."""
    full = f"{UE_ROOT}/Materials/{CFG['instance_name']}"
    mi = unreal.load_asset(full)
    if mi is None:
        raise RuntimeError(f"{full} não existe; rode a geração completa antes")
    n = 0
    for b in BIOMES:
        bid = b["id"]
        entries = [(f"{bid}_{role}", v, DEF["tile_cm"]) for role, v in b["layers"].items()
                   if not (isinstance(v, dict) and v.get("enabled") is False)]
        entries.append((f"{bid}_Rocha", b["rock"], DEF["rock_tile_cm"]))
        for lname, v, dtile in entries:
            set_name, tile = layer_cfg(v, dtile)
            texs = import_set(set_name)
            for kind in ("BH", "N", "ARM"):
                MEL.set_material_instance_texture_parameter_value(mi, f"{lname}_{kind}", texs[kind])
            MEL.set_material_instance_scalar_parameter_value(mi, f"{lname}_TileCm", float(tile))
            n += 1
    MEL.update_material_instance(mi)
    EAL.save_loaded_asset(mi)
    log(f"{CFG['instance_name']}: {n} camadas/rochas atualizadas (sem recompilar o master)")


def update_globals_only(values):
    """{"globals": {"SlopeSoft": 0.3, ...}}: grava parâmetros escalares globais na MI (sem recompilar o master).
    Seguro com o level do mundo aberto."""
    full = f"{UE_ROOT}/Materials/{CFG['instance_name']}"
    mi = unreal.load_asset(full)
    if mi is None:
        raise RuntimeError(f"{full} não existe; rode a geração completa antes")
    for name, val in values.items():
        if name == "tints":
            # {"tints": {"Deserto_Base": [r, g, b], ...}} -> <camada>_Tint (multiplica o albedo)
            for lname, rgb in val.items():
                MEL.set_material_instance_vector_parameter_value(mi, f"{lname}_Tint", unreal.LinearColor(*rgb, 1.0))
            continue
        MEL.set_material_instance_scalar_parameter_value(mi, name, float(val))
    MEL.update_material_instance(mi)
    EAL.save_loaded_asset(mi)
    log(f"{CFG['instance_name']}: globais {values}")


def main():
    if ARGS.get("globals"):
        update_globals_only(ARGS["globals"])
        if not ARGS.get("mi_only"):
            return
    if ARGS.get("mi_only"):
        update_instance_only()
        return
    if ARGS.get("only_level"):
        # {"only_level": True}: só liga o RVT no landscape e ajusta o volume (rodar com o level do mundo aberto).
        rvt = ensure_rvt()
        if rvt is not None:
            setup_rvt_level(rvt)
        return
    if open_level_has_landscape() and not ARGS.get("allow_landscape_level"):
        # Com landscape carregado, cada nó ligado no master dispara a recompilação do material em todos os
        # componentes, com o grafo pela metade (centenas de "Missing Saturate input"). Na GPU integrada isso
        # estourou a memória de vídeo e derrubou o editor (2026-11-29). Gere com um level sem landscape aberto.
        log("ABORTADO: o level aberto tem Landscape. Abra um level sem landscape (ex.: Lvl_TestAuth ou "
            "File > New Level > Empty Level), rode o gerador e depois abra o level do mundo. "
            "Para só ajustar o RVT/volume no level do mundo: {'only_level': True}.")
        return
    sets = set()
    for b in BIOMES:
        for v in b["layers"].values():
            sets.add(layer_cfg(v, 0)[0])
        sets.add(layer_cfg(b["rock"], 0)[0])
    # "library": variações importadas mesmo sem uso no JSON (para trocar na MI ou usar depois).
    sets.update(CFG.get("library", []))
    tex_by_set = {}
    for s in sorted(sets):
        tex_by_set[s] = import_set(s)
    log(f"texturas: {len(tex_by_set)} variações")
    rvt = ensure_rvt()
    fn_path = f"{UE_ROOT}/Functions"
    have_fns = all(EAL.does_asset_exist(f"{fn_path}/{n}") for n in ("MF_Umbra_TerrainLayer", "MF_Umbra_TerrainRock"))
    which = ARGS.get("functions", True)
    if which == "layer" and have_fns:
        # Só a function de camada mudou: recria ela e reaproveita a de rocha.
        release_master_refs()
        layer_fn = build_layer_function()
        rock_fn = unreal.load_asset(f"{fn_path}/MF_Umbra_TerrainRock")
    elif which or not have_fns:
        release_master_refs()
        layer_fn = build_layer_function()
        rock_fn = build_rock_function()
    else:
        # {"functions": False}: só refaz o master (evita recriar functions que o editor ainda segura).
        layer_fn = unreal.load_asset(f"{fn_path}/MF_Umbra_TerrainLayer")
        rock_fn = unreal.load_asset(f"{fn_path}/MF_Umbra_TerrainRock")
        log("functions reaproveitadas")
    master, names = build_master(layer_fn, rock_fn, tex_by_set, rvt)
    build_instance(master)
    # A MI já existente mantém as texturas antigas (só o master muda): aplica as do JSON nela (2026-11-30).
    update_instance_only()
    if rvt is not None and ARGS.get("level", True):
        setup_rvt_level(rvt)
    report_layer_infos(names)


main()
