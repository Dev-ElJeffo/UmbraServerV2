# terrain_masks.py — máscaras do material automático do terreno + prévia do mapa inteiro.
#
#   py -I tools/world/terrain_masks.py
#
# Lê tools/ue/terrain_biomes.json (bloco "auto"), tools/world/zones.json e out/zonas/{caminhos,rios,bancadas}.json.
# Grava em auto.mascaras_dir (todas cobrem exatamente o landscape: UV = (mundo_cm + 406400) / 812800):
#   T_Umbra_BiomeIdx.png   1024², SEM filtro: R = bioma A, G = bioma B (índice em auto.biomas)
#   T_Umbra_BiomeMix.png   1024², filtrada:   R = peso do bioma B (0..1). Borda das zonas ondulada por ruído.
#   T_Umbra_Caminhos.png   4096², filtrada:   R = estrada principal, G = leito + margem dos rios, B = trilha (secundárias + rampas)
#   T_Umbra_Paleta.png     8x8, SEM filtro:   linha = bioma; colunas (RGBA8):
#       c0  fatia base, sec, paredão, detalhe        c1  fatia base_baixa, estrada, praia, (livre)
#       c2  tile/10 cm base, sec, paredão, detalhe   c3  tint base RGB/2, A = cobertura do detalhe
#       c4  tint paredão RGB/2, A = alt_m/4          c5  alt_suave_m, sec_graus0, sec_graus1, paredao_graus0
#       c6  paredao_graus1, detalhe_escala_m/2, tile/10 base_baixa, (livre)
#   previa_auto_v2.png     mapa inteiro (4 m/px) com as MESMAS regras do material, cores médias das texturas + relevo
# Reimportar uma máscara substitui a anterior por inteiro: nada se acumula.
import json
import os
import sys

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
_argv = sys.argv[:]
sys.argv = sys.argv[:1]
import sculpt_zones as sz  # noqa: E402
sys.argv = _argv

CFG = json.load(open(os.path.join(HERE, "..", "ue", "terrain_biomes.json"), encoding="utf-8"))
A = CFG["auto"]
R = A["regras"]
OUT = A["mascaras_dir"]
EXT_M = 8128.0            # extensão do landscape (m); canto em mundo_cm = -406400
BIOMAS = A["biomas"]
SLICE = {s: i for i, s in enumerate(A["camadas"])}
ZONAS = os.path.join(os.path.dirname(sz.OUT), "zonas")


def log(msg):
    print("[mascaras] " + msg)


def smooth_noise(n, sigma_px, seed):
    rng = np.random.default_rng(seed)
    f = sz.gblur(rng.standard_normal((n, n)).astype(np.float32), sigma_px)
    return (f / max(float(f.std()), 1e-6)).astype(np.float32)


# ---------------------------------------------------------------- biomas

def biome_maps(n=1024):
    px = EXT_M / n
    zi = sz.zone_index((1017, 1017))                     # px8
    # zone_index só cresce 80 px a partir dos polígonos: o resto (mar aberto) fica −1, e −1 indexaria a ÚLTIMA
    # zona. Aqui cada ponto sem zona herda a mais próxima, sem limite.
    while (zi < 0).any():
        grown = zi.copy()
        p = np.pad(zi, 1, constant_values=-1)          # sem dar a volta no mapa (np.roll daria)
        for nb in (p[:-2, 1:-1], p[2:, 1:-1], p[1:-1, :-2], p[1:-1, 2:]):
            grown = np.where((grown < 0) & (nb >= 0), nb, grown)
        zi = grown
    zb = np.array([BIOMAS.index(z["pintura"]) for z in sz.Z["zones"]], np.int32)
    c = (np.arange(n, dtype=np.float32) + 0.5) * px      # m
    X, Y = np.meshgrid(c, c)
    amp = R["borda_ruido_m"]
    X = X + smooth_noise(n, 140.0 / px, 11) * amp * 0.5
    Y = Y + smooth_noise(n, 140.0 / px, 12) * amp * 0.5
    ix = np.clip((X / 8.0).astype(np.int32), 0, zi.shape[1] - 1)
    iy = np.clip((Y / 8.0).astype(np.int32), 0, zi.shape[0] - 1)
    bio = zb[zi[iy, ix]]
    sig = R["transicao_m"] / px / 2.0
    W = np.stack([sz.gblur((bio == b).astype(np.float32), sig) for b in range(len(BIOMAS))])
    W = np.clip(W, 0, None)
    order = np.argsort(-W, axis=0)
    a, b = order[0], order[1]
    wa = np.take_along_axis(W, a[None], 0)[0]
    wb = np.take_along_axis(W, b[None], 0)[0]
    mix = wb / np.maximum(wa + wb, 1e-6)
    mix = np.where(wb < 0.01, 0.0, mix)
    log(f"biomas: {n}² ({px:.2f} m/px), transição {R['transicao_m']} m")
    return a.astype(np.uint8), b.astype(np.uint8), mix.astype(np.float32)


# ---------------------------------------------------------------- caminhos e rios

def cm2px(p, n):
    return ((p[0] / 100.0 + EXT_M / 2) / EXT_M * n, (p[1] / 100.0 + EXT_M / 2) / EXT_M * n)


def path_mask(n=4096):
    px = EXT_M / n
    road = Image.new("L", (n, n), 0)      # estrada principal
    trail = Image.new("L", (n, n), 0)     # trilha: estradas secundárias + rampas das bancadas
    river = Image.new("L", (n, n), 0)
    dr, dt, dv = ImageDraw.Draw(road), ImageDraw.Draw(trail), ImageDraw.Draw(river)
    cams = json.load(open(os.path.join(ZONAS, "caminhos.json"), encoding="utf-8"))
    for c in cams:
        pts = [cm2px(p, n) for p in c["pts_cm"]]
        d = dr if c.get("tipo") == "principal" else dt
        d.line(pts, fill=255, width=max(1, int(round(c["largura_m"] / px))), joint="curve")
    nr = 0
    bpath = os.path.join(ZONAS, "bancadas.json")
    if os.path.isfile(bpath):
        for r in json.load(open(bpath, encoding="utf-8")).get("rampas", []):
            dt.line([cm2px(p, n) for p in r["pts_cm"]], fill=255,
                    width=max(1, int(round(R["rampa_largura_m"] / px))), joint="curve")
            nr += 1
    rios = json.load(open(os.path.join(ZONAS, "rios.json"), encoding="utf-8"))
    for r in rios:
        pts = r["pontos_cm"]
        wl = r.get("largura_cm", [600] * len(pts))
        for i in range(len(pts) - 1):
            w = (wl[min(i, len(wl) - 1)] / 100.0 + 2 * R["rio_margem_m"]) / px
            dv.line([cm2px(pts[i], n), cm2px(pts[i + 1], n)], fill=255, width=max(1, int(round(w))))
            r_ = w / 2
            x, y = cm2px(pts[i + 1], n)
            dv.ellipse([x - r_, y - r_, x + r_, y + r_], fill=255)
    soft = R["estrada_borda_m"] / px
    # borda pouco borrada: o material recorta a borda com ruído (nítida e irregular), não com desfoque
    rm = np.clip(sz.gblur(np.asarray(road, np.float32) / 255.0, soft), 0, 1)
    tm = np.clip(sz.gblur(np.asarray(trail, np.float32) / 255.0, soft), 0, 1)
    vm = np.clip(sz.gblur(np.asarray(river, np.float32) / 255.0, soft * 1.5), 0, 1)
    log(f"caminhos: {len(cams)} estradas, {nr} rampas, {len(rios)} rios ({px:.2f} m/px)")
    return rm, vm, tm


# ---------------------------------------------------------------- paleta

def pal(b, key, default=None):
    return A["paleta"][b].get(key, default)


def palette_image():
    img = np.zeros((8, 8, 4), np.uint8)
    q = lambda v: int(np.clip(round(v), 0, 255))  # noqa: E731
    for r, b in enumerate(BIOMAS):
        base, sec, par, det = pal(b, "base"), pal(b, "sec"), pal(b, "paredao"), pal(b, "detalhe")
        baixa = pal(b, "base_baixa", base)
        tb = pal(b, "tint_base", [1, 1, 1])
        tp = pal(b, "tint_paredao", [1, 1, 1])
        img[r, 0] = [SLICE[base[0]], SLICE[sec[0]], SLICE[par[0]], SLICE[det[0]]]
        img[r, 1] = [SLICE[baixa[0]], SLICE[pal(b, "estrada")], SLICE[pal(b, "praia")], 0]
        img[r, 2] = [q(base[1] / 10), q(sec[1] / 10), q(par[1] / 10), q(det[1] / 10)]
        img[r, 3] = [q(tb[0] * 127.5), q(tb[1] * 127.5), q(tb[2] * 127.5), q(pal(b, "detalhe_cobertura", 0.25) * 255)]
        img[r, 4] = [q(tp[0] * 127.5), q(tp[1] * 127.5), q(tp[2] * 127.5), q(pal(b, "alt_m", 0) / 4)]
        sg, pg = pal(b, "sec_graus"), pal(b, "paredao_graus")
        img[r, 5] = [q(pal(b, "alt_suave_m", 10)), q(sg[0]), q(sg[1]), q(pg[0])]
        img[r, 6] = [q(pg[1]), q(pal(b, "detalhe_escala_m", 60) / 2), q(baixa[1] / 10), 0]
    return img


# ---------------------------------------------------------------- prévia

def mean_colors():
    cols = {}
    for s in A["camadas"]:
        sid = s.replace(" ", "_")
        im = Image.open(os.path.join(CFG["packed_root"], sid, f"T_{sid}_BH.png")).convert("RGB").resize((16, 16))
        lin = (np.asarray(im, np.float32) / 255.0) ** 2.2
        cols[s] = lin.reshape(-1, 3).mean(0)
    return cols


def ss(e0, e1, x):
    return sz.ss(e0, e1, x)


def preview(a, b, mix, rm, vm):
    h = sz.load_rel4(A["relevo_previa"])[:2032, :2032]   # m acima do mar, 4 m/px
    n = h.shape[0]
    c = (np.arange(n, dtype=np.float32) + 0.5) * 4.0
    X, Y = np.meshgrid(c, c)
    i1 = np.clip((X / EXT_M * a.shape[0]).astype(np.int32), 0, a.shape[0] - 1)
    j1 = np.clip((Y / EXT_M * a.shape[0]).astype(np.int32), 0, a.shape[0] - 1)
    A_, B_, M_ = a[j1, i1], b[j1, i1], mix[j1, i1]
    i4 = np.clip((X / EXT_M * rm.shape[0]).astype(np.int32), 0, rm.shape[0] - 1)
    j4 = np.clip((Y / EXT_M * rm.shape[0]).astype(np.int32), 0, rm.shape[0] - 1)
    road, wet = rm[j4, i4], vm[j4, i4]
    gy, gx = np.gradient(sz.gblur(h, 0.7), 4.0)
    deg = np.degrees(np.arctan(np.hypot(gx, gy)))
    col = mean_colors()
    seabed = col[A["fundo_mar"]]
    riverbed = col[A["leito_rio"]]
    area = {}

    def biome_color(bi):
        bname = BIOMAS[bi]
        base, sec, par, det = pal(bname, "base"), pal(bname, "sec"), pal(bname, "paredao"), pal(bname, "detalhe")
        baixa = pal(bname, "base_baixa", base)
        tb = np.array(pal(bname, "tint_base", [1, 1, 1]), np.float32)
        tp = np.array(pal(bname, "tint_paredao", [1, 1, 1]), np.float32)
        k = np.ones(h.shape, np.float32)[..., None]
        cb = col[base[0]] * tb * k
        if pal(bname, "alt_m"):
            wa = ss(pal(bname, "alt_m") - pal(bname, "alt_suave_m", 10), pal(bname, "alt_m") + pal(bname, "alt_suave_m", 10), h)
            cb = col[baixa[0]] * tb * (1 - wa[..., None]) + cb * wa[..., None]
        nz = smooth_noise(n, pal(bname, "detalhe_escala_m", 60) / 4.0 / 2.0, 100 + bi)
        thr = np.quantile(nz, 1 - pal(bname, "detalhe_cobertura", 0.25))
        sd = R.get("detalhe_suave", 0.35)
        wd = (ss(thr - sd, thr + sd, nz) * R.get("detalhe_forca", 0.55))[..., None]
        cb = cb * (1 - wd) + col[det[0]] * tb * wd
        sg, pg = pal(bname, "sec_graus"), pal(bname, "paredao_graus")
        ws = ss(sg[0], sg[1], deg)[..., None]
        wp = ss(pg[0], pg[1], deg)[..., None]
        cb = cb * (1 - ws) + col[sec[0]] * tb * ws
        cb = cb * (1 - wp) + col[par[0]] * tp * wp
        cb = cb * (1 - road[..., None]) + col[pal(bname, "estrada")] * road[..., None]
        wb = (1 - ss(R["praia_m"], R["praia_m"] + R["praia_suave_m"], h))[..., None]
        cb = cb * (1 - wb) + col[pal(bname, "praia")] * wb
        return cb

    out = np.zeros(h.shape + (3,), np.float32)
    for bi in range(len(BIOMAS)):
        sel_a = (A_ == bi)
        sel_b = (B_ == bi) & (M_ > 0)
        if not (sel_a.any() or sel_b.any()):
            continue
        cb = biome_color(bi)
        w = np.where(sel_a, 1 - M_, 0) + np.where(sel_b, M_, 0)
        out += cb * w[..., None]
        area[BIOMAS[bi]] = float((sel_a & (h > 0)).mean())
    deep = (1 - ss(-4.0, 0.0, h))[..., None]
    out = out * (1 - deep) + seabed * deep
    out = out * (1 - wet[..., None]) + riverbed * wet[..., None]
    # relevo (luz de noroeste) e água por cima para ler a costa
    nx, ny = -gx, -gy
    shade = np.clip((nx * -0.6 + ny * -0.6 + 1.2) / np.sqrt(nx * nx + ny * ny + 1.44) / 1.2, 0, 1)
    out = out * (0.45 + 0.75 * shade[..., None])
    water = np.clip(-h / 6.0, 0, 0.75)[..., None]
    out = out * (1 - water) + np.array([0.02, 0.07, 0.12]) * water
    srgb = (np.clip(out, 0, 1) ** (1 / 2.2) * 255).astype(np.uint8)
    Image.fromarray(srgb, "RGB").save(os.path.join(OUT, "previa_auto_v2.png"))
    st = {"declive_medio_graus": float(deg[h > 0].mean()),
          "encosta_pct": float((deg[h > 0] > 20).mean() * 100),
          "paredao_pct": float((deg[h > 0] > 38).mean() * 100),
          "estrada_pct": float((road[h > 0] > 0.5).mean() * 100),
          "area_bioma_pct": {k: round(v * 100, 1) for k, v in area.items()}}
    log("prévia: " + json.dumps(st, ensure_ascii=False))


def main():
    os.makedirs(OUT, exist_ok=True)
    a, b, mix = biome_maps()
    Image.fromarray(np.dstack([a, b, np.zeros_like(a), np.full_like(a, 255)]), "RGBA").save(
        os.path.join(OUT, "T_Umbra_BiomeIdx.png"))
    m8 = (mix * 255).round().astype(np.uint8)
    Image.fromarray(np.dstack([m8, m8, m8]), "RGB").save(os.path.join(OUT, "T_Umbra_BiomeMix.png"))
    rm, vm, tm = path_mask()
    Image.fromarray(np.dstack([(rm * 255).astype(np.uint8), (vm * 255).astype(np.uint8),
                               (tm * 255).astype(np.uint8)]), "RGB").save(os.path.join(OUT, "T_Umbra_Caminhos.png"))
    rm = np.maximum(rm, tm)
    Image.fromarray(palette_image(), "RGBA").save(os.path.join(OUT, "T_Umbra_Paleta.png"))
    log(f"máscaras em {OUT}")
    preview(a, b, mix, rm, vm)


if __name__ == "__main__":
    main()
