# build_water_material.py — material de água corrente realista (roda DENTRO do UE).
#
# Cria em /Game/Environment/Water:
#   M_Umbra_WaterFlow                translúcido, iluminado por pixel; duas normais (T_Water_Normal) correndo no
#                                    sentido do rio (U da malha) e cor/opacidade pela profundidade (DepthFade)
#   MI_Umbra_WaterFlow               rios
#   MI_Umbra_WaterFlow_Corrompido    rio escuro avermelhado (Carne Negra)
#   MI_Umbra_Waterfall               cachoeira (rápida, clara, espumosa)
# Parâmetros: FlowSpeed, Tiling, ShallowColor, DeepColor, DepthFadeCm, OpacityShallow, OpacityDeep,
#             NormalStrength, Roughness, Specular.
#
#   exec(open("D:/UmbraServerV2/tools/ue/build_water_material.py", encoding="utf-8").read())
import unreal

DIR = "/Game/Environment/Water"
NORMAL_TEX = "/Game/Medieval_Sewer_Dungeon/Textures/T_Water_Normal"
MEL = unreal.MaterialEditingLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary


def get_or_create(name, cls, factory):
    path = f"{DIR}/{name}"
    if EAL.does_asset_exist(path):
        return unreal.load_asset(path)
    return AT.create_asset(name, DIR, cls, factory)


m = get_or_create("M_Umbra_WaterFlow", unreal.Material, unreal.MaterialFactoryNew())
MEL.delete_all_material_expressions(m)
m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
m.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
m.set_editor_property("two_sided", True)


def node(cls, x, y, **props):
    e = MEL.create_material_expression(m, cls, x, y)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


def scal(name, val, x, y):
    return node(unreal.MaterialExpressionScalarParameter, x, y, parameter_name=name, default_value=val, group="Agua")


def vec(name, rgb, x, y):
    return node(unreal.MaterialExpressionVectorParameter, x, y, parameter_name=name,
                default_value=unreal.LinearColor(*rgb, 1.0), group="Agua")


link = MEL.connect_material_expressions

tc = node(unreal.MaterialExpressionTextureCoordinate, -1600, 0)
tiling = scal("Tiling", 4.0, -1600, 120)
uv = node(unreal.MaterialExpressionMultiply, -1400, 40)
link(tc, "", uv, "A")
link(tiling, "", uv, "B")
uv2m = node(unreal.MaterialExpressionMultiply, -1400, 200, const_b=1.7)
link(uv, "", uv2m, "A")

speed = scal("FlowSpeed", 0.12, -1600, 320)
sp1 = node(unreal.MaterialExpressionAppendVector, -1400, 320)
link(speed, "", sp1, "A")
zero = node(unreal.MaterialExpressionConstant, -1600, 420, r=0.0)
link(zero, "", sp1, "B")
s2 = node(unreal.MaterialExpressionMultiply, -1400, 440, const_b=0.65)
link(speed, "", s2, "A")
sp2 = node(unreal.MaterialExpressionAppendVector, -1250, 440)
link(s2, "", sp2, "A")
side = node(unreal.MaterialExpressionConstant, -1400, 540, r=0.03)
link(side, "", sp2, "B")

pan1 = node(unreal.MaterialExpressionPanner, -1100, 40)
link(uv, "", pan1, "Coordinate")
link(sp1, "", pan1, "Speed")
pan2 = node(unreal.MaterialExpressionPanner, -1100, 240)
link(uv2m, "", pan2, "Coordinate")
link(sp2, "", pan2, "Speed")

tex = unreal.load_asset(NORMAL_TEX)
n1 = node(unreal.MaterialExpressionTextureSample, -850, 0, texture=tex, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
link(pan1, "", n1, "UVs")
n2 = node(unreal.MaterialExpressionTextureSample, -850, 260, texture=tex, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
link(pan2, "", n2, "UVs")
nadd = node(unreal.MaterialExpressionAdd, -600, 120)
link(n1, "RGB", nadd, "A")
link(n2, "RGB", nadd, "B")
nnorm = node(unreal.MaterialExpressionNormalize, -450, 120)
link(nadd, "", nnorm, "VectorInput")
flat = node(unreal.MaterialExpressionConstant3Vector, -450, 240, constant=unreal.LinearColor(0, 0, 1, 1))
nstr = scal("NormalStrength", 0.6, -450, 340)
nl = node(unreal.MaterialExpressionLinearInterpolate, -250, 160)
link(flat, "", nl, "A")
link(nnorm, "", nl, "B")
link(nstr, "", nl, "Alpha")

depth_cm = scal("DepthFadeCm", 250.0, -850, 560)
df = node(unreal.MaterialExpressionDepthFade, -600, 560)
link(depth_cm, "", df, "FadeDistance")
shallow = vec("ShallowColor", (0.10, 0.20, 0.18), -600, 700)
deep = vec("DeepColor", (0.015, 0.06, 0.08), -600, 820)
col = node(unreal.MaterialExpressionLinearInterpolate, -300, 700)
link(shallow, "", col, "A")
link(deep, "", col, "B")
link(df, "", col, "Alpha")
op_s = scal("OpacityShallow", 0.35, -600, 960)
op_d = scal("OpacityDeep", 0.88, -600, 1060)
op = node(unreal.MaterialExpressionLinearInterpolate, -300, 980)
link(op_s, "", op, "A")
link(op_d, "", op, "B")
link(df, "", op, "Alpha")
rough = scal("Roughness", 0.04, -300, 1150)
spec = scal("Specular", 0.6, -300, 1250)

MP = unreal.MaterialProperty
MEL.connect_material_property(col, "", MP.MP_BASE_COLOR)
MEL.connect_material_property(op, "", MP.MP_OPACITY)
MEL.connect_material_property(nl, "", MP.MP_NORMAL)
MEL.connect_material_property(rough, "", MP.MP_ROUGHNESS)
MEL.connect_material_property(spec, "", MP.MP_SPECULAR)
MEL.recompile_material(m)
EAL.save_loaded_asset(m)


def mi(name, scalars, vectors):
    inst = get_or_create(name, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    inst.set_editor_property("parent", m)
    for k, v in scalars.items():
        MEL.set_material_instance_scalar_parameter_value(inst, k, float(v))
    for k, v in vectors.items():
        MEL.set_material_instance_vector_parameter_value(inst, k, unreal.LinearColor(*v, 1.0))
    MEL.update_material_instance(inst)
    EAL.save_loaded_asset(inst)


mi("MI_Umbra_WaterFlow", {"FlowSpeed": 0.12, "Tiling": 4.0}, {})
mi("MI_Umbra_WaterFlow_Corrompido", {"FlowSpeed": 0.08, "Tiling": 4.0, "OpacityShallow": 0.55, "OpacityDeep": 0.92},
   {"ShallowColor": (0.45, 0.08, 0.05), "DeepColor": (0.20, 0.025, 0.02)})  # vermelho visível no chão escuro
mi("MI_Umbra_Waterfall", {"FlowSpeed": 1.4, "Tiling": 3.0, "OpacityShallow": 0.6, "OpacityDeep": 0.8, "NormalStrength": 0.9},
   {"ShallowColor": (0.55, 0.65, 0.66), "DeepColor": (0.30, 0.42, 0.45)})
print("[water] M_Umbra_WaterFlow + 3 MIs ok")
