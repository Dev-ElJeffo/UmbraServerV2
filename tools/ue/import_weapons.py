# import_weapons.py — importa as armas das classes, cria o material editável e as 4 cores das lendárias
#
# Rodar no editor (execute_python) ou sem janela (run_ue_headless.sh). Pode repetir: substitui malhas e recria as cores.
# Malhas: tools/blender/umbra_weapons.py -> D:/UmbraArt/weapons/export/*.fbx
# Para ajustar à mão: abrir os MI_Weapon_* em /Game/Models/weapons/Materials (cor, rugosidade, desgaste, brilho).
# Guia: docs_main/GUIA_ARMAS_E_ANIMACOES_UE561.md
import unreal

SRC = "D:/UmbraArt/weapons/export/"
ROOT = "/Game/Models/weapons/"
MAT = ROOT + "Materials/"
WEAPONS = {"Barbarian": ["Axe"], "DarkMage": ["Scythe"], "Alchemist": ["Mace"], "Assassin": ["Dagger"],
           "Templar": ["Sword", "Shield"], "Martial": ["Cestus_R", "Cestus_L"]}
SLOTS = ("Metal", "Trim", "Grip", "Glow")
# Cor da base (normais) e dos conjuntos: Black = Fúria, Blue = Bastião, Purple = Gladiador, Green = Caçador
COLOR = {
  "": dict(Metal=(.50, .51, .53), Trim=(.60, .40, .15), Grip=(.11, .055, .03), Glow=(.35, .7, 1.)),
  "Black": dict(Metal=(.075, .075, .085), Trim=(.45, .025, .02), Grip=(.025, .02, .02), Glow=(1., .07, .02)),
  "Blue": dict(Metal=(.50, .58, .74), Trim=(.82, .86, .93), Grip=(.025, .045, .14), Glow=(.12, .42, 1.)),
  "Purple": dict(Metal=(.30, .22, .40), Trim=(.95, .64, .22), Grip=(.07, .025, .12), Glow=(.55, .12, 1.)),
  "Green": dict(Metal=(.26, .33, .27), Trim=(.75, .40, .17), Grip=(.03, .065, .03), Glow=(.18, 1., .22)),
}
FINISH = {   # Metallic, Roughness, WearAmount, EdgeAmount, EmissiveStrength
  "Metal": (1., .34, .55, .8, 0.), "Trim": (1., .30, .45, 0., 0.), "Grip": (0., .72, .35, 0., 0.), "Glow": (0., .18, 0., 0., 6.)}
# Sockets do rastro (UmbraWeaponTrailComponent / aura "_Weapon") para lâmina fora do maior eixo: (TrailBase, TrailTip)
# no espaço local da malha. A importação recria as malhas, então eles são recriados aqui. Lendária vale para as 4 cores.
TRAIL_SOCKETS = {
  "SM_DarkMage_Scythe": ((95.0, -8.0, 0.0), (70.6, -73.2, 0.0)),
  "SM_DarkMage_Scythe_Legend": ((103.0, -8.0, 0.0), (73.6, -80.2, 0.0)),
}
EAL, MEL = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()


def import_meshes():
  tasks = []
  for cls, names in WEAPONS.items():
    for n in names:
      for suf in ("", "_Legend"):
        ui = unreal.FbxImportUI()
        for k, v in dict(automated_import_should_detect_type=False, mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH, import_mesh=True,
                         import_as_skeletal=False, import_materials=False, import_textures=False, import_animations=False).items():
          ui.set_editor_property(k, v)
        d = ui.get_editor_property("static_mesh_import_data")
        for k, v in dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False, convert_scene=True,
                         vertex_color_import_option=unreal.VertexColorImportOption.REPLACE,
                         normal_import_method=unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():
          d.set_editor_property(k, v)
        t = unreal.AssetImportTask()
        nm = f"SM_{cls}_{n}{suf}"
        for k, v in dict(filename=SRC + nm + ".fbx", destination_path=ROOT + cls, destination_name=nm, automated=True, replace_existing=True,
                         save=True, options=ui).items():
          t.set_editor_property(k, v)
        tasks.append(t)
  TOOLS.import_asset_tasks(tasks)


def build_master():
  """Cor de vértice do Blender: R = quina gasta, G = oclusão, B = fio de corte."""
  if EAL.does_asset_exist(MAT + "M_Umbra_Weapon"):
    return unreal.load_asset(MAT + "M_Umbra_Weapon")      # não sobrescreve ajustes feitos à mão
  m = TOOLS.create_asset("M_Umbra_Weapon", MAT[:-1], unreal.Material, unreal.MaterialFactoryNew())
  MP = unreal.MaterialProperty

  def node(cls, x, y, **kw):
    e = MEL.create_material_expression(m, cls, x, y)
    for k, v in kw.items():
      e.set_editor_property(k, v)
    return e

  def scalar(name, val, x, y, lo=0., hi=1., g="Superfície"):
    return node(unreal.MaterialExpressionScalarParameter, x, y, parameter_name=name, default_value=val, slider_min=lo, slider_max=hi, group=g)

  def color(name, val, x, y, g="Cor"):
    return node(unreal.MaterialExpressionVectorParameter, x, y, parameter_name=name, default_value=unreal.LinearColor(*val, 1), group=g)

  def link(a, ao, b, bi):
    assert MEL.connect_material_expressions(a, ao, b, bi), (a.get_name(), ao, b.get_name(), bi)

  def mul(a, ao, b, bo, x, y):
    e = node(unreal.MaterialExpressionMultiply, x, y)
    link(a, ao, e, "A")
    link(b, bo, e, "B")
    return e

  def lerp(a, ao, b, bo, al, alo, x, y):
    e = node(unreal.MaterialExpressionLinearInterpolate, x, y)
    link(a, ao, e, "A")
    link(b, bo, e, "B")
    link(al, alo, e, "Alpha")
    return e

  vc = node(unreal.MaterialExpressionVertexColor, -1500, 200)
  uv = node(unreal.MaterialExpressionTextureCoordinate, -1700, 700, u_tiling=3., v_tiling=3.)
  tx = node(unreal.MaterialExpressionTextureSampleParameter2D, -1500, 700, parameter_name="VariacaoTex", group="Superfície",
            texture=unreal.load_asset("/Engine/EngineMaterials/Good64x64TilingNoiseHighFreq"))
  link(uv, "", tx, "UVs")
  base, wearc, edgec = color("BaseColor", (.5, .5, .5), -1500, -500), color("WearColor", (.75, .74, .72), -1500, -300), color("EdgeColor", (.85, .86, .88), -1500, -100)
  wear, edge = mul(vc, "R", scalar("WearAmount", .5, -1500, 400), "", -1200, 200), mul(vc, "B", scalar("EdgeAmount", .8, -1500, 500), "", -1200, 350)
  c = lerp(lerp(base, "", wearc, "", wear, "", -900, -400), "", edgec, "", edge, "", -700, -300)
  one = node(unreal.MaterialExpressionConstant, -1200, 520, r=1.)
  ao = lerp(one, "", vc, "G", scalar("AOAmount", .8, -1500, 600), "", -900, 450)
  MEL.connect_material_property(mul(c, "", ao, "", -450, -200), "", MP.MP_BASE_COLOR)
  MEL.connect_material_property(ao, "", MP.MP_AMBIENT_OCCLUSION)
  MEL.connect_material_property(scalar("Metallic", 1., -700, 0), "", MP.MP_METALLIC)
  half = node(unreal.MaterialExpressionAdd, -1200, 720, const_b=-.5)
  link(tx, "R", half, "A")
  var = mul(half, "", scalar("RoughnessVariation", .2, -1500, 950), "", -1000, 720)
  ro = node(unreal.MaterialExpressionAdd, -800, 650)
  link(scalar("Roughness", .4, -1200, 850), "", ro, "A")
  link(var, "", ro, "B")
  polish = node(unreal.MaterialExpressionMultiply, -800, 800, const_b=-.14)
  link(edge, "", polish, "A")
  ro2 = node(unreal.MaterialExpressionAdd, -600, 700)
  link(ro, "", ro2, "A")
  link(polish, "", ro2, "B")
  sat = node(unreal.MaterialExpressionSaturate, -450, 700)
  link(ro2, "", sat, "")
  MEL.connect_material_property(sat, "", MP.MP_ROUGHNESS)
  em = mul(color("EmissiveColor", (0, 0, 0), -700, 300, "Brilho"), "", scalar("EmissiveStrength", 0., -700, 480, 0, 30, "Brilho"), "", -450, 350)
  MEL.connect_material_property(em, "", MP.MP_EMISSIVE_COLOR)
  MEL.recompile_material(m)
  EAL.save_loaded_asset(m)
  return m


def build_instances(master):
  out = {}
  for col, parts in COLOR.items():
    for sl in SLOTS:
      nm = f"MI_Weapon_{sl}" + (f"_{col}" if col else "")
      if EAL.does_asset_exist(MAT + nm):
        out[col, sl] = unreal.load_asset(MAT + nm)
        continue
      mi = TOOLS.create_asset(nm, MAT[:-1], unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
      MEL.set_material_instance_parent(mi, master)
      r, g, b = parts[sl]
      wear = tuple(min(1., x * 1.5 + .12) for x in (r, g, b))
      for p, v in (("BaseColor", (r, g, b)), ("WearColor", wear), ("EdgeColor", (.80, .82, .86) if col != "Black" else (.42, .42, .46)),
                   ("EmissiveColor", (r, g, b) if sl == "Glow" else (0, 0, 0))):
        MEL.set_material_instance_vector_parameter_value(mi, p, unreal.LinearColor(*v, 1))
      for p, v in zip(("Metallic", "Roughness", "WearAmount", "EdgeAmount", "EmissiveStrength"), FINISH[sl]):
        MEL.set_material_instance_scalar_parameter_value(mi, p, v)
      MEL.update_material_instance(mi)
      EAL.save_loaded_asset(mi)
      out[col, sl] = mi
  return out


def assign(path, mats, col):
  sm = unreal.load_asset(path)
  names = [str(s.get_editor_property("imported_material_slot_name")) for s in sm.get_editor_property("static_materials")]
  for i, n in enumerate(names):
    sl = next((s for s in SLOTS if n.startswith("MW_" + s)), None)
    assert sl, (path, names)
    sm.set_material(i, mats[col, sl])
  trail = TRAIL_SOCKETS.get(sm.get_name()[:-len("_" + col)] if col else sm.get_name())
  for sname, loc in zip(("TrailBase", "TrailTip"), trail or ()):
    s = sm.find_socket(sname)
    if s is None:
      s = unreal.StaticMeshSocket(sm)
      s.set_editor_property("socket_name", sname)
      sm.add_socket(s)
    s.set_editor_property("relative_location", unreal.Vector(*loc))
  EAL.save_loaded_asset(sm)
  b = sm.get_bounding_box()
  print(sm.get_name(), names, [round(v, 1) for v in (b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z)], sm.get_num_triangles(0))


def finish(mats):
  for cls, names in WEAPONS.items():
    for n in names:
      p = f"{ROOT}{cls}/SM_{cls}_{n}"
      assign(p, mats, "")
      assign(p + "_Legend", mats, "")
      for col in ("Black", "Blue", "Purple", "Green"):
        q = f"{p}_Legend_{col}"
        if EAL.does_asset_exist(q):
          EAL.delete_asset(q)
        EAL.duplicate_asset(p + "_Legend", q)
        assign(q, mats, col)


if __name__ == "__main__":
  step = globals().get("STEP", "all")
  if step in ("all", "mesh"):
    import_meshes()
  if step in ("all", "mat"):
    finish(build_instances(build_master()))
