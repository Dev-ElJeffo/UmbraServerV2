# make_hair_material.py — material mestre de cabelo de cor única (M_Umbra_Hair) + instâncias de cor (UE 5.6.1)
#
# Rodar no editor (execute_python) com o PIE fechado. Não sobrescreve o mestre se ele já existir (ajustes à mão ficam).
# A cor de vértice R do cabelo (HairGrad, gravada no Blender: 0 = raiz, 1 = ponta) escurece a raiz e clareia a ponta.
# Em runtime o C++ cria um MID e troca só HairColor (cor escolhida na criação do personagem).
# Guia: docs_main/GUIA_COR_CABELO_PELE_UE561.md
import unreal

DEST = "/Game/Characters/Umbra/Hair"
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
# Cores prontas (linear). O jogador pode escolher qualquer cor; estas são as do seletor e dos bots.
PRESETS = {
  "Preto": (.010, .008, .007), "CastanhoEscuro": (.035, .019, .010), "Castanho": (.085, .045, .022),
  "Loiro": (.42, .29, .13), "Platinado": (.62, .56, .44), "Ruivo": (.26, .065, .022),
  "Branco": (.72, .72, .70), "Grisalho": (.28, .28, .28), "Azul": (.03, .08, .32), "Roxo": (.16, .04, .28),
}


def build_master():
  path = f"{DEST}/M_Umbra_Hair"
  if EAL.does_asset_exist(path):
    return unreal.load_asset(path)
  m = TOOLS.create_asset("M_Umbra_Hair", DEST, unreal.Material, unreal.MaterialFactoryNew())
  MP = unreal.MaterialProperty

  def node(cls, x, y, **kw):
    e = MEL.create_material_expression(m, cls, x, y)
    for k, v in kw.items():
      e.set_editor_property(k, v)
    return e

  def scalar(name, val, x, y, lo=0., hi=1., g="Cabelo"):
    return node(unreal.MaterialExpressionScalarParameter, x, y, parameter_name=name, default_value=val,
                slider_min=lo, slider_max=hi, group=g)

  def link(a, ao, b, bi):
    assert MEL.connect_material_expressions(a, ao, b, bi), (a.get_name(), ao, b.get_name(), bi)

  def op(cls, a, ao, x, y, b=None, bo="", const_b=None):
    e = node(cls, x, y)
    link(a, ao, e, "A")
    if b is not None:
      link(b, bo, e, "B")
    elif const_b is not None:
      e.set_editor_property("const_b", const_b)
    return e

  def one(cls, a, ao, x, y):
    e = node(cls, x, y)
    link(a, ao, e, "")
    return e

  vc = node(unreal.MaterialExpressionVertexColor, -1600, 0)
  color = node(unreal.MaterialExpressionVectorParameter, -1600, -400, parameter_name="HairColor",
               default_value=unreal.LinearColor(.085, .045, .022, 1), group="Cabelo")
  root_len = scalar("RootLength", .35, -1600, 250, .05, 1.)
  root_dark = scalar("RootDarken", .35, -1600, 400)
  tip = scalar("TipLighten", .15, -1600, 550)
  sheen = scalar("SheenAmount", .25, -1600, 700)
  rough = scalar("Roughness", .45, -400, 400, g="Superfície")
  spec = scalar("Specular", .35, -400, 550, g="Superfície")

  # raiz: 1 no couro cabeludo, 0 depois de RootLength
  root = one(unreal.MaterialExpressionOneMinus,
             one(unreal.MaterialExpressionSaturate, op(unreal.MaterialExpressionDivide, vc, "R", -1350, 100, root_len, ""), "",
                 -1200, 100), "", -1050, 100)
  dark = node(unreal.MaterialExpressionLinearInterpolate, -900, 150, const_a=1.)
  link(root_dark, "", dark, "B")
  link(root, "", dark, "Alpha")
  # ponta: últimos 30% clareiam até TipLighten
  tipm = one(unreal.MaterialExpressionSaturate,
             op(unreal.MaterialExpressionMultiply, op(unreal.MaterialExpressionSubtract, vc, "R", -1350, 350, const_b=.7), "",
                -1200, 350, const_b=3.33), "", -1050, 350)
  tipf = op(unreal.MaterialExpressionAdd, op(unreal.MaterialExpressionMultiply, tipm, "", -900, 400, tip, ""), "", -750, 400,
            const_b=1.)
  # brilho na borda (sheen falso, sem custo de textura)
  fres = node(unreal.MaterialExpressionFresnel, -1350, 650, exponent=3.)
  shf = op(unreal.MaterialExpressionAdd, op(unreal.MaterialExpressionMultiply, fres, "", -1200, 650, sheen, ""), "", -1050, 650,
           const_b=1.)
  c1 = op(unreal.MaterialExpressionMultiply, color, "", -700, -300, dark, "")
  c2 = op(unreal.MaterialExpressionMultiply, c1, "", -550, -200, tipf, "")
  c3 = op(unreal.MaterialExpressionMultiply, c2, "", -400, -100, shf, "")
  MEL.connect_material_property(c3, "", MP.MP_BASE_COLOR)
  MEL.connect_material_property(rough, "", MP.MP_ROUGHNESS)
  MEL.connect_material_property(spec, "", MP.MP_SPECULAR)
  m.set_editor_property("two_sided", True)  # mechas finas: as duas faces
  # sem isto o UE troca pelo material padrão (cinza) em malha esquelética e a cor escolhida não aparece
  m.set_editor_property("used_with_skeletal_mesh", True)
  MEL.recompile_material(m)
  EAL.save_loaded_asset(m)
  return m


def build_presets(master):
  out = []
  for nm, rgb in PRESETS.items():
    path = f"{DEST}/MI_Hair_{nm}"
    mi = unreal.load_asset(path) if EAL.does_asset_exist(path) else \
      TOOLS.create_asset(f"MI_Hair_{nm}", DEST, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, master)
    MEL.set_material_instance_vector_parameter_value(mi, "HairColor", unreal.LinearColor(*rgb, 1))
    MEL.update_material_instance(mi)
    EAL.save_loaded_asset(mi)
    out.append(nm)
  return out


print("[make_hair_material]", build_master().get_path_name(), build_presets(build_master()))
