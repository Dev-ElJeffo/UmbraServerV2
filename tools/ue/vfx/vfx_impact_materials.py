# Materiais simples de impacto (sem dynamic parameter):
#   M_VFX_SoftDot   — aditivo, gradiente radial * cor da partícula (faíscas, flash).
#   M_VFX_SoftSmoke — translúcido, blob radial * ruído, cor da partícula (poeira).
# O gradiente radial é feito com nós básicos (RadialGradientExponential é função, não expressão).
import unreal

MEL = unreal.MaterialEditingLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()
DIR = "/Game/VFX/Lib/Materials"
E = unreal
NOISE = "/Game/sA_Megapack_v1/sA_SkillSet_1/Materials/Textures/T_Noise01"
ok_all = []


def get_mat(name):
    p = DIR + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(p):
        m = unreal.load_asset(p)
        MEL.delete_all_material_expressions(m)
    else:
        m = AT.create_asset(name, DIR, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("used_with_niagara_sprites", True)
    m.set_editor_property("used_with_niagara_ribbons", True)
    return m


def mk(m):
    def node(cls, x, y):
        return MEL.create_material_expression(m, cls, x, y)

    def link(a, aout, b, bin_):
        ok = MEL.connect_material_expressions(a, aout, b, bin_)
        ok_all.append((m.get_name(), a.get_name(), aout, b.get_name(), bin_, ok))

    def scalar(name, val, x, y):
        n = node(E.MaterialExpressionScalarParameter, x, y)
        n.set_editor_property("parameter_name", name)
        n.set_editor_property("default_value", val)
        n.set_editor_property("group", "Umbra")
        return n

    def op(cls, a, aout, b, bout, x, y):
        n = node(cls, x, y)
        link(a, aout, n, "A")
        link(b, bout, n, "B")
        return n
    return node, link, scalar, op


def radial(node, link, scalar, op, density_def, x, y):
    """pow(saturate(1 - 2*|UV-0.5|), Density): gradiente radial feito com nós básicos."""
    tc = node(E.MaterialExpressionTextureCoordinate, x - 800, y)
    c = node(E.MaterialExpressionConstant2Vector, x - 800, y + 120)
    c.set_editor_property("r", 0.5)
    c.set_editor_property("g", 0.5)
    sub = op(E.MaterialExpressionSubtract, tc, "", c, "", x - 600, y)
    ln = node(E.MaterialExpressionLength, x - 450, y)
    link(sub, "", ln, "")
    two = node(E.MaterialExpressionConstant, x - 450, y + 120)
    two.set_editor_property("r", 2.0)
    d = op(E.MaterialExpressionMultiply, ln, "", two, "", x - 300, y)
    inv = node(E.MaterialExpressionOneMinus, x - 200, y)
    link(d, "", inv, "")
    sat = node(E.MaterialExpressionSaturate, x - 100, y)
    link(inv, "", sat, "")
    pw = node(E.MaterialExpressionPower, x, y)
    link(sat, "", pw, "Base")
    link(scalar("Density", density_def, x - 100, y + 150), "", pw, "Exp")
    return pw


# ---------- M_VFX_SoftDot ----------
m = get_mat("M_VFX_SoftDot")
m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
node, link, scalar, op = mk(m)
rg = radial(node, link, scalar, op, 3.0, -900, 0)
pc = node(E.MaterialExpressionParticleColor, -900, 300)
rgb = op(E.MaterialExpressionMultiply, pc, "RGB", rg, "", -600, 200)
a = op(E.MaterialExpressionMultiply, rgb, "", pc, "A", -400, 200)
fin = op(E.MaterialExpressionMultiply, a, "", scalar("Emissive", 2.0, -600, 400), "", -200, 200)
print("DOT", MEL.connect_material_property(fin, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR))
MEL.recompile_material(m)
unreal.EditorAssetLibrary.save_loaded_asset(m)

# ---------- M_VFX_SoftSmoke ----------
m = get_mat("M_VFX_SoftSmoke")
m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
node, link, scalar, op = mk(m)
rg = radial(node, link, scalar, op, 1.5, -1100, -400)
tc = node(E.MaterialExpressionTextureCoordinate, -1500, 300)
pr = node(E.MaterialExpressionParticleRandom, -1500, 450)
uvo = op(E.MaterialExpressionAdd, tc, "", pr, "", -1300, 350)
tex = node(E.MaterialExpressionTextureSampleParameter2D, -1100, 300)
tex.set_editor_property("parameter_name", "Mask")
tex.set_editor_property("group", "Umbra")
tex.set_editor_property("texture", unreal.load_asset(NOISE))
link(uvo, "", tex, "UVs")
blob = op(E.MaterialExpressionMultiply, rg, "", tex, "R", -800, 100)
pc = node(E.MaterialExpressionParticleColor, -800, 400)
op_ = op(E.MaterialExpressionMultiply, blob, "", pc, "A", -600, 150)
op2 = op(E.MaterialExpressionMultiply, op_, "", scalar("Opacity", 1.5, -800, 250), "", -400, 150)
sat = node(E.MaterialExpressionSaturate, -200, 150)
link(op2, "", sat, "")
df = node(E.MaterialExpressionDepthFade, -100, 300)
link(sat, "", df, "Opacity")
link(scalar("FadeDistance", 40.0, -300, 400), "", df, "FadeDistance")
print("SMOKE_E", MEL.connect_material_property(pc, "RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR))
print("SMOKE_O", MEL.connect_material_property(df, "", unreal.MaterialProperty.MP_OPACITY))
MEL.recompile_material(m)
unreal.EditorAssetLibrary.save_loaded_asset(m)

bad = [l for l in ok_all if not l[5]]
print("LINKS", len(ok_all), "FALHAS", bad)
