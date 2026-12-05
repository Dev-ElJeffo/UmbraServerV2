# gen_world.py — gera o relevo e a pintura do mundo (Arraxis / Umbra Eternum) a partir do mapa.
#
# Entrada:  tools/world/world_layout.json  (regiões, cordilheiras, cidades, estradas, rios...)
#           tools/ue/terrain_biomes.json   (quais camadas existem no material)
#           o mapa de referência (map_image do layout)
# Saída (out_dir do layout):
#   heightmap_<res>.png              16 bits, escala Z do layout (nível do mar = 32768)
#   weight/<Camada>.png              8 bits por camada, soma = 255 em todo pixel (sem terreno "sem pintura")
#   preview/*.png + relatorio.json   para conferir antes de importar no UE
#
# Tudo roda na CPU (numpy + Pillow); o UE só importa o resultado. Trabalha numa grade "macro" de 4 m
# e sobe para a resolução cheia só no fim, com detalhe fino no heightmap.
#
#   py tools/world/gen_world.py --preview   (só grade macro + previews, ~1 min)
#   py tools/world/gen_world.py             (tudo, inclusive heightmap/weightmaps em resolução cheia)
#
# Modos (world_layout.json -> mode): "base" (relevo macro suave para esculpir), "paint" (só weightmaps a partir
# do relevo esculpido exportado do UE) e "procedural" (o gerador antigo, completo).
import json
import math
import os
import sys
import time

import numpy as np
from PIL import Image, ImageDraw

Image.MAX_IMAGE_PIXELS = None

HERE = os.path.dirname(os.path.abspath(__file__))
LAYOUT_PATH = os.path.join(HERE, "world_layout.json")
BIOMES_PATH = os.path.normpath(os.path.join(HERE, "..", "ue", "terrain_biomes.json"))
PREVIEW_ONLY = "--preview" in sys.argv
STEP = 4.0  # metros por pixel da grade macro
T0 = time.time()


def log(msg):
    print(f"[world {time.time() - T0:6.1f}s] {msg}", flush=True)


with open(LAYOUT_PATH, encoding="utf-8") as f:
    L = json.load(f)
with open(BIOMES_PATH, encoding="utf-8") as f:
    BCFG = json.load(f)

RES = int(L["landscape"]["resolution"])
SIZE = float(RES - 1)                      # lado do landscape em metros (escala XY 100)
MR = int(SIZE / STEP) + 1                  # lado da grade macro
COMP_Q = int(L["landscape"]["component_quads"])
NCOMP = int(round(SIZE / COMP_Q))
SCALE_Z = float(L["landscape"]["scale_z"])
MAX_LAYERS = int(L["landscape"]["max_layers_per_component"])
SEED = int(L["seed"])
CX, CY = L["map_to_world"]["center_px"]
MPP = float(L["map_to_world"]["meters_per_px"])
OUT = L["out_dir"]
os.makedirs(os.path.join(OUT, "preview"), exist_ok=True)

# Camadas que existem no material (biomas ligados, papéis ligados).
LAYERS_AVAILABLE = []
for b in BCFG["biomes"]:
    if not b.get("enabled", True):
        continue
    for role, v in b["layers"].items():
        if isinstance(v, dict) and v.get("enabled") is False:
            continue
        LAYERS_AVAILABLE.append(f"{b['id']}_{role}")


# ---------------------------------------------------------------- utilitários

def px2m(p):
    return ((p[0] - CX) * MPP + SIZE / 2.0, (p[1] - CY) * MPP + SIZE / 2.0)


def smooth(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def _hash(ix, iy, seed):
    h = (ix * 374761393 + iy * 668265263 + seed * 1442695041) & 0xFFFFFFFF
    h = ((h ^ (h >> 13)) * 1274126177) & 0xFFFFFFFF
    h = h ^ (h >> 16)
    return h.astype(np.float32) * np.float32(1.0 / 4294967295.0)


def vnoise(x, y, scale, seed):
    fx = x / scale
    fy = y / scale
    ix = np.floor(fx)
    iy = np.floor(fy)
    tx = (fx - ix).astype(np.float32)
    ty = (fy - iy).astype(np.float32)
    tx = tx * tx * (3 - 2 * tx)
    ty = ty * ty * (3 - 2 * ty)
    ix = ix.astype(np.int64)
    iy = iy.astype(np.int64)
    a = _hash(ix, iy, seed)
    b = _hash(ix + 1, iy, seed)
    c = _hash(ix, iy + 1, seed)
    d = _hash(ix + 1, iy + 1, seed)
    return a + (b - a) * tx + (c - a) * ty + (a - b - c + d) * tx * ty


def fbm(x, y, scale, seed, octaves=5, gain=0.5):
    tot = 0.0
    amp = 1.0
    norm = 0.0
    for o in range(octaves):
        tot = tot + vnoise(x, y, scale / (2 ** o), seed + o * 101) * amp
        norm += amp
        amp *= gain
    return tot / norm


def ridged(x, y, scale, seed, octaves=6):
    tot = 0.0
    amp = 1.0
    norm = 0.0
    w = 1.0
    for o in range(octaves):
        n = 1.0 - np.abs(vnoise(x, y, scale / (2 ** o), seed + o * 131) * 2.0 - 1.0)
        n = n * n * w
        w = np.clip(n * 2.0, 0.0, 1.0)
        tot = tot + n * amp
        norm += amp
        amp *= 0.5
    return tot / norm


def gblur(a, sigma):
    """Blur gaussiano por FFT (o Pillow não desfoca float). Borda replicada."""
    if sigma <= 0.5:
        return a.astype(np.float32)
    pad = int(3 * sigma) + 1
    p = np.pad(a.astype(np.float32), pad, mode="edge")
    fy = np.fft.fftfreq(p.shape[0])[:, None]
    fx = np.fft.rfftfreq(p.shape[1])[None, :]
    g = np.exp(-2.0 * (math.pi ** 2) * (sigma ** 2) * (fx ** 2 + fy ** 2))
    r = np.fft.irfft2(np.fft.rfft2(p) * g, s=p.shape)
    return r[pad:-pad, pad:-pad].astype(np.float32)


def sample(img, u, v):
    """Amostra bilinear de img (H×W) nas coordenadas de pixel u (x), v (y)."""
    h, w = img.shape
    u = np.clip(u, 0, w - 1.001)
    v = np.clip(v, 0, h - 1.001)
    i0 = np.floor(u).astype(np.int32)
    j0 = np.floor(v).astype(np.int32)
    fu = (u - i0).astype(np.float32)
    fv = (v - j0).astype(np.float32)
    a = img[j0, i0]
    b = img[j0, i0 + 1]
    c = img[j0 + 1, i0]
    d = img[j0 + 1, i0 + 1]
    return (a * (1 - fu) + b * fu) * (1 - fv) + (c * (1 - fu) + d * fu) * fv


def dist_polyline(X, Y, pts_m):
    """Distância (m) de cada ponto até a polilinha + parâmetro ao longo dela (0..1)."""
    best = np.full(X.shape, 1e9, np.float32)
    along = np.zeros(X.shape, np.float32)
    seg_len = [math.dist(pts_m[i], pts_m[i + 1]) for i in range(len(pts_m) - 1)]
    total = max(sum(seg_len), 1e-3)
    acc = 0.0
    for i in range(len(pts_m) - 1):
        (ax, ay), (bx, by) = pts_m[i], pts_m[i + 1]
        dx, dy = bx - ax, by - ay
        ll = max(dx * dx + dy * dy, 1e-6)
        t = np.clip(((X - ax) * dx + (Y - ay) * dy) / ll, 0, 1)
        d = np.hypot(X - (ax + t * dx), Y - (ay + t * dy))
        m = d < best
        best = np.where(m, d, best)
        along = np.where(m, (acc + t * seg_len[i]) / total, along)
        acc += seg_len[i]
    return best, along


def quantile_threshold(field, mask, coverage):
    vals = field[mask]
    if vals.size == 0:
        return 1.0
    sub = vals[:: max(1, vals.size // 200000)]
    return float(np.quantile(sub, 1.0 - coverage))


# ---------------------------------------------------------------- grade macro

log(f"landscape {RES}² ({SIZE / 1000:.2f} km), grade macro {MR}² ({STEP:.0f} m), {NCOMP}² componentes")
xs = np.arange(MR, dtype=np.float32) * STEP
X, Y = np.meshgrid(xs, xs)


def world_to_px(x, y):
    return (x - SIZE / 2.0) / MPP + CX, (y - SIZE / 2.0) / MPP + CY


# ---------------------------------------------------------------- terra × mar

def build_map_land_mask():
    LC = L["land"]
    im = Image.open(L["map_image"]).convert("RGB")
    a = np.asarray(im).astype(np.float32)
    R, G, B = a[..., 0], a[..., 1], a[..., 2]
    score = ((R + G) / 2 - 1.1 * B + 0.15 * (R + G + B) / 3) * 2
    score = gblur(score, 3)
    m0 = (score > LC["color_threshold"]).astype(np.float32)
    # Closing (dilata e erode): fecha canais finos pintados de azul (rios, brasões das cidades) que ligariam
    # o interior ao mar; depois do flood fill eles viram terra.
    cp = float(LC.get("closing_px", 0))
    if cp > 0:
        m0 = (gblur(m0, cp) > 0.2).astype(np.float32)
        m0 = (gblur(m0, cp) > 0.8).astype(np.float32)
    img = Image.fromarray((m0 * 255).astype(np.uint8))
    d = ImageDraw.Draw(img)
    # Cidades e platôs sempre em terra firme.
    for p in L["plateaus"]["list"]:
        (cx_, cy_), r = p["c"], p["r_m"] / MPP + 6
        d.ellipse([cx_ - r, cy_ - r, cx_ + r, cy_ + r], fill=255)
    for r in LC.get("cut_rects", []):
        d.rectangle(r, fill=0)
    for poly in LC.get("cut_polys", []):
        d.polygon([tuple(p) for p in poly], fill=0)
    # Fecha buracos: tudo que o mar (a partir do canto) não alcança é terra (montanhas cinza, lagos pintados).
    img.putpixel((0, 0), 0)
    ImageDraw.floodfill(img, (0, 0), 128)
    arr = np.asarray(img).copy()
    sea_frac = float((arr == 128).mean())
    if sea_frac < 0.3:
        log(f"AVISO: o mar alcançado pelo flood fill é só {sea_frac:.0%} do mapa (moldura fechada?)")
    arr[arr == 0] = 255
    arr[arr == 128] = 0
    img = Image.fromarray(arr)
    d = ImageDraw.Draw(img)
    for f in LC.get("fill_polys", []):
        d.polygon([tuple(p) for p in f["pts"]], fill=255)
    for c in LC.get("fill_circles", []):
        (cx, cy), r = c["c"], c["r"]
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=255)
    m = np.asarray(img).astype(np.float32) / 255.0
    bd = int(LC.get("border_px", 14))
    m[:bd, :] = 0
    m[-bd:, :] = 0
    m[:, :bd] = 0
    m[:, -bd:] = 0
    # Ilhotas: fica só a terra com massa suficiente em volta (centro de ilha de raio r tem blur ≈ 1 − e^(−r²/2σ²)).
    mass = gblur(m, float(LC.get("islet_sigma_px", 8)))
    m = m * (mass > float(LC.get("islet_keep", 0.3)))
    soft = gblur(m, 1.5)
    return soft


log("terra × mar a partir do mapa")
map_land = build_map_land_mask()
warp = L["land"]["coast_warp_m"]
wx = X + (fbm(X, Y, 260, SEED + 1, 5) - 0.5) * 5 * warp
wy = Y + (fbm(X, Y, 260, SEED + 2, 5) - 0.5) * 5 * warp
u, v = world_to_px(wx, wy)
mh_, mw_ = map_land.shape
inside_map = (u >= 0) & (u < mw_ - 1) & (v >= 0) & (v < mh_ - 1)
land = (sample(map_land, u, v) > 0.5) & inside_map
land = gblur(land.astype(np.float32), 3.0) > 0.5  # tira serrilhado e pontinhos do ruído da costa
del wx, wy, u, v


def signed_coast_distance(land_b):
    """Distância aproximada (m) até a costa: + em terra, − no mar. Inverte o blur de um degrau
    (logística ≈ normal) em duas escalas para ilhas pequenas não virarem mar."""
    lf = land_b.astype(np.float32)
    out = []
    for sigma_px in (8.0, 60.0):
        c = np.clip(gblur(lf, sigma_px), 1e-4, 1 - 1e-4)
        out.append(np.log(c / (1 - c)) / 1.702 * sigma_px * STEP)
    d_small, d_big = out
    on_land = np.maximum(np.maximum(d_small, d_big), 0.5)
    on_sea = np.minimum(np.minimum(d_small, d_big), -0.5)
    return np.where(land_b, on_land, on_sea).astype(np.float32)


log("distância da costa")
dcoast = signed_coast_distance(land)

# ---------------------------------------------------------------- biomas por semente

log("regiões (sementes)")
BS = L["biome_seeds"]
seed_biomes = sorted({s["biome"] for s in BS["seeds"]})
wxb = X + (fbm(X, Y, 1100, SEED + 11, 4) - 0.5) * 5 * BS["warp_m"]
wyb = Y + (fbm(X, Y, 1100, SEED + 12, 4) - 0.5) * 5 * BS["warp_m"]
dmin = {b: np.full(X.shape, 1e9, np.float32) for b in seed_biomes}
for s in BS["seeds"]:
    sx, sy = px2m(s["p"])
    d = np.hypot(wxb - sx, wyb - sy) / float(s.get("r", 1.0))
    dmin[s["biome"]] = np.minimum(dmin[s["biome"]], d)
del wxb, wyb
dall = np.minimum.reduce([dmin[b] for b in seed_biomes])
T = BS["border_m"] / 2.0
W = {b: np.exp(-(dmin[b] - dall) / T).astype(np.float32) for b in seed_biomes}
tot = sum(W.values())
for b in seed_biomes:
    W[b] /= tot
del dmin, dall, tot

# ---------------------------------------------------------------- relevo

BASE = L.get("mode") == "base"
PAINT = L.get("mode") == "paint"
if PAINT:
    # Modo paint: NÃO mexe no relevo. Lê o relevo esculpido (export_heightmap do landscape) e gera só os
    # weightmaps, guiados por ele: topo/plano = Base da região, encosta média = Sec, pé de paredão = Solo,
    # alto = grama de montanha e neve, costa nova = praia, fundo do mar = areia. Paredão = rocha automática
    # do material (não é camada).
    PT = L["paint"]
    SEA_L = float(L.get("sea_level_m", 0.0))
    log(f"modo paint: pintura a partir do relevo esculpido (mar em {SEA_L} m)")
    raw = np.fromfile(PT["heightmap"], "<u2").reshape(RES, RES)
    k_ = int(STEP)
    h = ((raw[::k_, ::k_][:MR, :MR].astype(np.float32) - 32768) * SCALE_Z / 12800.0) - SEA_L
    del raw
    land = h > 0
    dcoast = signed_coast_distance(land)
    gy_s, gx_s = np.gradient(gblur(h, 1.0), STEP)
    slope = np.hypot(gx_s, gy_s)
    del gy_s, gx_s
    detail = np.zeros(X.shape, np.float32)
    ROAD_PATHS = []
    for lk in L["lakes"]:
        cx_, cy_ = px2m(lk["c"])
        rx, ry = lk["r_px"][0] * MPP, lk["r_px"][1] * MPP
        lk["_xy_m"] = (cx_, cy_)
        lk["_r_m"] = (rx, ry)
        lk["_surface_m"] = lk.get("surface_abs_m", 0.0)

    if PT.get("zonas"):
        # Bioma da textura por ZONA (tools/world/zones.json -> pintura), com transição de transicao_m na fronteira.
        # Substitui as sementes do mapa antigo (que deixavam o deserto da Z06 invadir Aldran, por exemplo).
        sys.path.insert(0, HERE)
        import sculpt_zones as _sz
        zi8 = _sz.zone_index((1017, 1017))
        zi4 = np.repeat(np.repeat(zi8, 2, 0), 2, 1)
        zi4 = np.pad(zi4, ((0, max(MR - zi4.shape[0], 0)), (0, max(MR - zi4.shape[1], 0))), mode="edge")[:MR, :MR]
        pint = [z["pintura"] for z in _sz.Z["zones"]]
        seed_biomes = sorted(set(pint))
        sig = PT.get("transicao_m", 60) / STEP / 2.0
        W = {b: gblur(np.isin(zi4, [k for k, pb in enumerate(pint) if pb == b]).astype(np.float32), sig)
             for b in seed_biomes}
        tot_w = np.maximum(sum(W.values()), 1e-6)
        for b in seed_biomes:
            W[b] = (W[b] / tot_w).astype(np.float32)
        log(f"pintura por zona: {', '.join(seed_biomes)}")
        if "Montanhas" in W and PT.get("neve_zona_m"):
            # Zona de neve (Drakon): neve só acima de neve_zona_m; abaixo, transição para a base clássica de grama.
            gN = smooth(PT["neve_zona_m"] - 35, PT["neve_zona_m"] + 35, gblur(h, 4.0))
            if "Planicies" not in W:
                W["Planicies"] = np.zeros(X.shape, np.float32)
                seed_biomes = sorted(set(seed_biomes) | {"Planicies"})
            W["Planicies"] = (W["Planicies"] + W["Montanhas"] * (1 - gN)).astype(np.float32)
            W["Montanhas"] = (W["Montanhas"] * gN).astype(np.float32)

    log("papéis pelo relevo")
    steep = smooth(PT["cliff_slope"] - 0.15, PT["cliff_slope"] + 0.15, slope)
    # Solo só no pé de paredão GRANDE (faixa íngreme larga = desnível alto), misturado pela metade: sem anéis
    # escuros em cada degrau pequeno.
    big = smooth(PT.get("paredao_faixa", [0.35, 0.6])[0], PT.get("paredao_faixa", [0.35, 0.6])[1], gblur(steep, 5.0))
    talus = smooth(0.06, 0.25, gblur(big, PT["talus_m"] / STEP)) * (1 - steep) * PT.get("solo_forca", 0.5)
    mids = smooth(PT["sec_slope"][0], PT["sec_slope"][1], gblur(slope, 2.0)) * (1 - steep)
    r_solo = gblur(talus, 1.5)
    r_sec = gblur(mids, 1.5) * (1 - r_solo)
    r_base = np.clip(1 - r_solo - r_sec, 0, 1)
    LW = {}

    def _add(name, a):
        if name not in LAYERS_AVAILABLE:
            log(f"AVISO: camada {name} não existe no material; pulando")
            return
        LW[name] = LW.get(name, 0) + a.astype(np.float32)

    def _over(name, a):
        if name not in LAYERS_AVAILABLE:
            log(f"AVISO: camada {name} não existe no material; pulando")
            return
        a = a.astype(np.float32)
        for k2 in LW:
            LW[k2] = LW[k2] * (1 - a)
        LW[name] = LW.get(name, 0) + a

    # Detalhe = textura estilizada de apoio, em MANCHAS pontuais nos planos (cobertura por bioma em
    # paint.detalhe); a base é sempre a clássica.
    DT = PT.get("detalhe", {})
    rng_d = np.random.default_rng(SEED + 4242)
    for b in seed_biomes:
        r_det = np.zeros(X.shape, np.float32)
        cfg_d = DT.get(b)
        if cfg_d and f"{b}_Detalhe" in LAYERS_AVAILABLE:
            # duas escalas (manchas de tamanhos variados) + borda larga e força variável: sem ovais duras
            e_ = cfg_d["escala_m"] / STEP
            nd = (gblur(rng_d.standard_normal(X.shape).astype(np.float32), e_)
                  + 0.6 * gblur(rng_d.standard_normal(X.shape).astype(np.float32), e_ * 0.4) * (e_ ** 0.5))
            m_ = W[b] > 0.3
            thr = quantile_threshold(nd, m_, cfg_d["cobertura"]) if m_.any() else 1e9
            sd = float(nd[m_].std()) * 0.7 if m_.any() else 1.0
            gv = gblur(rng_d.standard_normal(X.shape).astype(np.float32), e_ * 2)
            fv = 0.5 + 0.5 * smooth(-1, 1, gv / max(float(gv.std()), 1e-6))
            r_det = (smooth(thr - sd, thr + sd, nd) * (1 - steep) * cfg_d.get("forca", 0.6) * fv).astype(np.float32)
            r_det = gblur(r_det, 2.0)
        _add(f"{b}_Base", W[b] * r_base * (1 - r_det))
        _add(f"{b}_Sec", W[b] * r_sec)
        _add(f"{b}_Solo", W[b] * r_solo)
        if r_det.any():
            _add(f"{b}_Detalhe", W[b] * r_base * r_det)
    hb2 = gblur(h, 2.0)
    _over("Montanhas_Sec", smooth(PT["montane_m"] - 40, PT["montane_m"] + 40, hb2) * (1 - steep) * land)
    _over("Montanhas_Base", smooth(PT["snow_m"] - 25, PT["snow_m"] + 25, hb2) * smooth(0.8, 0.5, slope) * land)
    beach = (smooth(PT["beach_m"], PT["beach_m"] * 0.4, dcoast) * smooth(PT["beach_max_h"] + 4, PT["beach_max_h"], h)
             * smooth(0.5, 0.3, slope) * land)
    _over("Costa_Base", gblur(beach, 1.5))
    _over("Costa_Base", (~land).astype(np.float32))  # fundo do mar: areia clássica (sem textura com água)
    RJ = PT.get("rios")
    if RJ and os.path.isfile(RJ):
        # Leito (seixos e musgo de rio, Pantano_Base = MS Mossy Riverbed) e margem úmida (Floresta_Solo).
        leito = Image.new("F", (MR, MR), 0.0)
        margem = Image.new("F", (MR, MR), 0.0)
        dl_, dm_ = ImageDraw.Draw(leito), ImageDraw.Draw(margem)
        for r in json.load(open(RJ, encoding="utf-8")):
            pts_ = [((q[0] / 100 + SIZE / 2) / STEP, (q[1] / 100 + SIZE / 2) / STEP) for q in r["pontos_cm"]]
            wmax = max(r["largura_cm"]) / 100.0
            for a_, b_, w_ in zip(pts_[:-1], pts_[1:], r["largura_cm"][:-1]):
                dl_.line([a_, b_], fill=1.0, width=max(int(round((w_ / 100.0 + 4) / STEP)), 1))
                dm_.line([a_, b_], fill=1.0, width=max(int(round((w_ / 100.0 + 22) / STEP)), 2))
        leito = np.clip(gblur(np.asarray(leito, np.float32), 0.8) * 1.3, 0, 1) * land
        margem = np.clip(gblur(np.asarray(margem, np.float32), 1.5), 0, 1) * land
        _over("Floresta_Solo", margem * 0.7)
        _over("Pantano_Base", leito)
        log("rios pintados (leito e margem)")
    CMJ = PT.get("caminhos")
    if CMJ and os.path.isfile(CMJ):
        # Esboço das trilhas (tools/world/sculpt_zones.py -> caminhos.json) na camada de estrada.
        road = Image.new("F", (MR, MR), 0.0)
        drr = ImageDraw.Draw(road)
        lista_ = json.load(open(CMJ, encoding="utf-8"))
        BJ = PT.get("bancadas")
        if BJ and os.path.isfile(BJ):  # rampas de encosta das bancadas também viram trilha (terreno legível)
            lista_ += [{"pts_cm": r["pts_cm"], "largura_m": 8} for r in json.load(open(BJ, encoding="utf-8"))["rampas"]]
        for c in lista_:
            pts_ = [((q[0] / 100 + SIZE / 2) / STEP, (q[1] / 100 + SIZE / 2) / STEP) for q in c["pts_cm"]]
            drr.line(pts_, fill=1.0, width=max(int(round(c["largura_m"] / STEP)), 1))
        road = np.clip(gblur(np.asarray(road, np.float32), 0.7) * 1.3, 0, 1) * land
        _over(L["roads"]["layer"], road * 0.9)
        log(f"trilhas pintadas em {L['roads']['layer']}")
    del hb2, beach, steep, talus, mids, r_solo, r_sec, r_base

    log(f"limite de {MAX_LAYERS} camadas por componente")
    names = sorted(LW)
    for n in names:
        LW[n] = np.where(LW[n] < 0.03, 0.0, LW[n]).astype(np.float32)
    comp = (np.clip((X // COMP_Q).astype(np.int32), 0, NCOMP - 1) * NCOMP
            + np.clip((Y // COMP_Q).astype(np.int32), 0, NCOMP - 1)).ravel()
    Smat = np.stack([np.bincount(comp, weights=LW[n].ravel(), minlength=NCOMP * NCOMP) for n in names], axis=1)
    prio = np.array([3.0 if (n.endswith("_Base") or n == L["roads"]["layer"]) else (0.35 if n.endswith("_Detalhe") else 1.0)
                     for n in names])
    order = np.argsort(-(Smat * prio[None, :]), axis=1)
    allowed = np.zeros_like(Smat, bool)
    allowed[np.arange(Smat.shape[0])[:, None], order[:, :MAX_LAYERS]] = True
    allowed &= Smat > 0
    capped = int(((Smat > 0).sum(axis=1) > MAX_LAYERS).sum())
    allowed_px = {n: allowed[comp, i].reshape(X.shape) for i, n in enumerate(names)}
    for n in names:
        kk = allowed_px[n]
        fade = smooth(0.5, 0.95, gblur(kk.astype(np.float32), 7.0)) * kk
        drop = LW[n] * (1 - fade)
        LW[n] = LW[n] * fade
        base_ = n.split("_")[0] + "_Base"
        if base_ != n and base_ in LW:
            LW[base_] = LW[base_] + drop * allowed_px[base_]
    del allowed_px
    tot = sum(LW.values())
    LW[names[0]] = np.where(tot < 1e-4, 1.0, LW[names[0]])
    tot = sum(LW.values())
    for n in names:
        LW[n] = (LW[n] / tot).astype(np.float32)
    dropped = 0.0
    names = [n for n in names if LW[n].max() > 1e-3]
    log(f"{len(names)} camadas usadas; {capped} componentes acima de {MAX_LAYERS} camadas (cortados com fade)")
elif BASE:
    # Modo base: só os grandes volumes, bem suaves. Sem platôs, picos, erosão, cânions nem entalhe de
    # rio/estrada: o detalhe é esculpido à mão no UE (Edit Layer "Escultura"). Estradas e pontos da lore
    # saem só como guia (preview + guias.json -> tools/ue/world_guides.py).
    BB = L["base"]
    log("modo base: relevo macro suave")
    hreg = np.zeros(X.shape, np.float32)
    for b in seed_biomes:
        hreg += W[b] * BB["biome_m"].get(b, BB["default_m"])
    hreg = gblur(hreg, BB["region_blur_m"] / STEP)
    for i_, (sc_, amp_) in enumerate(BB["undulation"]):
        hreg += amp_ * (fbm(X, Y, sc_, SEED + 3100 + i_, 4) - 0.5) * 2.5

    log("massas de montanha (domos e cristas largas)")
    h_mass = np.zeros(X.shape, np.float32)
    wob = fbm(X, Y, 1400, SEED + 3200, 4) - 0.5
    crest = fbm(X, Y, 900, SEED + 3201, 4)
    for r in L["ranges"]["list"]:
        d, _ = dist_polyline(X, Y, [px2m(q) for q in r["spine"]])
        mw = r["massif_px"] * MPP * BB["mountain_width_mult"]
        hgt = (r["uplift_m"] + r["peak_m"] * BB["peak_share"]) * BB["mountain_scale"]
        dm = (d + wob * mw * 0.5) / mw
        h_mass = np.maximum(h_mass, hgt * smooth(1.0, 0.0, dm) * (0.8 + 0.4 * crest))
    for ps in L["passes"]["list"]:
        cx_, cy_ = px2m(ps["c"])
        dd = np.hypot(X - cx_, Y - cy_) / (ps["r_px"] * MPP * 1.3)
        h_mass = h_mass * (1 - 0.3 * smooth(1.0, 0.0, dd))
    W_vulc = np.zeros(X.shape, np.float32)
    for c in L["cones"]["list"]:
        if c["name"] not in BB["cones"]:
            continue
        cx_, cy_ = px2m(c["c"])
        r = c["r_px"] * MPP * 1.2
        dd = np.hypot(X - cx_, Y - cy_) / r
        h_mass = np.maximum(h_mass, c["height_m"] * BB["cone_scale"] * smooth(1.0, 0.0, dd) ** 1.2)
        W_vulc = np.maximum(W_vulc, smooth(1.0, 0.6, dd))

    log("costa e mar")
    CB = BB["coast"]
    shelf = CB["shore_m"] + (CB["min_m"] - CB["shore_m"]) * smooth(0.0, CB["shelf_m"], dcoast)
    inland = smooth(CB["shelf_m"] * 0.5, CB["inland_m"], dcoast)
    h_land = shelf + np.maximum(hreg - CB["min_m"], 0) * inland + h_mass * smooth(0.0, 250.0, dcoast)
    SEA = L["sea"]
    h_sea = -0.5 + SEA["deep_m"] * smooth(0.0, SEA["falloff_m"], -dcoast) ** 0.8
    h = np.where(land, h_land, h_sea).astype(np.float32)
    del hreg, h_land, h_sea, inland

    log("lagos e cidades")
    for lk in L["lakes"]:
        cx_, cy_ = px2m(lk["c"])
        rx, ry = lk["r_px"][0] * MPP, lk["r_px"][1] * MPP
        e = np.hypot((X - cx_) / rx, (Y - cy_) / ry)
        rim = (e > 1.0) & (e < 1.3)
        surf = float(np.percentile(h[rim], 20)) if rim.any() else 2.0
        h -= (h - (surf - lk["depth_m"])) * smooth(1.25, 0.5, e) * (h > surf - lk["depth_m"])
        lk["_surface_m"] = surf - 0.5
        lk["_xy_m"] = (cx_, cy_)
        lk["_r_m"] = (rx * 1.25, ry * 1.25)
    hbl = gblur(h, 25)
    for pl in L["plateaus"]["list"]:
        cx_, cy_ = px2m(pl["c"])
        d = np.hypot(X - cx_, Y - cy_)
        rr = pl["r_m"]
        ring = (d > rr) & (d < rr + 200)
        target = max(float(np.median(hbl[ring])) if ring.any() else 6.0, CB["min_m"]) + pl["rise_m"] * BB["plateau_rise_mult"]
        mk = smooth(rr + BB["plateau_edge_m"], rr, d)
        h = h * (1 - mk) + target * mk
    del hbl

    # Suavização final; a costa continua acima da água (min_m depois da plataforma).
    hb_ = gblur(h, BB["final_blur_m"] / STEP)
    h = np.where(land, np.maximum(hb_, shelf * 0.98), np.minimum(hb_, -0.5)).astype(np.float32)
    for lk in L["lakes"]:  # o fundo do lago não volta pela suavização
        cx_, cy_ = lk["_xy_m"]
        e = np.hypot((X - cx_) / (lk["_r_m"][0] / 1.25), (Y - cy_) / (lk["_r_m"][1] / 1.25))
        h = np.where(e < 0.9, np.minimum(h, hb_), h)
    del hb_, shelf
    detail = np.zeros(X.shape, np.float32)
    gy_s, gx_s = np.gradient(h, STEP)
    slope = np.hypot(gx_s, gy_s)
    del gy_s, gx_s

    log("guias de estrada (só traçado, sem mexer no relevo)")
    RD = L["roads"]

    def _catmull(pts, n=12):
        if len(pts) < 3:
            return pts
        P_ = [pts[0]] + pts + [pts[-1]]
        out_ = []
        for i in range(1, len(P_) - 2):
            p0, p1, p2, p3 = (np.array(P_[k]) for k in (i - 1, i, i + 1, i + 2))
            for t in np.linspace(0, 1, n, endpoint=False):
                out_.append(tuple(0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t
                                         + (-p0 + 3 * p1 - 3 * p2 + p3) * t ** 3)))
        out_.append(pts[-1])
        return out_

    ROAD_PATHS = []
    for rd in RD["list"]:
        Pc = np.array(_catmull([px2m(q) for q in rd["pts"]]), np.float32)
        sc_ = np.r_[0, np.cumsum(np.hypot(*np.diff(Pc, axis=0).T))]
        tt_ = np.arange(0, sc_[-1], STEP)
        ROAD_PATHS.append((rd, np.stack([np.interp(tt_, sc_, Pc[:, 0]), np.interp(tt_, sc_, Pc[:, 1])], axis=1).astype(np.float32)))

    log("pintura: uma Base por bioma, transições largas")
    MT = BB["paint"]
    wM = smooth(MT["snow_m"] - 40, MT["snow_m"] + 40, h) * land
    wV = W_vulc * land
    wC = np.where(land, smooth(MT["beach_m"], MT["beach_m"] * 0.3, dcoast), 1.0).astype(np.float32)
    rest = (1 - wM) * (1 - wV) * (1 - wC)
    LW = {}

    def _add(name, a):
        if name not in LAYERS_AVAILABLE:
            log(f"AVISO: camada {name} não existe no material; pulando")
            return
        LW[name] = LW.get(name, 0) + a.astype(np.float32)

    for b in seed_biomes:
        _add(f"{b}_Base", W[b] * rest)
    _add("Montanhas_Base", wM * (1 - wV) * (1 - wC))
    _add("Vulcanico_Base", wV * (1 - wC))
    _add("Costa_Base", wC)
    names = sorted(LW)
    tot = sum(LW.values())
    LW[names[0]] = np.where(tot < 1e-4, 1.0, LW[names[0]])
    tot = sum(LW.values())
    for n in names:
        LW[n] = (LW[n] / tot).astype(np.float32)
    # Corte suave: camada com peso < 3% vira zero (menos camadas por componente, sem mancha fraca).
    for n in names:
        LW[n] = np.where(LW[n] < 0.03, 0.0, LW[n]).astype(np.float32)
    tot = sum(LW.values())
    for n in names:
        LW[n] = (LW[n] / np.maximum(tot, 1e-6)).astype(np.float32)
    comp = (np.clip((X // COMP_Q).astype(np.int32), 0, NCOMP - 1) * NCOMP
            + np.clip((Y // COMP_Q).astype(np.int32), 0, NCOMP - 1)).ravel()
    used = np.stack([np.bincount(comp, weights=(LW[n] > 0).ravel(), minlength=NCOMP * NCOMP) > 0 for n in names], axis=1)
    capped = int((used.sum(axis=1) > MAX_LAYERS).sum())
    if capped:
        log(f"AVISO: {capped} componentes com mais de {MAX_LAYERS} camadas")
    dropped = 0.0
    names = [n for n in names if LW[n].max() > 1e-3]
    log(f"{len(names)} camadas usadas")

    # guias.json: pontos e estradas em cm do mundo (landscape centrado na origem), z no chão.
    def _z(xm, ym):
        return float(sample(h, np.array([xm / STEP], np.float32), np.array([ym / STEP], np.float32))[0]) * 100

    def _cm(xm, ym):
        return [round((xm - SIZE / 2) * 100), round((ym - SIZE / 2) * 100), round(_z(xm, ym) + 300)]

    guias = {"cidades": [], "pontos": [], "estradas": []}
    for pl in L["plateaus"]["list"]:
        guias["cidades"].append({"nome": pl["name"], "pos_cm": _cm(*px2m(pl["c"]))})
    for po in L["poi"]["list"]:
        guias["pontos"].append({"nome": po["name"], "tipo": po.get("tipo", ""), "pos_cm": _cm(*px2m(po["p"]))})
    for rd, P in ROAD_PATHS:
        seg = np.cumsum(np.r_[0, np.hypot(*np.diff(P, axis=0).T)])
        idx = np.searchsorted(seg, np.arange(0, seg[-1], BB["guide_point_m"]))
        pts_ = [_cm(float(P[i][0]), float(P[i][1])) for i in idx] + [_cm(float(P[-1][0]), float(P[-1][1]))]
        guias["estradas"].append({"nome": rd["name"], "tipo": rd["type"], "pontos_cm": pts_})
    with open(os.path.join(OUT, "guias.json"), "w", encoding="utf-8") as f:
        json.dump(guias, f, ensure_ascii=False, indent=1)
    log(f"-> guias.json ({len(guias['cidades'])} cidades, {len(guias['pontos'])} pontos, {len(guias['estradas'])} estradas)")
else:

    log("relevo base por bioma + colinas")
    TB = L["terrain_by_biome"]
    h_seed = np.zeros(X.shape, np.float32)
    detail = np.zeros(X.shape, np.float32)
    for bi_, b in enumerate(seed_biomes):
        t = TB[b]
        m = W[b] > 1e-3
        hb = np.zeros(X.shape, np.float32)
        xb, yb = X[m], Y[m]
        hb[m] = ((0.0 if "tiers" in L else t["base_m"])
                 + t["amp_m"] * (fbm(xb, yb, t["scale_m"], SEED + 21 + bi_ * 7, 5) - 0.5) * 2.5
                 + t.get("hills_m", 0) * (fbm(xb, yb, t.get("hills_scale_m", 1200), SEED + 25 + bi_ * 7, 4) - 0.5) * 2.5)
        if "dunes" in t:
            du = t["dunes"]
            th = math.radians(du["dir_deg"])
            ph = (xb * math.cos(th) + yb * math.sin(th)) / du["wavelength_m"] + (fbm(xb, yb, 400, SEED + 31, 3) - 0.5) * 3
            wave = (np.sin(2 * math.pi * ph) + 1) * 0.5
            field = smooth(0.42, 0.62, fbm(xb, yb, 900, SEED + 32, 3))
            hb[m] += du["height_m"] * wave ** 1.6 * field
        if "spikes" in t:
            sp = t["spikes"]
            cell = 1.0 / math.sqrt(sp["density"])
            gx = np.floor(xb / cell).astype(np.int64)
            gy = np.floor(yb / cell).astype(np.int64)
            spike = np.zeros(xb.shape, np.float32)
            for ox in (-1, 0, 1):
                for oy in (-1, 0, 1):
                    cx_, cy_ = gx + ox, gy + oy
                    px = (cx_ + _hash(cx_, cy_, SEED + 41)) * cell
                    py = (cy_ + _hash(cx_, cy_, SEED + 42)) * cell
                    hh = sp["height_m"] * (0.5 + _hash(cx_, cy_, SEED + 43))
                    dd = np.hypot(xb - px, yb - py) / sp["radius_m"]
                    spike = np.maximum(spike, hh * np.clip(1 - dd, 0, 1) ** 2)
            hb[m] += spike
        h_seed += W[b] * hb
        detail += W[b] * t["detail_m"]
    RF = L["relief"]
    h_seed += RF["macro_m"] * (fbm(X, Y, RF["macro_scale_m"], SEED + 9, 4) - 0.5) * 2.5
    # Mínimo suave: interior nunca abaixo do nível do mar (só lagos e leitos de rio descem depois).
    h_seed = np.where(h_seed < 3.0, 3.0 * np.exp((h_seed - 3.0) / 3.0), h_seed)

    log("maciços (planalto + picos + terraços + passos)")
    RG = L["ranges"]
    h_mass = np.zeros(X.shape, np.float32)
    edge_noise = fbm(X, Y, 420, SEED + 53, 5) - 0.5
    peak_zone = smooth(1.0 - RG["peak_cover"] - 0.08, 1.0 - RG["peak_cover"] + 0.08, fbm(X, Y, 700, SEED + 52, 4))
    rnoise = ridged(X, Y, 800, SEED + 51, 7)
    plateau_noise = fbm(X, Y, 300, SEED + 54, 4)
    terr_step = np.zeros(X.shape, np.float32)
    for r in RG["list"]:
        pts = [px2m(p) for p in r["spine"]]
        d, _ = dist_polyline(X, Y, pts)
        mw = r["massif_px"] * MPP
        pw = r["peak_px"] * MPP
        dm = d + edge_noise * mw * 0.9
        # Planalto: sobe rápido na borda e fica ondulado em cima (vales altos e campos exploráveis).
        # Sopé largo (subida em ~85% da meia-largura): encosta andável com afloramentos, sem paredão em volta.
        massif = r["uplift_m"] * smooth(1.0, 0.15, dm / mw) ** 1.2 * (0.75 + 0.5 * plateau_noise)
        # Picos: só onde peak_zone liga e perto da espinha; ridged dá arestas e selas.
        peaks = r["peak_m"] * smooth(1.0, 0.0, (d + edge_noise * pw) / pw) ** 1.1 * peak_zone * (0.3 + 0.7 * rnoise)
        hr = massif + peaks
        h_mass = np.maximum(h_mass, hr)
        if r.get("terrace_m", 0) > 0:
            terr_step = np.where(hr >= h_mass - 1e-3, np.maximum(terr_step, r["terrace_m"] * (hr > 1)), terr_step)
    for ps in L["passes"]["list"]:
        cx_, cy_ = px2m(ps["c"])
        dd = np.hypot(X - cx_, Y - cy_) / (ps["r_px"] * MPP)
        h_mass = np.maximum(h_mass - ps["depth_m"] * smooth(1.0, 0.0, dd) ** 1.5, np.minimum(h_mass, 15.0))
    W_mont = smooth(RG["montane_start_m"], RG["montane_full_m"], h_mass)

    log("vulcões e crateras")
    h_cone = np.zeros(X.shape, np.float32)
    W_vulc = np.zeros(X.shape, np.float32)
    for c in L["cones"]["list"]:
        cx_, cy_ = px2m(c["c"])
        r = c["r_px"] * MPP
        d = np.hypot(X - cx_, Y - cy_)
        cone = c["height_m"] * np.clip(1 - d / r, 0, 1) ** 1.3
        crater = c["crater_depth_m"] * smooth(c["crater_px"] * MPP, c["crater_px"] * MPP * 0.4, d)
        cone = np.where(d < r, cone - crater, 0)
        h_cone = np.maximum(h_cone, cone)
        W_vulc = np.maximum(W_vulc, smooth(1.0, 0.75, d / r))

    log("composição do relevo")
    s_land = smooth(0.0, 350.0, dcoast) ** 0.8
    s_land2 = smooth(-20.0, 160.0, dcoast)
    tier_edge = np.zeros(X.shape, np.float32)  # 1 nos paredões entre níveis (a erosão térmica preserva)
    if "tiers" in L:
        TR = L["tiers"]
        log("níveis (tiers): células, paredões e rampas")
        # Altura "desejada" de cada região: viés por bioma + subida para o interior + ondulação grande.
        Mf = np.zeros(X.shape, np.float32)
        for b in seed_biomes:
            Mf += W[b] * TR["biome_m"].get(b, TR["min_m"])
        Mf += TR["inland_rise_m"] * smooth(0.0, 1800.0, dcoast)
        Mf += TR["macro_m"] * (fbm(X, Y, TR["macro_scale_m"], SEED + 9, 4) - 0.5) * 2.5
        cell = TR["cell_m"]
        wxs = X + (fbm(X, Y, 500, SEED + 701, 4) - 0.5) * 5 * TR["warp_m"]
        wys = Y + (fbm(X, Y, 500, SEED + 702, 4) - 0.5) * 5 * TR["warp_m"]
        gx0 = np.floor(wxs / cell).astype(np.int64)
        gy0 = np.floor(wys / cell).astype(np.int64)
        d1 = np.full(X.shape, 1e9, np.float32)
        d2 = np.full(X.shape, 1e9, np.float32)
        L1 = np.zeros(X.shape, np.float32)
        L2 = np.zeros(X.shape, np.float32)
        stp = TR["step_m"]
        for ox in (-1, 0, 1):
            for oy in (-1, 0, 1):
                cx_, cy_ = gx0 + ox, gy0 + oy
                px_ = (cx_ + 0.15 + 0.7 * _hash(cx_, cy_, SEED + 711)) * cell
                py_ = (cy_ + 0.15 + 0.7 * _hash(cx_, cy_, SEED + 712)) * cell
                dd = np.hypot(wxs - px_, wys - py_)
                # Nível da célula = altura desejada no centro, quantizada; parte das células sobe/desce um degrau.
                ci = np.clip((py_ / STEP).astype(np.int64), 0, MR - 1)
                cj = np.clip((px_ / STEP).astype(np.int64), 0, MR - 1)
                base = Mf[ci, cj]
                jr = _hash(cx_, cy_, SEED + 713)
                jit = np.where(jr < TR["jitter_prob"] / 2, -1.0, np.where(jr > 1 - TR["jitter_prob"] / 2, 1.0, 0.0))
                lev = np.maximum(np.round(base / stp) + jit, 0) * stp
                lev = np.maximum(lev, TR["min_m"]) * (base >= TR["min_m"] * 0.5) + base * (base < TR["min_m"] * 0.5)
                closer = dd < d1
                second = (~closer) & (dd < d2)
                d2 = np.where(closer, d1, np.where(second, dd, d2))
                L2 = np.where(closer, L1, np.where(second, lev, L2))
                d1 = np.where(closer, dd, d1)
                L1 = np.where(closer, lev, L1)
        del wxs, wys, gx0, gy0
        bdist = (d2 - d1) / 2.0  # distância até a borda da célula
        ramp = smooth(1.0 - TR["ramp_cover"] - 0.05, 1.0 - TR["ramp_cover"] + 0.05, fbm(X, Y, 260, SEED + 720, 4))
        wedge = TR["cliff_w_m"] * (1 - ramp) + TR["ramp_w_m"] * ramp
        h_tier = L1 + (L2 - L1) * 0.5 * (1.0 - smooth(0.0, wedge, bdist))
        tier_edge = ((np.abs(L2 - L1) > 1) * smooth(wedge + 8, wedge * 0.5, bdist) * (1 - ramp)).astype(np.float32)
        del d1, d2, L1, L2, bdist, Mf
        # Costa: falésia na maior parte; praias em trechos (beach_cover) e onde o layout pede falésia não há praia.
        CT = TR["coast"]
        bn = fbm(X, Y, 900, SEED + 730, 4)
        band = (dcoast > 0) & (dcoast < 300)
        bthr = quantile_threshold(bn, band, CT["beach_cover"])
        beach = smooth(bthr - 0.03, bthr + 0.03, bn)
        for c in L["cliff_coasts"]["list"]:
            cx_, cy_ = px2m(c["c"])
            beach *= 1 - smooth(c["r_px"] * MPP, c["r_px"] * MPP * 0.7, np.hypot(X - cx_, Y - cy_))
        prof = smooth(0.0, CT["cliff_m"], dcoast) * (1 - beach) + smooth(15.0, CT["beach_ramp_m"], dcoast) * beach
        tier_edge = np.maximum(tier_edge, (smooth(CT["cliff_m"] * 2.5, 0.0, dcoast) * (dcoast > 0) * (1 - beach)).astype(np.float32))
        h = 0.8 + prof * (h_tier + h_seed) + h_mass * s_land2 + h_cone
        del h_tier, bn
    else:
        h = 0.6 + s_land * h_seed + h_mass * s_land2 + h_cone

    log("cânions e bacias")
    for cn in L.get("canyons", []):
        pts = [px2m(p) for p in cn["pts"]]
        d, along = dist_polyline(X, Y, pts)
        d = d + (fbm(X, Y, 90, SEED + 801, 4) - 0.5) * cn["wall_m"] * 1.5
        half = cn["floor_m"] / 2
        ends = smooth(0.0, 0.08, along) * smooth(1.0, 0.92, along)
        cut = cn["depth_m"] * smooth(half + cn["wall_m"], half, d) * ends
        h -= cut
        tier_edge = np.maximum(tier_edge, smooth(half + cn["wall_m"] + 6, half, d) * smooth(half * 0.6, half, d) * ends)
    for bs in L.get("basins", []):
        cx_, cy_ = px2m(bs["c"])
        d = np.hypot(X - cx_, Y - cy_) + (fbm(X, Y, 120, SEED + 811, 4) - 0.5) * bs["wall_m"] * 2
        r = bs["r_px"] * MPP
        h -= bs["depth_m"] * smooth(r + bs["wall_m"], r, d)
        tier_edge = np.maximum(tier_edge, smooth(r + bs["wall_m"] + 6, r, d) * smooth(r * 0.7, r, d))
    # Terraços: patamares andáveis com degraus íngremes (viram rocha) só em parte dos maciços.
    tmask = RG["terrace_strength"] * smooth(0.55, 0.7, fbm(X, Y, 450, SEED + 55, 4)) * (terr_step > 0) * W_mont
    step_ = np.maximum(terr_step, 1.0)
    tt = h / step_
    h_terr = (np.floor(tt) + smooth(0.25, 0.75, tt - np.floor(tt))) * step_
    h = h * (1 - tmask) + h_terr * tmask
    for c in L["cliff_coasts"]["list"]:
        cx_, cy_ = px2m(c["c"])
        zone = smooth(c["r_px"] * MPP, c["r_px"] * MPP * 0.7, np.hypot(X - cx_, Y - cy_))
        h += c["height_m"] * smooth(0.0, 25.0, dcoast) * zone
        detail += zone * 1.0
    detail += W_mont * 3.0 + W_vulc * 2.0

    log("formas de relevo (escarpas, afloramentos, buttes)")
    LF = L["landforms"]


    def signed_side(Xa, Ya, pts_m):
        """Distância à polilinha e lado (+1 à esquerda da direção de desenho, −1 à direita; y para baixo)."""
        best = np.full(Xa.shape, 1e9, np.float32)
        side = np.ones(Xa.shape, np.float32)
        along = np.zeros(Xa.shape, np.float32)
        seg_len = [math.dist(pts_m[i], pts_m[i + 1]) for i in range(len(pts_m) - 1)]
        total = max(sum(seg_len), 1e-3)
        acc = 0.0
        for i in range(len(pts_m) - 1):
            (ax, ay), (bx, by) = pts_m[i], pts_m[i + 1]
            dx, dy = bx - ax, by - ay
            ll = max(dx * dx + dy * dy, 1e-6)
            t = np.clip(((Xa - ax) * dx + (Ya - ay) * dy) / ll, 0, 1)
            d = np.hypot(Xa - (ax + t * dx), Ya - (ay + t * dy))
            cr = np.sign(dx * (Ya - ay) - dy * (Xa - ax))
            mm = d < best
            best = np.where(mm, d, best)
            side = np.where(mm, np.where(cr == 0, 1.0, -cr), side)
            along = np.where(mm, (acc + t * seg_len[i]) / total, along)
            acc += seg_len[i]
        return best, side, along


    esc_noise = (fbm(X, Y, 160, SEED + 301, 4) - 0.5) * 2
    for e in LF.get("escarpments", []):
        pts = [px2m(p) for p in e["pts"]]
        d, side, along = signed_side(X, Y, pts)
        sgn = 1.0 if e["high_side"] == "left" else -1.0
        sd = d * side * sgn + esc_noise * e["face_m"]  # > 0 no lado alto
        ends = smooth(0.0, 0.12, along) * smooth(1.0, 0.88, along)
        # Cuesta: face íngreme (face_m) e dorso que volta devagar ao nível em reach_m.
        step_ = e["height_m"] * smooth(-e["face_m"], e["face_m"], sd) * smooth(e["reach_m"], e["reach_m"] * 0.3, np.abs(sd))
        h += step_ * ends * s_land


    def scatter(biome_density, rad_rng, hgt_rng, seed, flat_top=False, edge=10.0):
        """Formas pontuais espalhadas por bioma (grade com jitter; densidade por km²)."""
        out = np.zeros(X.shape, np.float32)
        for b_, dens in biome_density.items():
            if b_ not in W or dens <= 0:
                continue
            cell = 1000.0 / math.sqrt(dens)
            nx = int(SIZE / cell) + 1
            gi, gj = np.meshgrid(np.arange(nx), np.arange(nx))
            gi = gi.ravel().astype(np.int64)
            gj = gj.ravel().astype(np.int64)
            px_ = (gi + _hash(gi, gj, seed + 1)) * cell
            py_ = (gj + _hash(gi, gj, seed + 2)) * cell
            rr = rad_rng[0] + (rad_rng[1] - rad_rng[0]) * _hash(gi, gj, seed + 3)
            hh = hgt_rng[0] + (hgt_rng[1] - hgt_rng[0]) * _hash(gi, gj, seed + 4)
            for x_, y_, r_, h_ in zip(px_.tolist(), py_.tolist(), rr.tolist(), hh.tolist()):
                ci, cj = int(y_ / STEP), int(x_ / STEP)
                if not (0 <= ci < MR and 0 <= cj < MR):
                    continue
                if W[b_][ci, cj] < 0.6 or not land[ci, cj] or dcoast[ci, cj] < 120:
                    continue
                rp = int((r_ + edge * 2) / STEP) + 2
                i0, i1 = max(ci - rp, 0), min(ci + rp + 1, MR)
                j0, j1 = max(cj - rp, 0), min(cj + rp + 1, MR)
                xx, yy = X[i0:i1, j0:j1], Y[i0:i1, j0:j1]
                dd = np.hypot(xx - x_, yy - y_) + (fbm(xx, yy, r_ * 0.8, seed + 5, 3) - 0.5) * r_ * 0.8
                if flat_top:
                    f = h_ * smooth(r_ + edge, r_, dd)
                else:
                    f = h_ * smooth(r_, 0.0, dd) ** 1.6 * (0.6 + 0.4 * ridged(xx, yy, r_, seed + 6, 3))
                out[i0:i1, j0:j1] = np.maximum(out[i0:i1, j0:j1], f)
        return out


    oc = LF.get("outcrops")
    if oc:
        h += scatter(oc["density_km2"], oc["radius_m"], oc["height_m"], SEED + 400)
    bt = LF.get("buttes")
    if bt:
        h += scatter(bt["density_km2"], bt["radius_m"], bt["height_m"], SEED + 500, flat_top=True, edge=bt["edge_m"])

    # ---------------------------------------------------------------- erosão hidráulica

    ER = L["erosion"]
    EG = int(round(ER["grid_m"] / STEP))
    hE = h[::EG, ::EG].astype(np.float64).copy()
    landE = land[::EG, ::EG]
    nE0, nE1 = hE.shape
    NE = nE0 * nE1
    OFFS = [(-1, -1), (-1, 0), (-1, 1), (0, -1), (0, 1), (1, -1), (1, 0), (1, 1)]
    CELL = ER["grid_m"]


    def priority_fill(z, outlet):
        """Priority-flood: sobe cada depressão até o ponto de escape (+ε), para a água sempre achar o mar."""
        import heapq
        n0, n1 = z.shape
        zf = z.ravel().tolist()
        vis = outlet.ravel().tolist()
        heap = [(zf[i], i) for i in np.flatnonzero(outlet.ravel()).tolist()]
        heapq.heapify(heap)
        while heap:
            hz, i = heapq.heappop(heap)
            r, c = divmod(i, n1)
            for dr, dc in OFFS:
                rr, cc = r + dr, c + dc
                if 0 <= rr < n0 and 0 <= cc < n1:
                    j = rr * n1 + cc
                    if not vis[j]:
                        vis[j] = True
                        if zf[j] <= hz:
                            zf[j] = hz + 1e-3
                        heapq.heappush(heap, (zf[j], j))
        return np.array(zf).reshape(z.shape)


    def receivers(z):
        n0, n1 = z.shape
        P = np.pad(z, 1, mode="edge")
        idx = np.arange(n0 * n1).reshape(n0, n1)
        Pi = np.pad(idx, 1, mode="edge")
        best = np.zeros(z.shape)
        rec = idx.copy()
        dist = np.ones(z.shape) * CELL
        for dr, dc in OFFS:
            nb = P[1 + dr:1 + dr + n0, 1 + dc:1 + dc + n1]
            dd = math.hypot(dr, dc) * CELL
            s = (z - nb) / dd
            mm = s > best
            best = np.where(mm, s, best)
            rec = np.where(mm, Pi[1 + dr:1 + dr + n0, 1 + dc:1 + dc + n1], rec)
            dist = np.where(mm, dd, dist)
        return rec.ravel(), dist.ravel(), best.ravel()


    outletE = (~landE) | (hE < 0.3)
    outletE[0, :] = outletE[-1, :] = outletE[:, 0] = outletE[:, -1] = True
    h0E = hE.copy()
    A = np.ones(NE)
    log(f"erosão ({ER['iterations']} passos, grade {nE0}², {CELL:.0f} m)")
    for it in range(ER["iterations"]):
        if it % ER["fill_every"] == 0:
            F = priority_fill(hE, outletE)
        rec, dst, _ = receivers(F)  # roteia na superfície preenchida (a água sempre acha o mar)
        order_desc = np.argsort(-F.ravel(), kind="stable")
        rec_l = rec.tolist()
        A_l = [1.0] * NE
        for i in order_desc.tolist():
            r_ = rec_l[i]
            if r_ != i:
                A_l[r_] += A_l[i]
        A = np.array(A_l)
        # Stream power implícito (Braun & Willett): do mais baixo para o mais alto.
        kdt = ER["k"]
        fac = (kdt * A ** ER["m"] / dst).tolist()
        hl = hE.ravel().tolist()
        out_l = outletE.ravel().tolist()
        for i in order_desc[::-1].tolist():
            r_ = rec_l[i]
            if r_ == i or out_l[i]:
                continue
            f_ = fac[i]
            hn = (hl[i] + f_ * hl[r_]) / (1.0 + f_)
            if hn < hl[i]:
                hl[i] = hn
        hE = np.array(hl).reshape(hE.shape)
        # Difusão de encosta (suaviza entre os passos, sem mexer no mar).
        lap = (np.roll(hE, 1, 0) + np.roll(hE, -1, 0) + np.roll(hE, 1, 1) + np.roll(hE, -1, 1) - 4 * hE)
        hE = np.where(outletE, hE, hE + ER["diffusion"] * lap)
    F = priority_fill(hE, outletE)
    dE = (hE - h0E).astype(np.float32)
    uE = X / ER["grid_m"]
    vE = Y / ER["grid_m"]
    h += sample(dE, uE, vE) * land
    logA = sample(np.log10(A.reshape(hE.shape) * (CELL * CELL) / 1e6).astype(np.float32), uE, vE)  # km² (log10)
    log(f"erosão: maior entalhe {float(-dE.min()):.0f} m; maior bacia {float(A.max() * CELL * CELL / 1e6):.1f} km²")
    del F, dE

    TH = LF.get("thermal")
    if TH:
        log("erosão térmica (talus)")
        T_ = TH["talus"] * STEP
        keepm = land.astype(np.float32) * (1 - tier_edge)
        for c in L["cliff_coasts"]["list"]:
            cx_, cy_ = px2m(c["c"])
            keepm *= 1 - smooth(c["r_px"] * MPP, c["r_px"] * MPP * 0.7, np.hypot(X - cx_, Y - cy_))
        for _ in range(TH["iterations"]):
            d_ = h[:, 1:] - h[:, :-1]
            ex = np.sign(d_) * np.maximum(np.abs(d_) - T_, 0) * 0.5 * TH["rate"] * np.minimum(keepm[:, 1:], keepm[:, :-1])
            h[:, 1:] -= ex
            h[:, :-1] += ex
            d_ = h[1:, :] - h[:-1, :]
            ex = np.sign(d_) * np.maximum(np.abs(d_) - T_, 0) * 0.5 * TH["rate"] * np.minimum(keepm[1:, :], keepm[:-1, :])
            h[1:, :] -= ex
            h[:-1, :] += ex
        del keepm

    log("rios (drenagem)")
    RV = L["rivers"]
    lmin = math.log10(RV["min_area_km2"])
    FP = LF.get("floodplain")
    if FP:
        fp = smooth(lmin - 0.6, lmin + 0.4, logA) * land * FP["strength"]
        h = h * (1 - fp) + gblur(h, FP["blur_px"]) * fp
    river_bed = smooth(lmin - 0.05, lmin + 0.6, logA) * land
    h -= RV["max_depth_m"] * river_bed * smooth(lmin, lmin + 1.5, logA)
    river_bank = smooth(lmin - 0.35, lmin, logA) * land
    wet = np.maximum(smooth(60.0, 0.0, np.abs(dcoast)), smooth(lmin - 0.8, lmin, logA))

    # Lagos
    lake_bed = np.zeros(X.shape, np.float32)
    for lk in L["lakes"]:
        cx_, cy_ = px2m(lk["c"])
        rx, ry = lk["r_px"][0] * MPP, lk["r_px"][1] * MPP
        e = np.hypot((X - cx_) / rx, (Y - cy_) / ry) + (fbm(X, Y, 120, SEED + 61, 3) - 0.5) * 0.4
        bed = smooth(1.0, 0.55, e)
        rim = (e > 1.0) & (e < 1.3)
        lk["_surface_m"] = float(np.percentile(h[rim], 20)) - 0.4 if rim.any() else 0.0
        lk["_xy_m"] = (cx_, cy_)
        lk["_r_m"] = (rx * 1.3, ry * 1.3)
        h -= lk["depth_m"] * bed
        lake_bed = np.maximum(lake_bed, smooth(1.25, 0.9, e))
        wet = np.maximum(wet, smooth(1.6, 1.0, e))
    river_bank = np.maximum(river_bank, lake_bed)

    log("cidades e platôs")
    plateau_mask = np.zeros(X.shape, np.float32)
    h_blur = gblur(h, 25)
    for p in L["plateaus"]["list"]:
        cx_, cy_ = px2m(p["c"])
        d = np.hypot(X - cx_, Y - cy_) + (fbm(X, Y, 140, SEED + 81, 3) - 0.5) * 30
        r = p["r_m"]
        ci, cj = int(round(cy_ / STEP)), int(round(cx_ / STEP))
        ring = (d > r) & (d < r + 200)
        around = float(np.median(h_blur[ring])) if ring.any() else float(h_blur[ci, cj])
        target = max(around, 3.0) + p["rise_m"]
        mask = smooth(r + p["edge_m"], r, d) if p.get("mesa") else smooth(r + 80, r, d)
        h = h * (1 - mask) + target * mask
        plateau_mask = np.maximum(plateau_mask, mask)
    detail *= 1 - plateau_mask
    del h_blur

    # ---------------------------------------------------------------- estradas roteadas

    RD = L["roads"]
    RT = RD["routing"]
    RG_ = int(round(RT["grid_m"] / STEP))
    hR = h[::RG_, ::RG_]
    nR0, nR1 = hR.shape
    landR = land[::RG_, ::RG_] & (hR > 0.5)
    riverR = (logA[::RG_, ::RG_] > lmin) & landR
    montR = W_mont[::RG_, ::RG_]


    def route(a, b):
        """A* na grade de estradas. Custo = distância × (1 + slope_weight·inclinação²), ×steep_mult acima de
        max_slope; mar proibido; cruzar rio custa river_penalty; maciço custa um pouco mais."""
        import heapq
        hl = hR.ravel().tolist()
        okl = landR.ravel().tolist()
        rvl = riverR.ravel().tolist()
        mtl = montR.ravel().tolist()
        n1 = nR1
        g = {a: 0.0}
        prev = {}
        br, bc = divmod(b, n1)
        heap = [(0.0, a)]
        cell = RT["grid_m"]
        while heap:
            _, i = heapq.heappop(heap)
            if i == b:
                break
            gi = g[i]
            r, c = divmod(i, n1)
            for dr, dc in OFFS:
                rr, cc = r + dr, c + dc
                if not (0 <= rr < nR0 and 0 <= cc < n1):
                    continue
                j = rr * n1 + cc
                if not okl[j] and j != b:
                    continue
                dd = math.hypot(dr, dc) * cell
                sl = abs(hl[j] - hl[i]) / dd
                cst = dd * (1 + RT["slope_weight"] * sl * sl + 0.6 * mtl[j])
                if sl > RT["max_slope"]:
                    cst *= RT["steep_mult"]
                if rvl[j] and not rvl[i]:
                    cst += RT["river_penalty"]
                ng = gi + cst
                if ng < g.get(j, 1e18):
                    g[j] = ng
                    prev[j] = i
                    hr_, hc_ = divmod(j, n1)
                    heapq.heappush(heap, (ng + math.hypot(hr_ - br, hc_ - bc) * cell, j))
        path = [b]
        while path[-1] != a and path[-1] in prev:
            path.append(prev[path[-1]])
        return path[::-1]


    def chaikin(pts, it=3):
        for _ in range(it):
            out = [pts[0]]
            for (x0, y0), (x1, y1) in zip(pts[:-1], pts[1:]):
                out += [(0.75 * x0 + 0.25 * x1, 0.75 * y0 + 0.25 * y1), (0.25 * x0 + 0.75 * x1, 0.25 * y0 + 0.75 * y1)]
            out.append(pts[-1])
            pts = out
        return pts


    def simplify(pts, tol):
        """Douglas-Peucker: tira o zigue-zague da grade mantendo as curvas do traçado."""
        if len(pts) < 3:
            return pts
        (x0, y0), (x1, y1) = pts[0], pts[-1]
        dx, dy = x1 - x0, y1 - y0
        ll = math.hypot(dx, dy) or 1e-6
        dmax, imax = 0.0, 0
        for i in range(1, len(pts) - 1):
            d = abs(dy * pts[i][0] - dx * pts[i][1] + x1 * y0 - y1 * x0) / ll
            if d > dmax:
                dmax, imax = d, i
        if dmax <= tol:
            return [pts[0], pts[-1]]
        return simplify(pts[:imax + 1], tol)[:-1] + simplify(pts[imax:], tol)


    def catmull(pts, n=10):
        """Curva Catmull-Rom passando pelos pontos simplificados."""
        if len(pts) < 3:
            return pts
        P = [pts[0]] + pts + [pts[-1]]
        out = []
        for i in range(1, len(P) - 2):
            p0, p1, p2, p3 = P[i - 1], P[i], P[i + 1], P[i + 2]
            for k in range(n):
                t = k / n
                t2, t3 = t * t, t * t * t
                out.append(tuple(0.5 * ((2 * p1[j]) + (-p0[j] + p2[j]) * t + (2 * p0[j] - 5 * p1[j] + 4 * p2[j] - p3[j]) * t2
                                        + (-p0[j] + 3 * p1[j] - 3 * p2[j] + p3[j]) * t3) for j in (0, 1)))
        out.append(pts[-1])
        return out


    def resample(pts, step):
        out = [pts[0]]
        acc = 0.0
        for (x0, y0), (x1, y1) in zip(pts[:-1], pts[1:]):
            seg = math.hypot(x1 - x0, y1 - y0)
            t = step - acc
            while t <= seg:
                out.append((x0 + (x1 - x0) * t / seg, y0 + (y1 - y0) * t / seg))
                t += step
            acc = (acc + seg) % step
        out.append(pts[-1])
        return out


    log("estradas (caminho de menor custo)")
    _gy, _gx = np.gradient(gblur(h, 2), STEP)
    slope_m = np.hypot(_gx, _gy).astype(np.float32)
    del _gy, _gx
    road_d = np.full(X.shape, 1e9, np.float32)
    road_z = np.zeros(X.shape, np.float32)
    road_half = np.zeros(X.shape, np.float32)
    ROAD_PATHS = []
    for rd in RD["list"]:
        half = (RD["main_width_m"] if rd["type"] == "main" else RD["sec_width_m"]) / 2
        cells = []
        for pa, pb in zip(rd["pts"][:-1], rd["pts"][1:]):
            ax, ay = px2m(pa)
            bx, by = px2m(pb)
            ia = int(round(ay / RT["grid_m"])) * nR1 + int(round(ax / RT["grid_m"]))
            ib = int(round(by / RT["grid_m"])) * nR1 + int(round(bx / RT["grid_m"]))
            seg = route(ia, ib)
            cells += seg if not cells else seg[1:]
        pts = [((i % nR1) * RT["grid_m"], (i // nR1) * RT["grid_m"]) for i in cells]
        pts = resample(catmull(simplify(pts, RT.get("simplify_m", 24.0))), STEP)
        P = np.array(pts, np.float32)
        # Meandro leve nos trechos planos (sem tirar a estrada da rampa nas encostas), preso nas pontas.
        if RT.get("meander_m", 0) > 0 and len(P) > 4:
            tng = np.gradient(P, axis=0)
            tng /= np.maximum(np.linalg.norm(tng, axis=1, keepdims=True), 1e-6)
            nrm = np.stack([-tng[:, 1], tng[:, 0]], axis=1)
            sarc = np.arange(len(P), dtype=np.float32) * STEP
            wob = (vnoise(sarc, np.full_like(sarc, 17.0), RT["meander_wavelength_m"], SEED + 95) - 0.5) * 2
            loc_sl = sample(slope_m, P[:, 0] / STEP, P[:, 1] / STEP)
            amp = RT["meander_m"] * smooth(0.15, 0.04, loc_sl) * smooth(0, 80, sarc) * smooth(sarc[-1], sarc[-1] - 80, sarc)
            P = (P + nrm * (wob * amp)[:, None]).astype(np.float32)
        # Perfil: altura do terreno ao longo do traçado, suavizada e com rampa máxima (corte/aterro suave).
        z = sample(h, P[:, 0] / STEP, P[:, 1] / STEP)
        k = np.exp(-0.5 * (np.arange(-30, 31) / 12.0) ** 2)
        k /= k.sum()
        z = np.convolve(np.pad(z, 30, mode="edge"), k, mode="valid")
        g_ = RT["max_grade"] * STEP
        for i in range(1, len(z)):
            z[i] = min(max(z[i], z[i - 1] - g_), z[i - 1] + g_)
        for i in range(len(z) - 2, -1, -1):
            z[i] = min(max(z[i], z[i + 1] - g_), z[i + 1] + g_)
        z = np.maximum(z, 1.0)
        R_ = half + RT["shoulder_m"]
        rp = int(math.ceil(R_ / STEP)) + 1
        for (x_, y_), zz in zip(P.tolist(), z.tolist()):
            ci, cj = int(round(y_ / STEP)), int(round(x_ / STEP))
            i0, i1 = max(ci - rp, 0), min(ci + rp + 1, MR)
            j0, j1 = max(cj - rp, 0), min(cj + rp + 1, MR)
            dd = np.hypot(X[i0:i1, j0:j1] - x_, Y[i0:i1, j0:j1] - y_)
            mm = dd < road_d[i0:i1, j0:j1]
            road_d[i0:i1, j0:j1] = np.where(mm, dd, road_d[i0:i1, j0:j1])
            road_z[i0:i1, j0:j1] = np.where(mm, zz, road_z[i0:i1, j0:j1])
            road_half[i0:i1, j0:j1] = np.where(mm, half, road_half[i0:i1, j0:j1])
        ROAD_PATHS.append((rd, P))
        log(f"  {rd['name']}: {len(P) * STEP / 1000:.1f} km")
    rdn = road_d + (fbm(X, Y, 40, SEED + 91, 3) - 0.5) * 3
    road = smooth(road_half + 1.5, road_half - 1.0, rdn) * (road_d < 1e8)
    shoulder = smooth(road_half + RT["shoulder_m"], road_half + 1.0, road_d) * (road_d < 1e8)
    h = h * (1 - shoulder) + road_z * shoulder
    detail *= 1 - shoulder
    del road_d, road_z, road_half

    log("mar")
    SEA = L["sea"]
    h_sea = SEA["shore_depth_m"] + (SEA["deep_m"] - SEA["shore_depth_m"]) * smooth(0.0, SEA["falloff_m"], -dcoast)
    s = smooth(-30.0, 15.0, dcoast)
    h = h * s + h_sea * (1 - s)
    del h_sea, s

    # ---------------------------------------------------------------- biomas finais e camadas

    log("biomas finais (montanha, vulcão, costa)")
    CB = L["coast_band"]
    not_cliff = np.ones(X.shape, np.float32)
    for c in L["cliff_coasts"]["list"]:
        cx_, cy_ = px2m(c["c"])
        not_cliff *= 1 - smooth(c["r_px"] * MPP, c["r_px"] * MPP * 0.7, np.hypot(X - cx_, Y - cy_))
    W_costa = smooth(CB["width_m"], CB["width_m"] * 0.35, dcoast) * smooth(CB["max_alt_m"] + 3, CB["max_alt_m"] - 2, h)
    W_costa = np.maximum(W_costa * not_cliff, (~land).astype(np.float32))
    W_vulc = W_vulc * (1 - W_costa * (~land))
    BW = {}
    keep = (1 - W_mont) * (1 - W_vulc)
    for b in seed_biomes:
        BW[b] = W[b] * keep
    BW["Montanhas"] = W_mont * (1 - W_vulc)
    BW["Vulcanico"] = W_vulc
    for b in list(BW):
        BW[b] = BW[b] * (1 - W_costa)
    BW["Costa"] = W_costa
    del W

    RL = L["roles"]


    def role_cfg(biome, role):
        cfg = dict(RL["default"].get(role, {}))
        cfg.update(RL.get(biome, {}).get(role, {}))
        return cfg


    log("papéis guiados pelo relevo")
    hb_ = gblur(h, 1.0)
    gy_, gx_ = np.gradient(hb_, STEP)
    slope = np.hypot(gx_, gy_)
    ridge = smooth(0.0, 4.0, gblur(h, 2) - gblur(h, 10))  # convexo (crista) > 0
    del hb_, gy_, gx_
    LW = {}
    for bi, (b, wb) in enumerate(sorted(BW.items())):
        m = wb > 1e-3
        if not m.any():
            continue
        roles = [r for r in ("Base", "Sec", "Solo", "Detalhe") if f"{b}_{r}" in LAYERS_AVAILABLE]
        if "Base" not in roles:
            log(f"AVISO: {b}_Base não existe no material; bioma ignorado")
            continue
        xb, yb, hb = X[m], Y[m], h[m]
        parts = {"Base": np.ones(xb.shape, np.float32)}
        for ri, role in enumerate(roles[1:]):
            cfg = role_cfg(b, role)
            sc = cfg.get("noise_w", 1.0) * fbm(xb, yb, cfg.get("scale_m", 150), SEED + 1000 + bi * 17 + ri * 5, 5)
            sc = sc + cfg.get("wet", 0) * wet[m] * 0.6
            sc = sc + cfg.get("slope", 0) * smooth(0.12, 0.45, slope[m]) * 0.6
            sc = sc + cfg.get("ridge", 0) * ridge[m] * 0.6
            thr = quantile_threshold(sc, np.ones(sc.shape, bool), cfg.get("coverage", 0.2))
            spread = cfg.get("soft", 0.04 + 0.04 * cfg.get("noise_w", 1.0))
            a = smooth(thr - spread, thr + spread, sc)
            if "alt_below" in cfg:
                a *= smooth(cfg["alt_below"] + 30, cfg["alt_below"] - 30, hb)
            if "alt_above" in cfg:
                a *= smooth(cfg["alt_above"] - 30, cfg["alt_above"] + 30, hb)
            for k_ in parts:
                parts[k_] *= 1 - a
            parts[role] = a
        for role, a in parts.items():
            full = np.zeros(X.shape, np.float32)
            full[m] = a * wb[m]
            LW[f"{b}_{role}"] = LW.get(f"{b}_{role}", 0) + full


    def overlay_layer(name, a):
        if name not in LAYERS_AVAILABLE:
            log(f"AVISO: camada {name} não existe no material (terrain_biomes.json); pulando")
            return
        for k_ in LW:
            LW[k_] = LW[k_] * (1 - a)
        LW[name] = LW.get(name, 0) + a


    overlay_layer(RV["bank_layer"], river_bank * land)
    overlay_layer(RD["layer"], road * land)
    del river_bank, road

    log(f"limite de {MAX_LAYERS} camadas por componente")
    names = sorted(LW)
    comp = (np.clip((X // COMP_Q).astype(np.int32), 0, NCOMP - 1) * NCOMP
            + np.clip((Y // COMP_Q).astype(np.int32), 0, NCOMP - 1)).ravel()
    Smat = np.stack([np.bincount(comp, weights=LW[n].ravel(), minlength=NCOMP * NCOMP) for n in names], axis=1)
    prio = np.array([3.0 if (n.endswith("_Base") or n in (RV["bank_layer"], RD["layer"])) else 1.0 for n in names])
    order = np.argsort(-(Smat * prio[None, :]), axis=1)
    allowed = np.zeros_like(Smat, bool)
    rows = np.arange(Smat.shape[0])[:, None]
    allowed[rows, order[:, :MAX_LAYERS]] = True
    allowed &= Smat > 0
    capped = int(((Smat > 0).sum(axis=1) > MAX_LAYERS).sum())
    allowed_px = {n: allowed[comp, i].reshape(X.shape) for i, n in enumerate(names)}
    leftover = np.zeros(X.shape, np.float32)
    for n in names:
        k = allowed_px[n]
        # Camada proibida no componente vizinho some aos poucos ANTES da borda (~30 m), sem degrau reto.
        fade = smooth(0.5, 0.95, gblur(k.astype(np.float32), 7.0)) * k
        drop = LW[n] * (1 - fade)
        LW[n] = LW[n] * fade
        base = n.split("_")[0] + "_Base"
        if base != n and base in LW:
            LW[base] = LW[base] + drop * allowed_px[base]
            drop = drop * ~allowed_px[base]
        leftover += drop
    dropped = float(leftover.max())
    del allowed_px, leftover
    tot = sum(LW.values())
    top = names[int(np.argmax([LW[n].sum() for n in names]))]
    LW[top] = np.where(tot < 1e-4, 1.0, LW[top])
    tot = sum(LW.values())
    for n in names:
        LW[n] = (LW[n] / tot).astype(np.float32)
    names = [n for n in names if LW[n].max() > 1e-3]
    log(f"{len(names)} camadas usadas; {capped} componentes cortados (maior peso sem Base para receber: {dropped:.2f})")

# ---------------------------------------------------------------- previews

COLORS = {"Planicies": (120, 150, 60), "Floresta": (35, 85, 40), "Pantano": (75, 95, 70), "Montanhas": (235, 235, 240),
          "Corrompido": (150, 30, 40), "Deserto": (205, 145, 70), "Silenciosas": (150, 170, 160), "Costa": (220, 200, 140),
          "Vulcanico": (55, 30, 25), "Classico": (170, 150, 120)}


def biome_rgb():
    rgb = np.zeros(X.shape + (3,), np.float32)
    for n in names:
        col = np.array(COLORS.get(n.split("_")[0], (255, 0, 255)), np.float32)
        rgb += LW[n][..., None] * col
    return rgb


def hillshade(hh):
    gy, gx = np.gradient(hh, STEP)
    nz = 1.0 / np.sqrt(gx * gx + gy * gy + 1)
    lx, ly, lz = -0.5, -0.6, 0.62
    return np.clip((-gx * lx - gy * ly + lz) * nz, 0, 1)


log("previews")
shade = hillshade(h)
sea_tint = np.array([20, 40, 70], np.float32)
rgb = biome_rgb()
# Rocha automática do material (inclinação), aproximada, para o preview não enganar.
rock = smooth(0.55, 0.9, slope)[..., None]
rgb = rgb * (1 - rock) + np.array([105, 100, 95], np.float32) * rock
rgb = np.where((h < 0)[..., None], rgb * 0.35 + sea_tint * 0.65, rgb)
pv = np.clip(rgb * (0.45 + 0.75 * shade[..., None]), 0, 255).astype(np.uint8)
Image.fromarray(pv).resize((1024, 1024), Image.LANCZOS).save(os.path.join(OUT, "preview", "biomas_relevo.png"))
hv = np.clip((h + 50) / 500 * 255, 0, 255).astype(np.uint8)
Image.fromarray(hv).resize((1024, 1024), Image.LANCZOS).save(os.path.join(OUT, "preview", "altura.png"))

# Sobreposição no mapa: biomas do mundo amostrados nas coordenadas do mapa, metade transparente.
mp = Image.open(L["map_image"]).convert("RGB")
mw, mh = mp.size
uu, vv = np.meshgrid(np.arange(mw, dtype=np.float32), np.arange(mh, dtype=np.float32))
gx_ = ((uu - CX) * MPP + SIZE / 2) / STEP
gy_ = ((vv - CY) * MPP + SIZE / 2) / STEP
inside = (gx_ >= 0) & (gx_ < MR - 1) & (gy_ >= 0) & (gy_ < MR - 1)
pv_f = pv.astype(np.float32)
samp = np.stack([sample(pv_f[..., k], gx_, gy_) for k in range(3)], axis=-1)
base = np.asarray(mp).astype(np.float32)
ov = np.where(inside[..., None], base * 0.45 + samp * 0.55, base * 0.3)
ovi = Image.fromarray(np.clip(ov, 0, 255).astype(np.uint8))
dr = ImageDraw.Draw(ovi)
for rd, P in ROAD_PATHS:
    pp = [((x_ - SIZE / 2) / MPP + CX, (y_ - SIZE / 2) / MPP + CY) for x_, y_ in P[::4].tolist()]
    dr.line(pp, fill=(255, 230, 120) if rd["type"] == "main" else (230, 200, 150), width=2)
for p in L["plateaus"]["list"]:
    x_, y_ = p["c"]
    dr.ellipse([x_ - 5, y_ - 5, x_ + 5, y_ + 5], outline=(255, 255, 255), width=2)
for p in L["poi"]["list"]:
    x_, y_ = p["p"]
    dr.rectangle([x_ - 3, y_ - 3, x_ + 3, y_ + 3], fill=(255, 60, 200))
    dr.text((x_ + 6, y_ - 6), p["name"], fill=(255, 220, 245))
ovi.save(os.path.join(OUT, "preview", "sobre_o_mapa.png"))

cov = {n: round(float(LW[n].mean() * 100), 2) for n in names}
report = {
    "resolucao": RES, "escala_z": SCALE_Z, "altura_min_m": round(float(h.min()), 1), "altura_max_m": round(float(h.max()), 1),
    "terra_pct": round(float(land.mean() * 100), 1), "camadas_pct": cov, "componentes_cortados": capped,
    "maior_peso_descartado": round(dropped, 3),
    "lagos": [{"nome": lk["name"], "centro_cm": [round((lk["_xy_m"][0] - SIZE / 2) * 100), round((lk["_xy_m"][1] - SIZE / 2) * 100)],
               "superficie_z_cm": round(lk["_surface_m"] * 100), "raio_cm": [round(lk["_r_m"][0] * 100), round(lk["_r_m"][1] * 100)]}
              for lk in L["lakes"]],
}
with open(os.path.join(OUT, "relatorio.json"), "w", encoding="utf-8") as f:
    json.dump(report, f, ensure_ascii=False, indent=2)
log(f"altura {report['altura_min_m']}..{report['altura_max_m']} m, terra {report['terra_pct']}%")

if PREVIEW_ONLY:
    log("fim (--preview: resolução cheia não gerada)")
    sys.exit(0)

# ---------------------------------------------------------------- resolução cheia

CH = 128  # linhas por bloco


def upsample_rows(field, y0, y1):
    """Bilinear da grade macro para as linhas y0..y1 da resolução cheia (fator STEP exato)."""
    yy = np.arange(y0, y1, dtype=np.float32) / STEP
    xx = np.arange(RES, dtype=np.float32) / STEP
    j0 = np.clip(np.floor(yy).astype(np.int32), 0, MR - 2)
    i0 = np.clip(np.floor(xx).astype(np.int32), 0, MR - 2)
    fy = (yy - j0)[:, None]
    fx = (xx - i0)[None, :]
    a = field[j0][:, i0]
    b = field[j0][:, i0 + 1]
    c = field[j0 + 1][:, i0]
    d = field[j0 + 1][:, i0 + 1]
    return (a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy


if PAINT:
    log("modo paint: heightmap não é gerado (o relevo é o esculpido)")
else:
    log("heightmap em resolução cheia")
    units_per_m = 100.0 * 128.0 / SCALE_Z
    hm = np.zeros((RES, RES), np.uint16)
    xs_full = np.arange(RES, dtype=np.float32)
    for y0 in range(0, RES, CH):
        y1 = min(RES, y0 + CH)
        hh = upsample_rows(h, y0, y1)
        dd = upsample_rows(detail, y0, y1)
        Xf, Yf = np.meshgrid(xs_full, np.arange(y0, y1, dtype=np.float32))
        hh += dd * (fbm(Xf, Yf, 28, SEED + 2001, 3) - 0.5) * 2.0
        hm[y0:y1] = np.clip(32768 + hh * units_per_m, 0, 65535).astype(np.uint16)
    hp = os.path.join(OUT, f"heightmap_{RES}.png")
    Image.fromarray(hm).save(hp)
    # RAW 16 bits little-endian: o que o MCP (edit_landscape import_heightmap) importa direto no landscape existente.
    hm.astype("<u2").tofile(os.path.join(OUT, f"heightmap_{RES}.r16"))
    del hm
    log(f"-> {hp}")

log(f"weightmaps em resolução cheia ({len(names)} camadas)")
wdir = os.path.join(OUT, "weight")
os.makedirs(wdir, exist_ok=True)
for fn in os.listdir(wdir):
    if fn.endswith(".png") or fn.endswith(".raw"):
        os.remove(os.path.join(wdir, fn))
mms = {n: np.lib.format.open_memmap(os.path.join(wdir, f"{n}.npy"), mode="w+", dtype=np.uint8, shape=(RES, RES)) for n in names}
for y0 in range(0, RES, CH):
    y1 = min(RES, y0 + CH)
    stack = np.stack([upsample_rows(LW[n], y0, y1) for n in names])
    stack /= np.maximum(stack.sum(axis=0), 1e-6)
    q = np.floor(stack * 255 + 0.5).astype(np.int16)
    diff = 255 - q.sum(axis=0)
    am = np.argmax(stack, axis=0)
    np.put_along_axis(q, am[None], np.take_along_axis(q, am[None], 0) + diff[None], 0)
    q = np.clip(q, 0, 255).astype(np.uint8)
    for i, n in enumerate(names):
        mms[n][y0:y1] = q[i]
for n in names:
    mm = mms.pop(n)
    mm.flush()
    Image.fromarray(np.array(mm)).save(os.path.join(wdir, f"{n}.png"))
    mm._mmap.close()  # o Windows não apaga arquivo mapeado
    del mm
    os.remove(os.path.join(wdir, f"{n}.npy"))
log(f"-> {wdir} ({len(names)} PNG)")
log("fim")
