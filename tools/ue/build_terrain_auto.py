# build_terrain_auto.py — material automático do terreno por Texture Arrays (roda DENTRO do UE via MCP).
#
# Etapa 1 (protótipo técnico):
#   "arrays"  importa as camadas empacotadas (T_<Set>_{BH,N,ARM}, de pack_terrain_layers.py) e monta
#             <auto.dir>/TA_Umbra_Terreno_{BH,N,ARM}: uma fatia por camada, na ordem de auto.camadas.
#   "proto"   material M_Umbra_TerrenoAuto_Proto + painel Teste_TerrenoAuto (120 m, 6x6 células) que mostra
#             cada fatia lida do array pelo índice; serve para conferir textura, normal, máscara e custo.
#   "report"  tamanho em memória dos arrays.
#
# Etapa 3 (material no landscape):
#   "mascaras"  importa as máscaras de tools/world/terrain_masks.py (BiomeIdx, BiomeMix, Caminhos, Paleta) em
#               <auto.dir>/Mascaras, com filtro/compressão certos (índice e paleta sem filtro, sem mip).
#   "material"  M_Umbra_LandscapeAuto + MI_Umbra_LandscapeAuto. O master NÃO está no landscape enquanto é
#               montado (recompilar o material do landscape com o grafo pela metade derrubou a iGPU).
#               Passe do RVT: chão (biomas A/B: base, base_baixa, encosta, detalhe, estrada, praia + fundo do
#               mar e leito de rio) num Custom HLSL que só lê as camadas com peso > 0.
#               Passe principal: lê o RVT e soma o paredão (biplanar, fora do RVT para não esticar na rocha).
#               Overrides (camadas No Weight-Blend): Ov_Grama, Ov_Terra, Ov_Rocha, Ov_Estrada forçam o PAPEL
#               (base, encosta, paredão, estrada) do bioma do lugar.
#               Paleta = 8 vetores por bioma na MI (painel de controle no editor; ver bloco "etapa 3: material").
#               Camadas livres Ov_Livre1..3 pintam a textura escolhida em "Livres_Texturas".
#   "paleta_json" grava o JSON (auto.paleta) na MI — SOBRESCREVE ajustes feitos à mão na MI.
#   "ler_mi"    traz os ajustes da MI de volta para o JSON (rode antes de mexer no JSON).
#   "aplicar"   põe a MI no landscape (reversível: a MI antiga continua em /Terrain/Materials). Não salva o level.
#   "sem_painel" apaga o painel Teste_TerrenoAuto.
#
# Uso (MCP execute_python, código inline):
#   UMBRA_AUTO_ARGS = {"steps": ["arrays", "proto", "report"]}
#   exec(open(r"D:/UmbraServerV2/tools/ue/build_terrain_auto.py", encoding="utf-8").read())
import json
import os

import unreal

CONFIG_PATH = r"D:/UmbraServerV2/tools/ue/terrain_biomes.json"
ARGS = globals().get("UMBRA_AUTO_ARGS", {}) or {}
STEPS = ARGS.get("steps", ["arrays", "proto", "report"])

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()

with open(CONFIG_PATH, encoding="utf-8") as _f:
    CFG = json.load(_f)
AUTO = CFG["auto"]
DIR = AUTO["dir"]
TEX_ROOT = f"{CFG['ue_root']}/Textures"
SLICES = AUTO["camadas"]
KINDS = ("BH", "N", "ARM")


def log(msg):
    print("[auto] " + msg)


def set_id(set_name):
    cat, num = set_name.rsplit(" ", 1)
    return cat.replace(" ", "_") + "_" + num


# ---------------------------------------------------------------- camadas (Texture2D fonte dos arrays)

def import_slice_texture(sid, kind):
    """Importa T_<sid>_<kind> no mesmo lugar do material antigo (reaproveita se já existe)."""
    dest = f"{TEX_ROOT}/{sid}"
    name = f"T_{sid}_{kind}"
    path = f"{dest}/{name}"
    if EAL.does_asset_exist(path):
        return unreal.load_asset(path)
    src = os.path.join(CFG["packed_root"], sid, f"{name}.png")
    if not os.path.isfile(src):
        raise RuntimeError(f"textura empacotada ausente: {src} (rode pack_terrain_layers.py)")
    task = unreal.AssetImportTask()
    task.filename = src
    task.destination_path = dest
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = False
    TOOLS.import_asset_tasks([task])
    tex = unreal.load_asset(path)
    if tex is None:
        raise RuntimeError(f"falha ao importar {src}")
    tex.set_editor_property("srgb", kind == "BH")
    tex.set_editor_property("compression_settings", {
        "BH": unreal.TextureCompressionSettings.TC_DEFAULT,
        "N": unreal.TextureCompressionSettings.TC_NORMALMAP,
        "ARM": unreal.TextureCompressionSettings.TC_MASKS}[kind])
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD)
    EAL.save_loaded_asset(tex)
    return tex


def png_size(path):
    with open(path, "rb") as f:
        head = f.read(24)
    return int.from_bytes(head[16:20], "big"), int.from_bytes(head[20:24], "big")


def array_settings(arr, kind):
    arr.set_editor_property("srgb", kind == "BH")
    arr.set_editor_property("compression_settings", {
        "BH": unreal.TextureCompressionSettings.TC_BC7,
        "N": unreal.TextureCompressionSettings.TC_NORMALMAP,
        "ARM": unreal.TextureCompressionSettings.TC_MASKS}[kind])
    arr.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD)
    arr.set_editor_property("max_texture_size", int(AUTO.get("array_max_px", 1024)))


def build_arrays():
    texs = {k: [] for k in KINDS}
    sizes = {}
    for s in SLICES:
        sid = set_id(s)
        for k in KINDS:
            t = import_slice_texture(sid, k)
            texs[k].append(t)
            # tamanho da FONTE (o PNG empacotado), não o construído: as fontes só do array são exibidas em 128 px
            sizes.setdefault(png_size(os.path.join(CFG["packed_root"], sid, f"T_{sid}_{k}.png")), []).append(f"{sid}_{k}")
    if len(sizes) != 1:
        raise RuntimeError("camadas com tamanhos diferentes (o array exige iguais): "
                           + "; ".join(f"{sz}: {v[:4]}" for sz, v in sizes.items()))
    log(f"{len(SLICES)} camadas, {list(sizes)[0]}")
    out = {}
    for k in KINDS:
        name = f"TA_Umbra_Terreno_{k}"
        path = f"{DIR}/{name}"
        # A fábrica da 5.6 não expõe InitialTextures ao Python: cria vazio e preenche SourceTextures
        # (o PostEditChange do set_editor_property reconstrói o array a partir das fontes).
        if EAL.does_asset_exist(path):
            arr = unreal.load_asset(path)
        else:
            arr = TOOLS.create_asset(name, DIR, unreal.Texture2DArray, unreal.Texture2DArrayFactory())
            if arr is None:
                raise RuntimeError(f"falha ao criar {path}")
        array_settings(arr, k)
        arr.set_editor_property("source_textures", texs[k])
        EAL.save_loaded_asset(arr)
        n = len(arr.get_editor_property("source_textures"))
        log(f"{name}: {n} fatias")
        out[k] = arr
    return out


def shrink_sources():
    """No editor, o array mantém as fontes (Texture2D 2K) carregadas na GPU: ~350 MB a mais na iGPU.
    As fontes que SÓ o array usa passam a ser exibidas em 128 px; os dados originais (Source) ficam
    intactos e o array é construído a partir deles. Fontes usadas por outro material não mudam."""
    small = 0
    kept = []
    for s in SLICES:
        sid = set_id(s)
        for k in KINDS:
            path = f"{TEX_ROOT}/{sid}/T_{sid}_{k}"
            refs = [str(r) for r in EAL.find_package_referencers_for_asset(path, load_assets_to_confirm=False)]
            if any("/TA_Umbra_Terreno_" not in r for r in refs):
                kept.append(f"T_{sid}_{k}")
                continue
            t = unreal.load_asset(path)
            if t.get_editor_property("max_texture_size") != 128:
                t.set_editor_property("max_texture_size", 128)
                EAL.save_loaded_asset(t)
            small += 1
    log(f"fontes só do array reduzidas a 128 px no editor: {small}; mantidas (usadas em outro lugar): {len(kept)}")


def load_arrays():
    return {k: unreal.load_asset(f"{DIR}/TA_Umbra_Terreno_{k}") for k in KINDS}


# ---------------------------------------------------------------- protótipo

def node(m, cls, x, y, **props):
    e = MEL.create_material_expression(m, cls, x, y)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


def link(a, a_out, b, b_in):
    if not MEL.connect_material_expressions(a, a_out, b, b_in):
        raise RuntimeError(f"falha ao ligar {a.get_class().get_name()}[{a_out}] -> {b.get_class().get_name()}"
                           f"[{b_in}]; entradas: {list(MEL.get_material_expression_input_names(b))}")


def build_proto(arrays):
    name = "M_Umbra_TerrenoAuto_Proto"
    path = f"{DIR}/{name}"
    m = unreal.load_asset(path) if EAL.does_asset_exist(path) else \
        TOOLS.create_asset(name, DIR, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    n = len(SLICES)
    cols = 6
    # índice da célula: UV da malha (0..1) em 6x6 -> floor(u*6) + floor(v*6)*6
    tc = node(m, unreal.MaterialExpressionTextureCoordinate, -1800, 0)
    cell = node(m, unreal.MaterialExpressionMultiply, -1600, 0, const_b=float(cols))
    link(tc, "", cell, "A")
    fl = node(m, unreal.MaterialExpressionFloor, -1450, 0)
    link(cell, "", fl, "")
    cu = node(m, unreal.MaterialExpressionComponentMask, -1300, -60, r=True, g=False, b=False, a=False)
    link(fl, "", cu, "")
    cv = node(m, unreal.MaterialExpressionComponentMask, -1300, 60, r=False, g=True, b=False, a=False)
    link(fl, "", cv, "")
    cv6 = node(m, unreal.MaterialExpressionMultiply, -1150, 60, const_b=float(cols))
    link(cv, "", cv6, "A")
    idx = node(m, unreal.MaterialExpressionAdd, -1000, 0)
    link(cu, "", idx, "A")
    link(cv6, "", idx, "B")
    idxc = node(m, unreal.MaterialExpressionMin, -850, 0, const_b=float(n - 1))
    link(idx, "", idxc, "A")
    # UV de mundo (ladrilho de 4 m) + índice na 3a coordenada
    wp = node(m, unreal.MaterialExpressionWorldPosition, -1800, 300)
    wxy = node(m, unreal.MaterialExpressionComponentMask, -1600, 300, r=True, g=True, b=False, a=False)
    link(wp, "", wxy, "")
    tile = node(m, unreal.MaterialExpressionScalarParameter, -1600, 420, parameter_name="TileCm", default_value=400.0)
    uv = node(m, unreal.MaterialExpressionDivide, -1400, 300)
    link(wxy, "", uv, "A")
    link(tile, "", uv, "B")
    uvw = node(m, unreal.MaterialExpressionAppendVector, -700, 200)
    link(uv, "", uvw, "A")
    link(idxc, "", uvw, "B")
    st = unreal.MaterialSamplerType
    samp = {}
    for i, (k, stype) in enumerate((("BH", st.SAMPLERTYPE_COLOR), ("N", st.SAMPLERTYPE_NORMAL),
                                    ("ARM", st.SAMPLERTYPE_MASKS))):
        e = node(m, unreal.MaterialExpressionTextureSampleParameter2DArray, -450, i * 260,
                 parameter_name=f"Array_{k}", texture=arrays[k], sampler_type=stype)
        link(uvw, "", e, "UVs")
        samp[k] = e
    ao = node(m, unreal.MaterialExpressionComponentMask, -150, 520, r=True, g=False, b=False, a=False)
    link(samp["ARM"], "RGB", ao, "")
    rough = node(m, unreal.MaterialExpressionComponentMask, -150, 620, r=False, g=True, b=False, a=False)
    link(samp["ARM"], "RGB", rough, "")
    MP = unreal.MaterialProperty
    MEL.connect_material_property(samp["BH"], "RGB", MP.MP_BASE_COLOR)
    MEL.connect_material_property(samp["N"], "RGB", MP.MP_NORMAL)
    MEL.connect_material_property(ao, "", MP.MP_AMBIENT_OCCLUSION)
    MEL.connect_material_property(rough, "", MP.MP_ROUGHNESS)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m)
    log(f"{name} compilado")
    return m


def place_panel(mat):
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for a in sub.get_all_level_actors():
        if a.get_actor_label() == "Teste_TerrenoAuto":
            sub.destroy_actor(a)
    ref = None
    for a in sub.get_all_level_actors():
        if a.get_actor_label().startswith("Guia_Cidade_"):
            ref = a
            break
    loc = ref.get_actor_location() if ref else unreal.Vector(0, 0, 0)
    loc = unreal.Vector(loc.x, loc.y, loc.z + 1500.0)
    plane = unreal.load_asset("/Engine/BasicShapes/Plane")
    act = sub.spawn_actor_from_object(plane, loc)
    act.set_actor_label("Teste_TerrenoAuto")
    act.set_actor_scale3d(unreal.Vector(120.0, 120.0, 1.0))
    act.tags = [unreal.Name("mcp.placement.ok")]
    comp = act.get_component_by_class(unreal.StaticMeshComponent)
    comp.set_material(0, mat)
    comp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    log(f"painel Teste_TerrenoAuto em {loc} (15 m acima de {ref.get_actor_label() if ref else 'origem'})")


def report(arrays):
    tot = 0
    for k, arr in arrays.items():
        b = arr.blueprint_get_memory_size()
        tot += b
        log(f"TA_Umbra_Terreno_{k}: {len(arr.get_editor_property('source_textures'))} fatias"
            f" (máx {arr.get_editor_property('max_texture_size')} px) = {b / 1048576:.1f} MB")
    log(f"total na GPU: {tot / 1048576:.1f} MB")


# ---------------------------------------------------------------- etapa 3: máscaras

MASK_DIR = f"{DIR}/Mascaras"
MASKS = {
    # nome: (sem filtro e sem mip?, compressão)
    "T_Umbra_BiomeIdx": (True, unreal.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP),
    "T_Umbra_Paleta": (True, unreal.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP),
    "T_Umbra_BiomeMix": (False, unreal.TextureCompressionSettings.TC_GRAYSCALE),
    "T_Umbra_Caminhos": (False, unreal.TextureCompressionSettings.TC_MASKS),
}


def import_masks():
    out = {}
    for name, (point, comp) in MASKS.items():
        src = os.path.join(AUTO["mascaras_dir"], f"{name}.png")
        if not os.path.isfile(src):
            raise RuntimeError(f"máscara ausente: {src} (rode tools/world/terrain_masks.py)")
        task = unreal.AssetImportTask()
        task.filename = src
        task.destination_path = MASK_DIR
        task.destination_name = name
        task.automated = True
        task.replace_existing = True
        task.save = False
        TOOLS.import_asset_tasks([task])
        t = unreal.load_asset(f"{MASK_DIR}/{name}")
        t.set_editor_property("srgb", False)
        t.set_editor_property("compression_settings", comp)
        t.set_editor_property("address_x", unreal.TextureAddress.TA_CLAMP)
        t.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP)
        t.set_editor_property("never_stream", True)
        t.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_TERRAIN_WEIGHTMAP)
        if point:
            t.set_editor_property("filter", unreal.TextureFilter.TF_NEAREST)
            t.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        EAL.save_loaded_asset(t)
        out[name] = t
    log(f"máscaras importadas em {MASK_DIR}")
    return out


def load_masks():
    return {n: unreal.load_asset(f"{MASK_DIR}/{n}") for n in MASKS}


# ---------------------------------------------------------------- etapa 3: material
#
# Painel de controle = parâmetros da MI_Umbra_LandscapeAuto, por bioma (grupo "Bioma N <nome>"), 8 vetores:
#   <B>_1_Camadas      R base, G encosta, B detalhe, A base_baixa        (número da textura, 0..35 — ver INDICES)
#   <B>_2_Escalas_cm   R base, G encosta, B detalhe, A base_baixa        (tamanho real de 1 repetição, cm)
#   <B>_3_Paredoes     R rocha A, G rocha B, B rocha C (estrato), A escala cm
#   <B>_4_Estradas     R estrada principal, G trilha, B praia, A escala cm
#   <B>_5_Regras_graus R encosta início, G encosta fim, B paredão início, A paredão fim
#   <B>_6_Altitude     R alt_m (abaixo: base_baixa; 0 = desliga), G suavidade m, B cobertura do detalhe 0..1,
#                      A tamanho das manchas de detalhe (m)
#   <B>_7_Tint_Chao    RGB multiplica base/encosta/detalhe
#   <B>_8_Tint_Paredao RGB multiplica as rochas, A = altura das faixas de estrato (m)
# Globais no grupo "Auto". O JSON (auto.paleta) só dá os valores iniciais; "ler_mi" traz a MI de volta para ele.

COLS = ("1_Camadas", "2_Escalas_cm", "3_Paredoes", "4_Estradas", "5_Regras_graus", "6_Altitude", "7_Tint_Chao",
        "8_Tint_Paredao")
COL_DESC = {
    "1_Camadas": "R base, G encosta, B detalhe, A base abaixo da altitude (número da textura)",
    "2_Escalas_cm": "R base, G encosta, B detalhe, A base baixa: tamanho real de 1 repetição (cm)",
    "3_Paredoes": "R rocha A, G rocha B (manchas), B rocha C (faixas de estrato), A escala (cm)",
    "4_Estradas": "R estrada principal, G trilha/rampa, B praia (número da textura), A escala (cm)",
    "5_Regras_graus": "R encosta começa, G encosta completa, B paredão começa, A paredão completo (graus)",
    "6_Altitude": "R altitude m acima do mar (abaixo usa a base baixa; 0 desliga), G suavidade m, "
                  "B cobertura do detalhe 0-1, A tamanho das manchas de detalhe (m)",
    "7_Tint_Chao": "multiplica a cor de base, encosta e detalhe (1,1,1 = original)",
    "8_Tint_Paredao": "RGB multiplica as rochas; A = altura das faixas de estrato (m)",
}


def indices_text():
    return "Texturas: " + ", ".join(f"{i} {s.replace('MS ', '')}" for i, s in enumerate(SLICES))


def palette_values(b):
    """Valores iniciais (JSON) dos 8 vetores de um bioma."""
    p = AUTO["paleta"][b]
    ix = SLICES.index
    base, sec, det = p["base"], p["sec"], p["detalhe"]
    baixa = p.get("base_baixa", base)
    par = p["paredao"]
    tb = p.get("tint_base", [1, 1, 1])
    tp = p.get("tint_paredao", [1, 1, 1])
    return {
        "1_Camadas": (ix(base[0]), ix(sec[0]), ix(det[0]), ix(baixa[0])),
        "2_Escalas_cm": (base[1], sec[1], det[1], baixa[1]),
        "3_Paredoes": (ix(par[0]), ix(p.get("paredao_b", par[0])), ix(p.get("paredao_c", par[0])), par[1]),
        "4_Estradas": (ix(p["estrada"]), ix(p.get("trilha", p["estrada"])), ix(p["praia"]), p.get("estrada_tile_cm", 400)),
        "5_Regras_graus": (p["sec_graus"][0], p["sec_graus"][1], p["paredao_graus"][0], p["paredao_graus"][1]),
        "6_Altitude": (p.get("alt_m", 0), p.get("alt_suave_m", 10), p.get("detalhe_cobertura", 0.25),
                       p.get("detalhe_escala_m", 60)),
        "7_Tint_Chao": (tb[0], tb[1], tb[2], 0.0),
        "8_Tint_Paredao": (tp[0], tp[1], tp[2], p.get("estrato_m", 12)),
    }


def param_name(bi, b, col):
    return f"{b}_{col}"


def arrays_hlsl(cols):
    lines = []
    for c in cols:
        ci = COLS.index(c) + 1
        items = ", ".join(f"B{i}C{ci}" for i in range(len(AUTO["biomas"])))
        lines.append(f"float4 PC{ci}[8] = {{ {items} }};")
    return "\n".join(lines) + "\n"


# Chão (passe do RVT). Papéis: 0 base, 1 base_baixa, 2 encosta, 3 detalhe, 4 estrada, 5 trilha, 6 praia,
# 7 base na 2a escala girada (quebra a repetição). Só lê as camadas com peso > 0.
HLSL_CHAO = r"""
#define LERPW(I, A) { float a_ = saturate(A); [unroll] for (int j_ = 0; j_ < 8; j_++) w[j_] *= (1.0 - a_); w[I] += a_; }
float2 uvm = (WP.xy - Origin) / SizeCm;
int2 pm = clamp(int2(uvm * 1024.0), int2(0, 0), int2(1023, 1023));
float4 bi = BiomeIdx.Load(int3(pm, 0));
float mixB = BiomeMix.SampleLevel(BiomeMixSampler, uvm, 0).r;
float3 cam = Caminhos.SampleLevel(CaminhosSampler, uvm, 0).rgb;
float hm = (WP.z - SeaCm) / 100.0;
float deg = degrees(acos(saturate(VN.z)));
float2 dX = ddx(WP.xy);
float2 dY = ddy(WP.xy);
float4 nM = Noise.SampleGrad(NoiseSampler, WP.xy / 6000.0, dX / 6000.0, dY / 6000.0);
float nE = Noise.SampleGrad(NoiseSampler, WP.xy / 900.0, dX / 900.0, dY / 900.0).b;
float roadM = smoothstep(0.40, 0.60, cam.r + (nE - 0.5) * BordaRuido);
float trilM = smoothstep(0.40, 0.60, cam.b + (nE - 0.5) * BordaRuido);
float shoulder = saturate(max(cam.r, cam.b) * 3.0) * (1.0 - max(roadM, trilM));
float wDeep = 1.0 - smoothstep(-4.0, 0.0, hm);
float wWet = smoothstep(0.25, 0.6, cam.g) * (1.0 - wDeep);
float sBio = (1.0 - wDeep) * (1.0 - wWet);
int bio[2] = { (int)round(bi.r * 255.0), (int)round(bi.g * 255.0) };
float bw[2] = { (1.0 - mixB) * sBio, mixB * sBio };
float2 ca = float2(0.7986, 0.6018);
float3 col = 0;
float2 nxy = 0;
float rough = 0;
float wsum = 0;
[unroll] for (int k = 0; k < 2; k++)
{
    if (bw[k] < 0.002) continue;
    int r = clamp(bio[k], 0, 7);
    float4 c1 = PC1[r];
    float4 c2 = PC2[r];
    float4 c4 = PC4[r];
    float4 c5 = PC5[r];
    float4 c6 = PC6[r];
    float4 c7 = PC7[r];
    float ids[8] = { c1.x, c1.w, c1.y, c1.z, c4.x, c4.y, c4.z, c1.x };
    float tl[8] = { c2.x, c2.w, c2.y, c2.z, c4.w, c4.w, 400.0, c2.x * 2.3 };
    float w[8] = { 1, 0, 0, 0, 0, 0, 0, 0 };
    if (c6.x > 0.0)
    {
        float wa = smoothstep(c6.x - max(c6.y, 1.0), c6.x + max(c6.y, 1.0), hm);
        w[0] = wa; w[1] = 1.0 - wa;
    }
    float a7 = smoothstep(0.3, 0.7, nM.g) * 0.5;
    w[7] = w[0] * a7; w[0] *= 1.0 - a7;
    float esc = max(c6.w, 10.0) * 800.0;
    float nz = Noise.SampleGrad(NoiseSampler, WP.xy / esc, dX / esc, dY / esc).g;
    float thr = 1.0 - c6.z;
    LERPW(3, smoothstep(thr - DetSuave, thr + DetSuave, nz) * DetForca);
    LERPW(2, smoothstep(c5.x, c5.y, deg));
    LERPW(2, shoulder * Acostamento);
    LERPW(5, trilM);
    LERPW(4, roadM);
    LERPW(5, roadM * smoothstep(0.55, 0.8, nM.b) * EstradaVar);
    LERPW(6, 1.0 - smoothstep(PraiaM, PraiaM + PraiaSuaveM, hm));
    LERPW(0, Ov.x);
    LERPW(2, Ov.y);
    LERPW(4, Ov.w);
    [unroll] for (int i = 0; i < 8; i++)
    {
        float wi = w[i] * bw[k];
        if (wi < 0.003) continue;
        float t = max(tl[i], 50.0);
        float2 p = WP.xy;
        float2 gx = dX;
        float2 gy = dY;
        if (i == 7)
        {
            p = float2(p.x * ca.x - p.y * ca.y, p.x * ca.y + p.y * ca.x);
            gx = float2(gx.x * ca.x - gx.y * ca.y, gx.x * ca.y + gx.y * ca.x);
            gy = float2(gy.x * ca.x - gy.y * ca.y, gy.x * ca.y + gy.y * ca.x);
        }
        float3 u3 = float3(p / t, ids[i]);
        float3 c = TaBH.SampleGrad(TaBHSampler, u3, gx / t, gy / t).rgb;
        float2 nn = TaN.SampleGrad(TaNSampler, u3, gx / t, gy / t).rg * 2.0 - 1.0;
        float2 ar = TaARM.SampleGrad(TaARMSampler, u3, gx / t, gy / t).rg;
        float3 tint = (i < 4 || i == 7) ? c7.rgb : float3(1, 1, 1);
        col += c * tint * lerp(1.0, ar.x, 0.7) * wi;
        nxy += nn * wi;
        rough += ar.y * wi;
        wsum += wi;
    }
}
float gIds[2] = { FundoIdx, LeitoIdx };
float gW[2] = { wDeep, wWet };
[unroll] for (int g = 0; g < 2; g++)
{
    if (gW[g] < 0.003) continue;
    float3 u3 = float3(WP.xy / 400.0, gIds[g]);
    float3 c = TaBH.SampleGrad(TaBHSampler, u3, dX / 400.0, dY / 400.0).rgb;
    float2 nn = TaN.SampleGrad(TaNSampler, u3, dX / 400.0, dY / 400.0).rg * 2.0 - 1.0;
    float2 ar = TaARM.SampleGrad(TaARMSampler, u3, dX / 400.0, dY / 400.0).rg;
    col += c * lerp(1.0, ar.x, 0.7) * gW[g];
    nxy += nn * gW[g];
    rough += ar.y * gW[g];
    wsum += gW[g];
}
wsum = max(wsum, 1e-4);
col /= wsum;
nxy /= wsum;
rough /= wsum;
float lw[3] = { Livre.x, Livre.y, Livre.z };
float li[3] = { LivreIdx.x, LivreIdx.y, LivreIdx.z };
float lt[3] = { LivreTile.x, LivreTile.y, LivreTile.z };
[unroll] for (int q = 0; q < 3; q++)
{
    if (lw[q] < 0.003) continue;
    float t = max(lt[q], 50.0);
    float3 u3 = float3(WP.xy / t, li[q]);
    float3 c = TaBH.SampleGrad(TaBHSampler, u3, dX / t, dY / t).rgb;
    float2 nn = TaN.SampleGrad(TaNSampler, u3, dX / t, dY / t).rg * 2.0 - 1.0;
    float2 ar = TaARM.SampleGrad(TaARMSampler, u3, dX / t, dY / t).rg;
    float a = saturate(lw[q]);
    col = lerp(col, c * lerp(1.0, ar.x, 0.7), a);
    nxy = lerp(nxy, nn, a);
    rough = lerp(rough, ar.y, a);
}
col *= lerp(1.0 - MacroForca, 1.0 + MacroForca, nM.r);
NormalTS = normalize(float3(nxy * NormalStrength, 1.0));
Rough = rough;
return col;
"""

# Paredão (passe principal), por cima do RVT. Até 3 rochas por bioma: A e B em manchas grandes, C em faixas de
# estrato pela altura; cada uma com escala e rotação próprias. Projeção biplanar/triplanar pelos planos com peso.
HLSL_PAREDAO = r"""
float2 uvm = (WP.xy - Origin) / SizeCm;
int2 pm = clamp(int2(uvm * 1024.0), int2(0, 0), int2(1023, 1023));
float4 bi = BiomeIdx.Load(int3(pm, 0));
float mixB = BiomeMix.SampleLevel(BiomeMixSampler, uvm, 0).r;
float3 cam = Caminhos.SampleLevel(CaminhosSampler, uvm, 0).rgb;
float3 dWX = ddx(WP);
float3 dWY = ddy(WP);
float jit = Noise.SampleLevel(NoiseSampler, WP.xy / 1500.0, 0).b;
float deg = degrees(acos(saturate(VN.z))) + (jit - 0.5) * SlopeJitter;
int bio[2] = { clamp((int)round(bi.r * 255.0), 0, 7), clamp((int)round(bi.g * 255.0), 0, 7) };
float bw[2] = { 1.0 - mixB, mixB };
float alpha = 0;
[unroll] for (int k = 0; k < 2; k++)
{
    float4 c5 = PC5[bio[k]];
    alpha += bw[k] * smoothstep(c5.z, c5.w, deg);
}
float sup = max(max(Ov.x, Ov.y), max(Ov.w, max(cam.r, cam.b)));
sup = max(sup, max(Livre.x, max(Livre.y, Livre.z)));
alpha *= 1.0 - saturate(sup);
alpha = max(alpha, Ov.z);
OutN = RvtN;
OutR = RvtR;
if (alpha < 0.003) return RvtCol;
float3 bp = pow(abs(VN), 4.0);
bp /= (bp.x + bp.y + bp.z);
float macroM = max(ParedaoMacroM, 5.0) * 300.0;
float nA = Noise.SampleLevel(NoiseSampler, WP.xy / macroM, 0).r;
float nV = Noise.SampleLevel(NoiseSampler, WP.yx / (macroM * 0.6), 0).g;
float nB = Noise.SampleLevel(NoiseSampler, (WP.xy + WP.z * 0.7) / 2500.0, 0).g;
float ssc[3] = { 1.0, 1.37, 0.83 };
float2 rot[3] = { float2(1.0, 0.0), float2(0.866, 0.5), float2(0.94, -0.342) };
float3 col = 0;
float3 pert = 0;
float rough = 0;
float wsum = 0;
[unroll] for (int k2 = 0; k2 < 2; k2++)
{
    if (bw[k2] < 0.002) continue;
    float4 c3 = PC3[bio[k2]];
    float4 c8 = PC8[bio[k2]];
    float wB = smoothstep(0.38, 0.62, nA) * (abs(c3.y - c3.x) > 0.5 ? 1.0 : 0.0);
    float s = frac(WP.z / max(c8.w * 100.0, 100.0) + nB * 0.8);
    float wC = smoothstep(0.62, 0.76, s) * (1.0 - smoothstep(0.9, 1.0, s)) * (abs(c3.z - c3.x) > 0.5 ? 1.0 : 0.0);
    float sw[3] = { (1.0 - wB) * (1.0 - wC), wB * (1.0 - wC), wC };
    float sid[3] = { c3.x, c3.y, c3.z };
    [unroll] for (int q = 0; q < 3; q++)
    {
        float wq = sw[q] * bw[k2];
        if (wq < 0.02) continue;
        float t = max(c3.w, 50.0) * ssc[q];
        float2 ro = rot[q];
        float2 uvs[3] = { WP.yz, WP.xz, WP.xy };
        float2 gxs[3] = { dWX.yz, dWX.xz, dWX.xy };
        float2 gys[3] = { dWY.yz, dWY.xz, dWY.xy };
        [unroll] for (int p = 0; p < 3; p++)
        {
            float wp = bp[p] * wq;
            if (wp < 0.02) continue;
            float2 uv = float2(uvs[p].x * ro.x - uvs[p].y * ro.y, uvs[p].x * ro.y + uvs[p].y * ro.x) / t;
            float2 gx = float2(gxs[p].x * ro.x - gxs[p].y * ro.y, gxs[p].x * ro.y + gxs[p].y * ro.x) / t;
            float2 gy = float2(gys[p].x * ro.x - gys[p].y * ro.y, gys[p].x * ro.y + gys[p].y * ro.x) / t;
            float3 u3 = float3(uv, sid[q]);
            float3 c = TaBH.SampleGrad(TaBHSampler, u3, gx, gy).rgb;
            float2 nn = TaN.SampleGrad(TaNSampler, u3, gx, gy).rg * 2.0 - 1.0;
            float2 ar = TaARM.SampleGrad(TaARMSampler, u3, gx, gy).rg;
            col += c * c8.rgb * lerp(1.0, ar.x, 0.8) * wp;
            pert += (p == 0 ? float3(0, nn.x, -nn.y) : (p == 1 ? float3(nn.x, 0, -nn.y) : float3(nn.x, nn.y, 0))) * wp;
            rough += ar.y * wp;
            wsum += wp;
        }
    }
}
wsum = max(wsum, 1e-4);
col = col / wsum * lerp(1.0 - MacroForca * 1.5, 1.0 + MacroForca * 1.5, nV);
float3 nCl = normalize(VN + pert / wsum * NormalStrength);
OutN = normalize(lerp(RvtN, nCl, alpha));
OutR = lerp(RvtR, rough / wsum, alpha);
return lerp(RvtCol, col, alpha);
"""


def fresh_material(path, name):
    full = f"{path}/{name}"
    m = unreal.load_asset(full) if EAL.does_asset_exist(full) else \
        TOOLS.create_asset(name, path, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    prefix = m.get_path_name() + ":"
    for e in [e for e in unreal.ObjectIterator(unreal.MaterialExpression) if e.get_path_name().startswith(prefix)]:
        MEL.delete_material_expression(m, e)
    return m


def custom(m, x, y, code, out_type, inputs, extra_outputs, desc):
    c = node(m, unreal.MaterialExpressionCustom, x, y)
    c.set_editor_property("description", desc)
    c.set_editor_property("output_type", out_type)
    ins = []
    for n in inputs:
        i = unreal.CustomInput()
        i.set_editor_property("input_name", n)
        ins.append(i)
    c.set_editor_property("inputs", ins)
    outs = []
    for n, t in extra_outputs:
        o = unreal.CustomOutput()
        o.set_editor_property("output_name", n)
        o.set_editor_property("output_type", t)
        outs.append(o)
    c.set_editor_property("additional_outputs", outs)
    c.set_editor_property("code", code)
    return c


def landscape_frame():
    """Origem (canto) e lado do landscape em cm, lidos do ator."""
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    land = [a for a in sub.get_all_level_actors() if isinstance(a, unreal.Landscape)][0]
    origin, extent = land.get_actor_bounds(False)
    return land, unreal.Vector2D(origin.x - extent.x, origin.y - extent.y), float(extent.x * 2.0)


OV = ("Ov_Grama", "Ov_Terra", "Ov_Rocha", "Ov_Estrada")
LIVRES = ("Ov_Livre1", "Ov_Livre2", "Ov_Livre3")
MI_PATH = f"{DIR}/MI_Umbra_LandscapeAuto"


def build_material(arrays, masks):
    rvt = unreal.load_asset(f"{CFG['ue_root']}/RVT/RVT_Umbra_Landscape")
    if rvt is None:
        raise RuntimeError("RVT_Umbra_Landscape não existe")
    noise = unreal.load_asset(f"{TEX_ROOT}/_Shared/T_Umbra_TerrainNoise")
    land, org, size = landscape_frame()
    # O landscape NÃO pode estar com este master enquanto o grafo é refeito (recompilação pela metade em todos os
    # componentes derrubou a iGPU): solta, refaz e liga de novo no fim.
    attached = False
    cur = land.get_editor_property("landscape_material")
    if cur is None or cur.get_path_name().startswith(MI_PATH):
        # sem material = sobra de uma montagem que falhou no meio: religa no fim também
        if cur is not None:
            land.set_editor_property("landscape_material", None)
            log("landscape solto do material durante a montagem")
        attached = True
    m = fresh_material(DIR, "M_Umbra_LandscapeAuto")
    m.set_editor_property("tangent_space_normal", False)
    F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3
    F1 = unreal.CustomMaterialOutputType.CMOT_FLOAT1
    R = AUTO["regras"]

    def scal(name, val, x, y, group="00 Auto", desc=""):
        return node(m, unreal.MaterialExpressionScalarParameter, x, y, parameter_name=name,
                    default_value=float(val), group=group, desc=desc)

    def vec(name, v, x, y, group, desc=""):
        return node(m, unreal.MaterialExpressionVectorParameter, x, y, parameter_name=name,
                    default_value=unreal.LinearColor(*[float(a) for a in v]), group=group, desc=desc)

    def texobj(tex, x, y):
        return node(m, unreal.MaterialExpressionTextureObject, x, y, texture=tex)

    src = {}
    src["WP"] = node(m, unreal.MaterialExpressionWorldPosition, -3000, -400)
    src["VN"] = node(m, unreal.MaterialExpressionVertexNormalWS, -3000, -300)
    org_n = vec("LandscapeOrigin", (org.x, org.y, 0, 0), -3200, -200, "99 Sistema")
    org2 = node(m, unreal.MaterialExpressionComponentMask, -3000, -200, r=True, g=True, b=False, a=False)
    link(org_n, "", org2, "")
    src["Origin"] = org2
    src["SizeCm"] = scal("LandscapeSizeCm", size, -3200, -100, "99 Sistema")
    for i, (k, t) in enumerate((("TaBH", arrays["BH"]), ("TaN", arrays["N"]), ("TaARM", arrays["ARM"]),
                                ("BiomeIdx", masks["T_Umbra_BiomeIdx"]), ("BiomeMix", masks["T_Umbra_BiomeMix"]),
                                ("Caminhos", masks["T_Umbra_Caminhos"]), ("Noise", noise))):
        src[k] = texobj(t, -3200, i * 120)
    idx_txt = indices_text()
    g = [("SeaCm", "NivelMarCm", CFG["defaults"]["depth_start"] + 300.0, "Altura do mar (cm, mundo)"),
         ("PraiaM", "PraiaM", R["praia_m"], "Praia até esta altura acima do mar (m)"),
         ("PraiaSuaveM", "PraiaSuaveM", R["praia_suave_m"], "Transição da praia (m)"),
         ("DetForca", "DetalheForca", R["detalhe_forca"], "Força das manchas de detalhe (0-1)"),
         ("DetSuave", "DetalheSuave", R["detalhe_suave"], "Borda das manchas de detalhe (maior = mais suave)"),
         ("NormalStrength", "NormalForca", 1.0, "Relevo das texturas"),
         ("FundoIdx", "FundoMarIdx", SLICES.index(AUTO["fundo_mar"]), "Textura do fundo do mar. " + idx_txt),
         ("LeitoIdx", "LeitoRioIdx", SLICES.index(AUTO["leito_rio"]), "Textura do leito dos rios. " + idx_txt),
         ("SlopeJitter", "ParedaoRuidoGraus", 6.0, "Irregularidade da borda da rocha (graus)"),
         ("BordaRuido", "EstradaBordaRuido", R["estrada_borda_ruido"], "Irregularidade da borda das estradas"),
         ("Acostamento", "EstradaAcostamento", R["acostamento_forca"], "Terra gasta dos lados da estrada (0-1)"),
         ("EstradaVar", "EstradaVariacao", R["estrada_variacao"], "Manchas de trilha no meio da estrada principal"),
         ("MacroForca", "VariacaoMacro", R["macro_forca"], "Variação grande de brilho (quebra a repetição)"),
         ("ParedaoMacroM", "ParedaoManchasM", R["paredao_macro_m"], "Tamanho das manchas rocha A/B (m)")]
    for i, (pin, name, val, desc) in enumerate(g):
        src[pin] = scal(name, val, -3500, -400 + i * 90, "00 Auto", desc)
    src["LivreIdx"] = vec("Livres_Texturas", (0, 0, 0, 0), -3500, 1000, "01 Camadas livres",
                          "R Ov_Livre1, G Ov_Livre2, B Ov_Livre3 (número da textura). " + idx_txt)
    src["LivreTile"] = vec("Livres_Escalas_cm", (400, 400, 400, 0), -3500, 1100, "01 Camadas livres",
                           "R/G/B: tamanho de 1 repetição das camadas livres (cm)")

    def layers4(names, x, y):
        nodes = [node(m, unreal.MaterialExpressionLandscapeLayerSample, x, y + i * 110, parameter_name=n,
                      preview_weight=0.0) for i, n in enumerate(names)]
        a = node(m, unreal.MaterialExpressionAppendVector, x + 200, y)
        link(nodes[0], "", a, "A")
        link(nodes[1], "", a, "B")
        b = node(m, unreal.MaterialExpressionAppendVector, x + 350, y + 50)
        link(a, "", b, "A")
        link(nodes[2], "", b, "B")
        if len(nodes) == 4:
            c = node(m, unreal.MaterialExpressionAppendVector, x + 500, y + 100)
            link(b, "", c, "A")
            link(nodes[3], "", c, "B")
            return c
        return b
    src["Ov"] = layers4(OV, -3500, 1300)
    src["Livre"] = layers4(LIVRES, -3500, 1800)

    # 8 vetores por bioma (painel de controle)
    for bi, b in enumerate(AUTO["biomas"]):
        vals = palette_values(b)
        for ci, col in enumerate(COLS):
            pv = vec(param_name(bi, b, col), vals[col], -4400 - ci * 300, bi * 140,
                     f"{bi + 1:02d} Bioma {b}", COL_DESC[col] + (". " + idx_txt if ci in (0, 2, 3) else ""))
            # float4: o VectorParameter só sai com RGB (3) ou canais soltos -> RGB + A
            ap = node(m, unreal.MaterialExpressionAppendVector, -4250 - ci * 300, bi * 140)
            link(pv, "", ap, "A")
            link(pv, "A", ap, "B")
            src[f"B{bi}C{ci + 1}"] = ap

    def pin_of(n):
        # (os vetores por bioma já chegam como float4 pelo AppendVector)
        return ""

    def bio_inputs(cis):
        return [f"B{bi}C{ci}" for ci in cis for bi in range(len(AUTO["biomas"]))]

    chao_in = ["WP", "VN", "Origin", "SizeCm", "TaBH", "TaN", "TaARM", "BiomeIdx", "BiomeMix", "Caminhos", "Noise",
               "Ov", "Livre", "LivreIdx", "LivreTile", "SeaCm", "PraiaM", "PraiaSuaveM", "DetForca", "DetSuave",
               "NormalStrength", "FundoIdx", "LeitoIdx", "BordaRuido", "Acostamento", "EstradaVar", "MacroForca"] \
        + bio_inputs((1, 2, 4, 5, 6, 7))
    code = arrays_hlsl(("1_Camadas", "2_Escalas_cm", "4_Estradas", "5_Regras_graus", "6_Altitude", "7_Tint_Chao")) + HLSL_CHAO
    chao = custom(m, -2200, -300, code, F3, chao_in, [("NormalTS", F3), ("Rough", F1)], "Chao (RVT)")
    for n in chao_in:
        link(src[n], pin_of(n), chao, n)
    to_ws = node(m, unreal.MaterialExpressionTransform, -1900, -200,
                 transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_TANGENT,
                 transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    link(chao, "NormalTS", to_ws, "")
    rvt_out = node(m, unreal.MaterialExpressionRuntimeVirtualTextureOutput, -1600, -300)
    link(chao, "", rvt_out, "BaseColor")
    link(to_ws, "", rvt_out, "Normal")
    link(chao, "Rough", rvt_out, "Roughness")
    vts = node(m, unreal.MaterialExpressionRuntimeVirtualTextureSample, -1900, 300)
    vts.set_editor_property("virtual_texture", rvt)
    vts.set_editor_property("material_type", rvt.get_editor_property("material_type"))
    par_in = ["WP", "VN", "Origin", "SizeCm", "TaBH", "TaN", "TaARM", "BiomeIdx", "BiomeMix", "Caminhos", "Noise",
              "Ov", "Livre", "NormalStrength", "SlopeJitter", "MacroForca", "ParedaoMacroM", "RvtCol", "RvtN", "RvtR"] \
        + bio_inputs((3, 5, 8))
    src2 = dict(src, RvtCol=(vts, "BaseColor"), RvtN=(vts, "Normal"), RvtR=(vts, "Roughness"))
    code = arrays_hlsl(("3_Paredoes", "5_Regras_graus", "8_Tint_Paredao")) + HLSL_PAREDAO
    par = custom(m, -1300, 300, code, F3, par_in, [("OutN", F3), ("OutR", F1)], "Paredao + RVT")
    for n in par_in:
        s = src2[n]
        if isinstance(s, tuple):
            link(s[0], s[1], par, n)
        else:
            link(s, pin_of(n), par, n)
    MP = unreal.MaterialProperty
    MEL.connect_material_property(par, "", MP.MP_BASE_COLOR)
    MEL.connect_material_property(par, "OutN", MP.MP_NORMAL)
    MEL.connect_material_property(par, "OutR", MP.MP_ROUGHNESS)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m)
    new_mi = not EAL.does_asset_exist(MI_PATH)
    mi = TOOLS.create_asset("MI_Umbra_LandscapeAuto", DIR, unreal.MaterialInstanceConstant,
                            unreal.MaterialInstanceConstantFactoryNew()) if new_mi else unreal.load_asset(MI_PATH)
    mi.set_editor_property("parent", m)
    MEL.update_material_instance(mi)
    EAL.save_loaded_asset(mi)
    if attached:
        land.set_editor_property("landscape_material", mi)
        log("landscape ligado de novo na MI")
    log(f"M_Umbra_LandscapeAuto + MI compilados ({len(chao_in)} entradas no chão, {len(par_in)} no paredão)")
    return mi


def push_palette_to_mi():
    """{"steps": ["paleta_json"]}: grava os valores do JSON na MI (SOBRESCREVE ajustes feitos à mão)."""
    mi = unreal.load_asset(MI_PATH)
    for bi, b in enumerate(AUTO["biomas"]):
        for col, v in palette_values(b).items():
            MEL.set_material_instance_vector_parameter_value(mi, param_name(bi, b, col), unreal.LinearColor(*[float(a) for a in v]))
    MEL.update_material_instance(mi)
    EAL.save_loaded_asset(mi)
    log("paleta do JSON gravada na MI")


def read_mi_to_json():
    """{"steps": ["ler_mi"]}: traz os parâmetros da MI (ajustes feitos no editor) de volta para auto.paleta."""
    mi = unreal.load_asset(MI_PATH)
    nm = lambda f: SLICES[int(round(f))] if 0 <= int(round(f)) < len(SLICES) else SLICES[0]  # noqa: E731
    for bi, b in enumerate(AUTO["biomas"]):
        v = {col: MEL.get_material_instance_vector_parameter_value(mi, param_name(bi, b, col)) for col in COLS}
        p = AUTO["paleta"][b]
        c1, c2, c3, c4, c5, c6, c7, c8 = (v[c] for c in COLS)
        p["base"] = [nm(c1.r), round(c2.r)]
        p["sec"] = [nm(c1.g), round(c2.g)]
        p["detalhe"] = [nm(c1.b), round(c2.b)]
        p["base_baixa"] = [nm(c1.a), round(c2.a)]
        p["paredao"] = [nm(c3.r), round(c3.a)]
        p["paredao_b"], p["paredao_c"] = nm(c3.g), nm(c3.b)
        p["estrada"], p["trilha"], p["praia"], p["estrada_tile_cm"] = nm(c4.r), nm(c4.g), nm(c4.b), round(c4.a)
        p["sec_graus"], p["paredao_graus"] = [round(c5.r, 1), round(c5.g, 1)], [round(c5.b, 1), round(c5.a, 1)]
        p["alt_m"], p["alt_suave_m"] = round(c6.r, 1), round(c6.g, 1)
        p["detalhe_cobertura"], p["detalhe_escala_m"] = round(c6.b, 3), round(c6.a, 1)
        p["tint_base"] = [round(c7.r, 3), round(c7.g, 3), round(c7.b, 3)]
        p["tint_paredao"] = [round(c8.r, 3), round(c8.g, 3), round(c8.b, 3)]
        p["estrato_m"] = round(c8.a, 1)
    with open(CONFIG_PATH, "w", encoding="utf-8", newline="\n") as f:
        json.dump(CFG, f, ensure_ascii=False, indent=2)
        f.write("\n")
    log("MI -> terrain_biomes.json (auto.paleta)")


def apply_material():
    land, _, _ = landscape_frame()
    mi = unreal.load_asset(f"{DIR}/MI_Umbra_LandscapeAuto")
    old = land.get_editor_property("landscape_material")
    land.set_editor_property("landscape_material", mi)
    log(f"landscape: {old.get_name() if old else None} -> {mi.get_name()} (salve o level depois de conferir)")


def remove_panel():
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    n = 0
    for a in sub.get_all_level_actors():
        if a.get_actor_label() == "Teste_TerrenoAuto":
            sub.destroy_actor(a)
            n += 1
    log(f"painel de teste removido ({n})")


def main():
    if "ler_mi" in STEPS:
        read_mi_to_json()
        return
    if any(s in STEPS for s in ("mascaras", "material", "aplicar", "sem_painel", "paleta_json")):
        masks = import_masks() if "mascaras" in STEPS else load_masks()
        if "material" in STEPS:
            build_material(load_arrays(), masks)
        if "paleta_json" in STEPS:
            push_palette_to_mi()
        if "aplicar" in STEPS:
            apply_material()
        if "sem_painel" in STEPS:
            remove_panel()
        return
    arrays = build_arrays() if "arrays" in STEPS else load_arrays()
    if "arrays" in STEPS or "shrink" in STEPS:
        shrink_sources()
    if "proto" in STEPS:
        place_panel(build_proto(arrays))
    if "report" in STEPS:
        report(arrays)


main()
