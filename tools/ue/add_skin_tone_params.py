# add_skin_tone_params.py — tom de pele no M_Umbra_PBR_Master (UE 5.6.1)
#
# Rodar no editor (execute_python) com o PIE fechado. Idempotente: se SkinTone já existe, não faz nada.
# Insere, entre a cor final do mestre (depois dos tints de tecido/metal) e o Base Color:
#   máscara de pele  = R > G > B, croma (R-B)/R entre ~0,1 e ~0,9 e não muito escuro
#   tingido          = BC * SkinTone / SkinRef  (mantém o detalhe da textura)
#   Base Color       = lerp(BC, tingido, máscara * SkinToneAmount)
# SkinToneAmount = 0 por padrão: armaduras e tudo que usa o mestre ficam iguais até o C++ ligar (MID no corpo/cabeça).
# SkinRef = cor média da pele da textura (linear); ajuste por MI se o tom ficar puxado.
# Guia: docs_main/GUIA_COR_CABELO_PELE_UE561.md
import unreal

PATH = "/Game/Characters/Umbra/Materials/M_Umbra_PBR_Master"
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
MP = unreal.MaterialProperty


def run():
  m = unreal.load_asset(PATH)
  if "SkinTone" in [str(n) for n in MEL.get_vector_parameter_names(m)]:
    return "já tem SkinTone"
  src = MEL.get_material_property_input_node(m, MP.MP_BASE_COLOR)
  src_out = MEL.get_material_property_input_node_output_name(m, MP.MP_BASE_COLOR) or ""
  assert src, "Base Color sem entrada"
  X, Y = -700, 900  # área livre abaixo do grafo existente

  def node(cls, x, y, **kw):
    e = MEL.create_material_expression(m, cls, X + x, Y + y)
    for k, v in kw.items():
      e.set_editor_property(k, v)
    return e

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

  def sat(a, ao, x, y):
    e = node(unreal.MaterialExpressionSaturate, x, y)
    link(a, ao, e, "")
    return e

  def chan(c, x, y):
    e = node(unreal.MaterialExpressionComponentMask, x, y, r=(c == "r"), g=(c == "g"), b=(c == "b"), a=False)
    link(src, src_out, e, "")
    return e

  G = "Pele"
  tone = node(unreal.MaterialExpressionVectorParameter, 0, -300, parameter_name="SkinTone",
              default_value=unreal.LinearColor(.55, .32, .21, 1), group=G)
  ref = node(unreal.MaterialExpressionVectorParameter, 0, -100, parameter_name="SkinRef",
             default_value=unreal.LinearColor(.55, .32, .21, 1), group=G)
  amount = node(unreal.MaterialExpressionScalarParameter, 0, 100, parameter_name="SkinToneAmount",
                default_value=0., slider_min=0., slider_max=1., group=G)

  r, g, b = chan("r", 0, 300), chan("g", 0, 450), chan("b", 0, 600)
  # R > G > B (suave)
  rg = sat(op(unreal.MaterialExpressionMultiply, op(unreal.MaterialExpressionSubtract, r, "", 200, 300, g, ""), "", 350, 300,
              const_b=20.), "", 500, 300)
  gb = sat(op(unreal.MaterialExpressionMultiply, op(unreal.MaterialExpressionSubtract, g, "", 200, 450, b, ""), "", 350, 450,
              const_b=20.), "", 500, 450)
  # croma (R-B)/R dentro da faixa da pele
  chroma = op(unreal.MaterialExpressionDivide, op(unreal.MaterialExpressionSubtract, r, "", 200, 600, b, ""), "", 350, 600,
              op(unreal.MaterialExpressionAdd, r, "", 200, 750, const_b=.001), "")
  lo = sat(op(unreal.MaterialExpressionMultiply, op(unreal.MaterialExpressionSubtract, chroma, "", 500, 600, const_b=.1), "",
              650, 600, const_b=10.), "", 800, 600)
  hi_in = node(unreal.MaterialExpressionSubtract, 500, 750, const_a=.95)
  link(chroma, "", hi_in, "B")
  hi = sat(op(unreal.MaterialExpressionMultiply, hi_in, "", 650, 750, const_b=10.), "", 800, 750)
  # não muito escuro (cabelo/olhos/sombras pretas ficam fora)
  bright = sat(op(unreal.MaterialExpressionMultiply, op(unreal.MaterialExpressionSubtract, r, "", 200, 900, const_b=.02), "",
                  350, 900, const_b=20.), "", 500, 900)
  mask = op(unreal.MaterialExpressionMultiply,
            op(unreal.MaterialExpressionMultiply,
               op(unreal.MaterialExpressionMultiply, rg, "", 950, 400, gb, ""), "", 1100, 500,
               op(unreal.MaterialExpressionMultiply, lo, "", 950, 650, hi, ""), ""), "", 1250, 600,
            op(unreal.MaterialExpressionMultiply, bright, "", 950, 850, amount, ""), "")

  ratio = op(unreal.MaterialExpressionDivide, tone, "", 250, -200, ref, "")
  tinted = node(unreal.MaterialExpressionMultiply, 500, -100)
  link(src, src_out, tinted, "A")
  link(ratio, "", tinted, "B")
  final = node(unreal.MaterialExpressionLinearInterpolate, 1400, 0)
  link(src, src_out, final, "A")
  link(tinted, "", final, "B")
  link(mask, "", final, "Alpha")
  MEL.connect_material_property(final, "", MP.MP_BASE_COLOR)
  MEL.recompile_material(m)
  EAL.save_loaded_asset(m)
  return "SkinTone/SkinRef/SkinToneAmount adicionados"


print("[add_skin_tone_params]", run())
