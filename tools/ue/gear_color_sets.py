# gear_color_sets.py — receita das cores por conjunto (só dados; usado pelo Blender e pelo editor UE)
#
# Conjuntos nível 50: Black = Fúria, Blue = Bastião, Purple = Gladiador, Green = Caçador.
#
# Classe nova: incluir em CLASSES e em BASE, depois rodar nesta ordem:
#   1) tools/blender/umbra_gear_color_icons.py   (ícones PNG; conferir as cores aqui antes de seguir)
#   2) tools/ue/import_gear_color_variants.py    (materiais + ícones no UE)
#
# Guia: docs_main/GUIA_VARIACAO_COR_EQUIPAMENTO_UE561.md
ART = "D:/UmbraArt/characters/"

CLASSES = {
  "martial": dict(
    name="Martial", short="Mart", tag="M", dir="MartialV2",
    blend=ART + "martial_m/martial_rig.blend", exp=ART + "martial_m/export",
    parts=["Chest", "Pants", "Skirt", "Gloves", "Boots", "Helmet"]),  # Helmet = faixa com joia (extras, 2026-12-21)
  "alchemist": dict(
    name="Alchemist", short="Alch", tag="M", dir="AlchemistV2",
    blend=ART + "alchemist_m/alchemist_rig.blend", exp=ART + "alchemist_m/export",
    parts=["Coat", "Pants", "Gloves", "Boots", "Belt", "Goggles"]),
  "barbarian": dict(
    name="Barbarian", short="Barb", tag="F", dir="BarbarianV2",
    blend=ART + "barbarian_f/v2/barbarian_rig.blend", exp=ART + "barbarian_f/export_v2",
    parts=["Chest", "Pants", "Gloves", "Boots", "Helmet"]),  # Helmet = elmo com chifres (extras, 2026-12-21)
  "darkmage": dict(
    name="DarkMage", short="Dark", tag="F", dir="DarkMageV2",
    blend=ART + "darkmage_f/darkmage_rig.blend", exp=ART + "darkmage_f/export",
    parts=["Chest", "Skirt", "Gloves", "Boots", "Helmet"]),  # Helmet = chapéu (extras, 2026-12-21)
  "templar": dict(
    name="Templar", short="Temp", tag="F", dir="TemplarV2",
    blend=ART + "templar_f/templar_rig.blend", exp=ART + "templar_f/export",
    two_sided=True,
    parts=["Chest", "Skirt", "Gloves", "Boots", "Helmet"]),  # Helmet = tiara alada (extras, 2026-12-21)
  "assassin": dict(
    name="Assassin", short="Assa", tag="M", dir="AssassinV2",
    blend=ART + "assassin_m/assassin_rig.blend", exp=ART + "assassin_m/export",
    parts=["Chest", "Skirt", "Pants", "Gloves", "Boots", "Hood"]),
}

# Cor do metal, matiz alvo (graus) e cor do tingimento do tecido
METAL = {"Blue": (.85, .88, .95), "Green": (.8, .45, .2), "Purple": (1., .7, .25), "Black": (.75, .05, .04)}
HUE = {"Blue": 223, "Green": 125, "Purple": 280}
TINT = {"Blue": (.2, .45, 1.3), "Green": (.28, .8, .32), "Purple": (.75, .25, 1.3)}

# Por classe ("*" = todas as peças): (matiz dominante da textura original em graus, força do tingimento)
BASE = {
  "martial": {"*": (0, 0)},
  "alchemist": {"*": (18, .35), "Coat": (105, .7)},
  "barbarian": {"*": (16, 0)},
  "darkmage": {"*": (283, 0), "Boots": (300, 0)},
}

# Brilho do preto: textura original mais clara pede valor menor
BLACK_BRIGHTNESS = {"martial": .6, "alchemist": .3, "barbarian": .18, "darkmage": .45}


def params(cls, part, color):
  """Parâmetros do M_Umbra_PBR_Master para uma peça numa cor."""
  if (cls, part) == ("martial", "Pants"):  # calça quase sem cor: só o tingimento funciona
    if color == "Black":
      return dict(Saturation=.3, Brightness=.8)
    cloth = {"Blue": (.35, .6, 1.6), "Green": (.35, 1.3, .45), "Purple": (1.1, .45, 1.6)}[color]
    return dict(Brightness=2.2, ClothTint=.7, ClothColor=cloth)

  if (cls, part) == ("darkmage", "Gloves"):  # couro preto sem metal no ORM: o tingimento só aparece nos detalhes
    return dict(Brightness=.75, ClothTint=.9, ClothColor=METAL[color])

  if cls == "assassin":  # pano cinza-escuro com friso vermelho e sem metal: matiz gira o friso, tingimento cobre o pano
    if color == "Black":  # o original já é preto com vermelho
      return dict(Brightness=.85)
    return {"Blue": dict(HueShift=.62, Brightness=1.25, ClothTint=.55, ClothColor=TINT["Blue"]),
            "Purple": dict(HueShift=.78, Brightness=1.2, ClothTint=.55, ClothColor=TINT["Purple"]),
            "Green": dict(HueShift=.35, Saturation=.9, Brightness=1.2, ClothTint=.55, ClothColor=TINT["Green"])}[color]

  if cls == "templar":  # quase tudo é metal: tingir 100% deixa a armadura de uma cor só, sem os frisos
    if color == "Black":  # aço escuro com capa, tabardo e couro vermelhos
      return dict(HueShift=.38, Brightness=.6, ClothTint=.5, ClothColor=(.7, .05, .05), MetalTint=.85,
                  MetalColor=(.24, .19, .2))
    if color == "Blue":
      return dict(Saturation=1.1, MetalTint=.9, MetalColor=METAL[color])
    # matiz muda o pano azul; a malha clara e o couro recebem só um pouco de tinta (mais que isso fica neon)
    return {"Purple": dict(HueShift=.15, ClothTint=.25, ClothColor=(.45, .2, .75), MetalTint=.95, MetalColor=(1., .63, .25)),
            "Green": dict(HueShift=.72, Brightness=.9, ClothTint=.4, ClothColor=(.17, .5, .2), MetalTint=.9,
                          MetalColor=METAL[color])}[color]

  metal = dict(MetalTint=1.0, MetalColor=METAL[color])
  if color == "Black":
    return dict(Saturation=.15, Brightness=BLACK_BRIGHTNESS.get(cls, .3), **metal)

  hue, tint = BASE[cls].get(part, BASE[cls]["*"])
  p = dict(HueShift=round(((HUE[color] - hue) % 360) / 360, 3), Saturation=.85, **metal)
  if cls == "barbarian":  # pelo fica neon com saturação alta
    p["Saturation"] = {"Blue": .65, "Green": .5, "Purple": .6}[color]
  if cls == "alchemist" and color != "Blue":
    p["Brightness"] = {"Green": .5, "Purple": .65}[color]
  if cls == "alchemist" and color == "Green":
    p["Saturation"] = .7
  if cls == "darkmage":  # base já é roxa e escura
    p["Saturation"] = {"Blue": 1., "Green": .75, "Purple": 1.}[color]
    if color == "Blue" and part != "Boots":  # sem isto o azul puxa para o verde
      p["HueShift"] = round(p["HueShift"] + .035, 3)
    p["Brightness"] = {"Blue": 1.2, "Green": 1., "Purple": 1.}[color]
  if tint:
    p.update(ClothTint=tint, ClothColor=TINT[color])
  return p
