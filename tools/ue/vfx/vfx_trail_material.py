# Cria M_VFX_Trail (material de rastro de arma para ribbon) e MI_VFX_Trail_Barb.
# UV do ribbon: U ao longo do rastro (0 = cabeça na lâmina, 1 = cauda), V atravessando a lâmina
# (base -> ponta). FlipU/FlipV corrigem o sentido se o ribbon vier invertido.
# Emissivo = cor * (alpha da cauda * peso da ponta * bordas * ruído) * Emissive; cabeça puxa para HotColor.
# Não apaga o asset existente: reaproveita e limpa os nós (apagar material com MI apontando corrompe o pacote).
import unreal

MEL = unreal.MaterialEditingLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()
DIR = "/Game/VFX/Lib/Materials"
NAME = "M_VFX_Trail"
TEXD = "/Game/sA_Megapack_v1/sA_SkillSet_1/Materials/Textures/T_Noise03"
E = unreal

path = DIR + "/" + NAME
if unreal.EditorAssetLibrary.does_asset_exist(path):
    mat = unreal.load_asset(path)
    MEL.delete_all_material_expressions(mat)
else:
    mat = AT.create_asset(NAME, DIR, unreal.Material, unreal.MaterialFactoryNew())
mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property("two_sided", True)
mat.set_editor_property("used_with_niagara_ribbons", True)
mat.set_editor_property("used_with_niagara_sprites", True)

ok_all = []


def node(cls, x, y):
    return MEL.create_material_expression(mat, cls, x, y)


def link(a, aout, b, bin_):
    ok = MEL.connect_material_expressions(a, aout, b, bin_)
    ok_all.append((a.get_name(), aout, b.get_name(), bin_, ok))
    return ok


def scalar(name, val, x, y):
    n = node(E.MaterialExpressionScalarParameter, x, y)
    n.set_editor_property("parameter_name", name)
    n.set_editor_property("default_value", val)
    n.set_editor_property("group", "Umbra")
    return n


def vparam(name, col, x, y):
    n = node(E.MaterialExpressionVectorParameter, x, y)
    n.set_editor_property("parameter_name", name)
    n.set_editor_property("default_value", col)
    n.set_editor_property("group", "Umbra")
    return n


def op(cls, a, aout, b, bout, x, y):
    n = node(cls, x, y)
    link(a, aout, n, "A")
    link(b, bout, n, "B")
    return n


def const(v, x, y):
    n = node(E.MaterialExpressionConstant, x, y)
    n.set_editor_property("r", v)
    return n


def mask(src, out, chan, x, y):
    n = node(E.MaterialExpressionComponentMask, x, y)
    for c in "rgba":
        n.set_editor_property(c, c == chan)
    link(src, out, n, "")
    return n


def unary(cls, a, x, y):
    n = node(cls, x, y)
    link(a, "", n, "")
    return n


def lerp(a, b, alpha, x, y):
    n = node(E.MaterialExpressionLinearInterpolate, x, y)
    link(a, "", n, "A")
    link(b, "", n, "B")
    link(alpha, "", n, "Alpha")
    return n


def power(base, exp, x, y):
    n = node(E.MaterialExpressionPower, x, y)
    link(base, "", n, "Base")
    link(exp, "", n, "Exp")
    return n


X = -2600
tc = node(E.MaterialExpressionTextureCoordinate, X, 0)
U0 = mask(tc, "", "r", X + 200, -200)
V0 = mask(tc, "", "g", X + 200, 200)
U = lerp(U0, unary(E.MaterialExpressionOneMinus, U0, X + 400, -120), scalar("FlipU", 0.0, X + 400, -40), X + 600, -200)
V = lerp(V0, unary(E.MaterialExpressionOneMinus, V0, X + 400, 280), scalar("FlipV", 0.0, X + 400, 360), X + 600, 200)

# Cauda: (1-U)^TailPower
tail = power(unary(E.MaterialExpressionOneMinus, U, X + 800, -200), scalar("TailPower", 1.6, X + 800, -100), X + 1000, -200)
# Peso da ponta: V^TipPower (a ponta da lâmina rasga mais que a base)
tip = power(V, scalar("TipPower", 0.7, X + 800, 260), X + 1000, 200)
# Bordas suaves em V: saturate(min(V, 1-V) * EdgeSharp)
vmin = op(E.MaterialExpressionMin, V, "", unary(E.MaterialExpressionOneMinus, V, X + 800, 420), "", X + 1000, 400)
edges = unary(E.MaterialExpressionSaturate,
              op(E.MaterialExpressionMultiply, vmin, "", scalar("EdgeSharp", 5.0, X + 1000, 500), "", X + 1200, 400),
              X + 1400, 400)
# Cabeça: entra nos primeiros % de U (evita corte duro na lâmina): saturate(U * HeadSharp)
head = unary(E.MaterialExpressionSaturate,
             op(E.MaterialExpressionMultiply, U, "", scalar("HeadSharp", 25.0, X + 1000, -380), "", X + 1200, -400),
             X + 1400, -400)

# Ruído rolando ao longo do rastro
tile = op(E.MaterialExpressionAppendVector, scalar("TileU", 1.2, X, 700), "", scalar("TileV", 0.6, X, 800), "", X + 200, 720)
uvt = op(E.MaterialExpressionMultiply, tc, "", tile, "", X + 400, 650)
time = node(E.MaterialExpressionTime, X, 950)
pan = op(E.MaterialExpressionAppendVector, scalar("PanU", -1.5, X, 1050), "", scalar("PanV", 0.0, X, 1150), "", X + 200, 1050)
uvp = op(E.MaterialExpressionAdd, uvt, "", op(E.MaterialExpressionMultiply, time, "", pan, "", X + 400, 1000), "", X + 600, 800)
tex = node(E.MaterialExpressionTextureSampleParameter2D, X + 800, 800)
tex.set_editor_property("parameter_name", "Mask")
tex.set_editor_property("group", "Umbra")
tex.set_editor_property("texture", unreal.load_asset(TEXD))
link(uvp, "", tex, "UVs")
texR = mask(tex, "RGB", "r", X + 1100, 800)
# Erosão da cauda pelo ruído: o ruído precisa passar o limiar U*Breakup
thr = op(E.MaterialExpressionMultiply, U, "", scalar("Breakup", 0.8, X + 1100, 1000), "", X + 1300, 950)
noiseA = unary(E.MaterialExpressionSaturate,
               op(E.MaterialExpressionMultiply,
                  op(E.MaterialExpressionSubtract, texR, "", thr, "", X + 1500, 900), "",
                  const(4.0, X + 1500, 1050), "", X + 1700, 900),
               X + 1900, 900)

a1 = op(E.MaterialExpressionMultiply, tail, "", tip, "", X + 1700, 0)
a2 = op(E.MaterialExpressionMultiply, a1, "", edges, "", X + 1900, 100)
a3 = op(E.MaterialExpressionMultiply, a2, "", head, "", X + 2100, 0)
a4 = op(E.MaterialExpressionMultiply, a3, "", noiseA, "", X + 2300, 300)

pc = node(E.MaterialExpressionParticleColor, X + 1700, 1300)
pcRGB = node(E.MaterialExpressionComponentMask, X + 1950, 1300)
for c, v in zip("rgba", (True, True, True, False)):
    pcRGB.set_editor_property(c, v)
link(pc, "RGB", pcRGB, "")
pcA = mask(pc, "A", "r", X + 1950, 1450)

# Cor: perto da cabeça puxa para HotColor ((1-U)^HotPower)
hotK = power(unary(E.MaterialExpressionOneMinus, U, X + 1900, -600), scalar("HotPower", 6.0, X + 1900, -500), X + 2100, -600)
hot = vparam("HotColor", unreal.LinearColor(1.0, 0.85, 0.55, 1.0), X + 2100, -800)
col = lerp(pcRGB, hot, hotK, X + 2400, -500)

a5 = op(E.MaterialExpressionMultiply, a4, "", pcA, "", X + 2500, 400)
a6 = op(E.MaterialExpressionMultiply, a5, "", scalar("Emissive", 3.0, X + 2500, 550), "", X + 2700, 400)
final = op(E.MaterialExpressionMultiply, col, "", a6, "", X + 2900, 0)
print("EMISSIVE", MEL.connect_material_property(final, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR))

MEL.recompile_material(mat)
unreal.EditorAssetLibrary.save_loaded_asset(mat)
bad = [l for l in ok_all if not l[4]]
print("LINKS", len(ok_all), "FALHAS", bad)

mi_path = DIR + "/MI_VFX_Trail_Barb"
if unreal.EditorAssetLibrary.does_asset_exist(mi_path):
    mi = unreal.load_asset(mi_path)
else:
    mi = AT.create_asset("MI_VFX_Trail_Barb", DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
MEL.set_material_instance_parent(mi, mat)
MEL.update_material_instance(mi)
unreal.EditorAssetLibrary.save_loaded_asset(mi)
print("MI ok (ajustes finos: vfx_mi_trail.py)")
