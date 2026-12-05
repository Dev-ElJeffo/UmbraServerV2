# sculpt_zones.py — zonas do mundo de Arraxis: mapa, relevo desenhado por zona, acessos, spots e spawns.
#
# Lê tools/world/zones.json e o relevo exportado do landscape (export_heightmap, RAW 16 bits LE, 8129²,
# escala Z 200) e gera, em D:/UmbraArt/terrain/world/out/zonas/:
#   mapa_zonas.png   zonas coloridas sobre o relevo, com conexões planejadas
#   zonas.json       por zona: área, altura, % andável e centro (em cm do mundo, para os marcadores no UE)
#
#   py tools/world/sculpt_zones.py mapa <relevo.raw>
#   py tools/world/sculpt_zones.py esculpir <relevo_atual.raw> <base_atual.raw> <base_nova.raw>
import json
import os
import sys
from collections import deque

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
Z = json.load(open(os.path.join(HERE, "zones.json"), encoding="utf-8"))
OUT = "D:/UmbraArt/terrain/world/out/zonas"
N = 8129
S = 8                      # px8: 1 px = 8 m
SEA = float(Z["sea_level_m"])
WALK_SLOPE = 0.85          # ~40°: acima disso o personagem não sobe
COLORS = [(230, 90, 90), (240, 200, 80), (120, 200, 90), (90, 170, 230), (190, 120, 230), (240, 140, 60),
          (80, 210, 190), (220, 220, 220), (200, 80, 160), (150, 220, 120), (250, 230, 150), (90, 120, 230),
          (170, 200, 230), (200, 60, 60)]


def load_rel(path):
    """Altura em m acima do mar na grade px8."""
    raw = np.fromfile(path, "<u2").reshape(N, N)[::S, ::S]
    return (raw.astype(np.float32) - 32768) / 64.0 - SEA


def zone_index(shape):
    """Mapa px8 -> índice da zona (−1 = nenhuma). Primeira zona da lista vence."""
    img = Image.new("I", (shape[1], shape[0]), -1)
    d = ImageDraw.Draw(img)
    for k in reversed(range(len(Z["zones"]))):
        d.polygon([tuple(p) for p in Z["zones"][k]["poly"]], fill=k)
    zi = np.asarray(img).astype(np.int32).copy()
    # Terra fora dos polígonos (costas, cantos entre zonas) vai para a zona mais próxima (dilatação).
    for _ in range(80):
        free = zi < 0
        if not free.any():
            break
        grown = zi.copy()
        for sh in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nb = np.roll(zi, sh, axis=(0, 1))
            grown = np.where(free & (grown < 0) & (nb >= 0), nb, grown)
        zi = grown
    return zi


def walk_components(h):
    walk = None
    gy, gx = np.gradient(h, float(S))
    walk = (np.hypot(gx, gy) < WALK_SLOPE) & (h > 0.5)
    H, W = walk.shape
    wl = walk.tolist()
    lab = [[0] * W for _ in range(H)]
    cid = 0
    for i in range(H):
        for j in range(W):
            if wl[i][j] and not lab[i][j]:
                cid += 1
                q = deque([(i, j)])
                lab[i][j] = cid
                while q:
                    a, b = q.popleft()
                    for x, y in ((a + 1, b), (a - 1, b), (a, b + 1), (a, b - 1)):
                        if 0 <= x < H and 0 <= y < W and wl[x][y] and not lab[x][y]:
                            lab[x][y] = cid
                            q.append((x, y))
    return walk, np.array(lab, np.int32)


def cmd_mapa(rel_path):
    os.makedirs(OUT, exist_ok=True)
    h = load_rel(rel_path)
    zi = zone_index(h.shape)
    walk, lab = walk_components(h)
    gy, gx = np.gradient(h, float(S))
    sh = np.clip((gx * 0.5 + gy * 0.6 + 0.62) / np.sqrt(gx * gx + gy * gy + 1), 0, 1)
    img = np.zeros(h.shape + (3,), np.float32) + 110
    for k in range(len(Z["zones"])):
        img[zi == k] = COLORS[k % len(COLORS)]
    img[~walk & (h > 0)] *= 0.45
    img[h <= 0] = (25, 45, 80)
    img = np.clip(img * (0.45 + 0.6 * sh[..., None]), 0, 255).astype(np.uint8)
    im = Image.fromarray(img)
    dr = ImageDraw.Draw(im)
    try:
        from PIL import ImageFont
        font = ImageFont.truetype("C:/Windows/Fonts/arial.ttf", 11)
    except OSError:
        font = None
    info = []
    for k, z in enumerate(Z["zones"]):
        m = (zi == k) & (h > 0)
        if not m.any():
            continue
        ii, jj = np.where(m)
        wm = m & walk
        comps = np.bincount(lab[wm].ravel()) if wm.any() else np.zeros(1)
        biggest = float(comps[1:].max() * S * S / 1e6) if comps.size > 1 else 0.0
        cy, cx = float(ii.mean()), float(jj.mean())
        info.append({"id": z["id"], "nome": z["nome"], "nivel": z["nivel"],
                     "area_km2": round(float(m.sum() * S * S / 1e6), 2),
                     "andavel_pct": round(float(wm.sum() / m.sum() * 100), 1),
                     "maior_area_andavel_km2": round(biggest, 2),
                     "pedacos_andaveis": int((comps[1:] * S * S > 20000).sum()) if comps.size > 1 else 0,
                     "altura_m": [round(float(np.percentile(h[m], 10))), round(float(np.median(h[m]))),
                                  round(float(np.percentile(h[m], 90)))],
                     "centro_cm": [round((cx * S - 4064) * 100), round((cy * S - 4064) * 100),
                                   round((float(h[int(cy), int(cx)]) + SEA) * 100 + 4000)]})
        dr.text((cx - 30, cy - 6), f'{z["id"]} {z["nome"][:22]}', fill=(255, 255, 255), font=font)
        dr.text((cx - 30, cy + 6), f'nível {z["nivel"]}', fill=(255, 240, 180), font=font)
    for c in Z["conexoes"]:
        x, y = c["p"]
        dr.ellipse([x - 5, y - 5, x + 5, y + 5], outline=(255, 255, 0), width=2)
    im.save(os.path.join(OUT, "mapa_zonas.png"))
    with open(os.path.join(OUT, "zonas.json"), "w", encoding="utf-8") as f:
        json.dump(info, f, ensure_ascii=False, indent=1)
    for z in info:
        print(f'{z["id"]} {z["nome"][:30]:30s} {z["area_km2"]:5.2f} km²  andável {z["andavel_pct"]:5.1f}%  '
              f'maior pedaço {z["maior_area_andavel_km2"]:4.2f} km² ({z["pedacos_andaveis"]} pedaços)  alt {z["altura_m"]}')


# ================================================================ esculpir (relevo, spots, acessos, spawns)
#
#   py tools/world/sculpt_zones.py esculpir <relevo_atual.raw> <base_atual.raw> <base_nova.raw>
#
# Ordem: relevo desenhado (zones.json -> relevo) -> spots por zona -> rampas (conexões + pedaços ilhados de
# cada zona) -> validação de acesso -> spawns. Trabalha numa grade de 4 m; a diferença final é somada à base
# (o import do MCP grava na camada da base; a Escultura do usuário fica intacta).

G4 = 4.0
GRADE = 0.3          # inclinação máxima das passagens (30% ≈ 17°)
RAMP_W = 34.0        # largura útil da passagem (m): larga, com cara de encosta
RAMP_SH = 25.0       # ombro mínimo de transição (m)
SHOULDER_SLOPE = 0.5 # inclinação máxima das laterais da rampa
SHOULDER_MAX = 90.0  # ombro máximo (m)
LEG_GAP = 38.0       # distância mínima entre pernas do ziguezague (m)
MIN_PIECE_KM2 = 0.03

CRIATURAS = {
    "Planicies": ["lobos cinzentos", "javalis", "bandidos da estrada"],
    "Floresta": ["aranhas da sombra", "lobos sombrios", "ents corrompidos"],
    "Pantano": ["afogados", "sapos-gigantes", "bruxas do lodo"],
    "Corrompido": ["abominações", "cultistas rubros", "carniçais"],
    "Deserto": ["escorpiões", "saqueadores", "elementais de cinza"],
    "Silenciosas": ["espectros", "ecos silenciosos", "guardiões de névoa"],
    "Montanhas": ["trolls da pedra", "grifos", "anões renegados"],
    "Costa": ["caranguejos-couraça", "piratas", "serpentes da maré"],
}


def ss(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0, 1)
    return t * t * (3 - 2 * t)


def gblur(a, sigma):
    n0, n1 = a.shape
    fy = np.fft.fftfreq(n0)[:, None]
    fx = np.fft.rfftfreq(n1)[None, :]
    k = np.exp(-2 * (np.pi * sigma) ** 2 * (fx * fx + fy * fy))
    return np.fft.irfft2(np.fft.rfft2(a) * k, s=a.shape).astype(np.float32)


def load_rel4(path):
    raw = np.fromfile(path, "<u2").reshape(N, N)[::4, ::4]
    return (raw.astype(np.float32) - 32768) / 64.0 - SEA


def p4(p):
    return (float(p[0]) * 2.0, float(p[1]) * 2.0)


def label4(walk):
    H, W = walk.shape
    wl = walk.tolist()
    lab = [[0] * W for _ in range(H)]
    sizes = [0]
    cid = 0
    for i in range(H):
        row = wl[i]
        for j in range(W):
            if row[j] and not lab[i][j]:
                cid += 1
                q = deque([(i, j)])
                lab[i][j] = cid
                n = 1
                while q:
                    a, b = q.popleft()
                    for x, y in ((a + 1, b), (a - 1, b), (a, b + 1), (a, b - 1)):
                        if 0 <= x < H and 0 <= y < W and wl[x][y] and not lab[x][y]:
                            lab[x][y] = cid
                            n += 1
                            q.append((x, y))
                sizes.append(n)
    return np.array(lab, np.int32), np.array(sizes, np.int64)


def walk_of(h):
    gy, gx = np.gradient(h, G4)
    return (np.hypot(gx, gy) < WALK_SLOPE) & (h > 0.5)


def seg_field(pts, x0, y0, x1, y1):
    """Na janela [y0:y1, x0:x1] (px4): distância (m) até a polilinha e posição ao longo dela (m)."""
    yy, xx = np.mgrid[y0:y1, x0:x1].astype(np.float32)
    best = np.full(xx.shape, 1e9, np.float32)
    along = np.zeros(xx.shape, np.float32)
    acc = 0.0
    for (ax, ay), (bx, by) in zip(pts[:-1], pts[1:]):
        dx, dy = bx - ax, by - ay
        ll = max(dx * dx + dy * dy, 1e-6)
        t = np.clip(((xx - ax) * dx + (yy - ay) * dy) / ll, 0, 1)
        d = np.hypot(xx - (ax + t * dx), yy - (ay + t * dy)) * G4
        m = d < best
        best = np.where(m, d, best)
        along = np.where(m, (acc + t * np.sqrt(ll)) * G4, along)
        acc += float(np.sqrt(ll))
    return best, along, acc * G4


def window(pts, pad_m, shape):
    xs = [p[0] for p in pts]
    ys = [p[1] for p in pts]
    pad = int(pad_m / G4) + 2
    return (max(int(min(xs)) - pad, 0), max(int(min(ys)) - pad, 0),
            min(int(max(xs)) + pad + 1, shape[1]), min(int(max(ys)) + pad + 1, shape[0]))


def disc(h, c4, r_m):
    x0, y0, x1, y1 = window([c4], r_m, h.shape)
    yy, xx = np.mgrid[y0:y1, x0:x1].astype(np.float32)
    return (x0, y0, x1, y1), np.hypot(xx - c4[0], yy - c4[1]) * G4


def poly_mask(shape, poly_px8):
    img = Image.new("F", (shape[1], shape[0]), 0.0)
    ImageDraw.Draw(img).polygon([p4(p) for p in poly_px8], fill=1.0)
    return np.asarray(img, np.float32) > 0.5


def dilate_dist(seed, max_cells):
    """Distância (m) até 'seed' por dilatação alternando vizinhança 4/8 (≈ octógono), até max_cells."""
    dd = np.where(seed, 0.0, np.inf).astype(np.float32)
    fr = seed.copy()
    for k in range(1, max_cells):
        f = fr.copy()
        f[1:, :] |= fr[:-1, :]
        f[:-1, :] |= fr[1:, :]
        f[:, 1:] |= fr[:, :-1]
        f[:, :-1] |= fr[:, 1:]
        if k % 2 == 0:
            f[1:, 1:] |= fr[:-1, :-1]
            f[:-1, :-1] |= fr[1:, 1:]
            f[1:, :-1] |= fr[:-1, 1:]
            f[:-1, 1:] |= fr[1:, :-1]
        new = f & ~fr
        if not new.any():
            break
        dd[new] = k * G4 * 0.92
        fr = f
    dd[np.isinf(dd)] = max_cells * G4
    return dd


def suavizar(h, cfg, keep):
    """Penhascos altos viram encosta: onde o desnível local (janela de ~janela_m) passa de relevo_min_m, erosão
    térmica com talus (inclinação de repouso). Degraus menores ficam. Roda numa grade de 16 m (rápido para
    paredões grandes) e depois um acabamento na grade de 4 m. 'keep' (0..1) protege cidades e lagos."""
    k = 4
    H, W = h.shape
    Hc, Wc = H // k, W // k
    hc = h[:Hc * k, :Wc * k].reshape(Hc, k, Wc, k).mean(axis=(1, 3))
    r = max(int(cfg["janela_m"] / (G4 * k) / 2), 1)
    mx = hc.copy()
    mn = hc.copy()
    for _ in range(r):
        for arr, fn in ((mx, np.maximum), (mn, np.minimum)):
            a2 = arr.copy()
            a2[1:, :] = fn(a2[1:, :], arr[:-1, :])
            a2[:-1, :] = fn(a2[:-1, :], arr[1:, :])
            a2[:, 1:] = fn(a2[:, 1:], arr[:, :-1])
            a2[:, :-1] = fn(a2[:, :-1], arr[:, 1:])
            arr[:] = a2
    relief = mx - mn
    keep_c = keep[:Hc * k, :Wc * k].reshape(Hc, k, Wc, k).max(axis=(1, 3))
    m = ss(cfg["relevo_min_m"], cfg["relevo_full_m"], relief) * (1 - keep_c)
    m = np.clip(gblur(m, 2.0) * 1.3, 0, 1)
    h0c = hc.copy()
    T = cfg["talus"] * G4 * k
    for _ in range(cfg["iter_16m"]):
        for ax in (0, 1):
            d_ = np.diff(hc, axis=ax)
            mm = np.minimum(m[1:, :], m[:-1, :]) if ax == 0 else np.minimum(m[:, 1:], m[:, :-1])
            ex = np.sign(d_) * np.maximum(np.abs(d_) - T, 0) * 0.25 * mm
            if ax == 0:
                hc[1:, :] -= ex
                hc[:-1, :] += ex
            else:
                hc[:, 1:] -= ex
                hc[:, :-1] += ex
    dc = hc - h0c
    # sobe para 4 m (bilinear)
    yy = (np.arange(H, dtype=np.float32) + 0.5) / k - 0.5
    xx = (np.arange(W, dtype=np.float32) + 0.5) / k - 0.5
    j0 = np.clip(np.floor(yy).astype(int), 0, Hc - 2)
    i0 = np.clip(np.floor(xx).astype(int), 0, Wc - 2)
    fy = np.clip(yy - j0, 0, 1)[:, None]
    fx = np.clip(xx - i0, 0, 1)[None, :]
    up = ((dc[j0][:, i0] * (1 - fx) + dc[j0][:, i0 + 1] * fx) * (1 - fy)
          + (dc[j0 + 1][:, i0] * (1 - fx) + dc[j0 + 1][:, i0 + 1] * fx) * fy)
    h += up.astype(np.float32)
    mf = np.repeat(np.repeat(m, k, 0), k, 1)
    mf = np.pad(mf, ((0, H - mf.shape[0]), (0, W - mf.shape[1])), mode="edge")
    T4 = cfg["talus"] * G4
    for _ in range(cfg["iter_4m"]):
        for ax in (0, 1):
            d_ = np.diff(h, axis=ax)
            mm = np.minimum(mf[1:, :], mf[:-1, :]) if ax == 0 else np.minimum(mf[:, 1:], mf[:, :-1])
            ex = np.sign(d_) * np.maximum(np.abs(d_) - T4, 0) * 0.25 * mm
            if ax == 0:
                h[1:, :] -= ex
                h[:-1, :] += ex
            else:
                h[:, 1:] -= ex
                h[:, :-1] += ex
    return float((np.abs(up) > 1).mean() * 100)


def feat_relevo(h, f, noise):
    t = f["tipo"]
    if t == "mover_ilha":
        # Recorta a ilha (terra + plataforma rasa dentro do polígono), refaz o fundo no lugar e cola deslocada.
        inside = poly_mask(h.shape, f["poly"])
        m = (inside & (h > f.get("corte_m", -15))).astype(np.float32)
        ms = np.clip(gblur(m, 6.0) * 1.4, 0, 1)
        far = 1 - np.clip(gblur(m, 6.0) * 1.5, 0, 1)
        num = gblur(h * far, 60.0)
        den = gblur(far, 60.0)
        seabed = num / np.maximum(den, 1e-4)
        piece = h.copy()
        h[:] = h * (1 - ms) + np.minimum(seabed, -20.0) * ms
        dx, dy = int(round(f["dx_m"] / G4)), int(round(f["dy_m"] / G4))
        ps = np.roll(np.roll(piece, dy, 0), dx, 1)
        mss = np.roll(np.roll(ms, dy, 0), dx, 1)
        h[:] = np.where(mss > 0, h * (1 - mss) + np.maximum(h, ps) * mss, h)
    elif t == "dunas":
        # Campo de dunas: ondas alongadas (comprimento_m, direção dir_graus) com crista torta, só em terra.
        inside = poly_mask(h.shape, f["poly"]).astype(np.float32)
        w = np.clip(gblur(inside, f.get("borda_m", 120) / G4 / 2.5), 0, 1) * (h > 2.0)
        yy, xx = np.mgrid[0:h.shape[0], 0:h.shape[1]].astype(np.float32)
        th = np.radians(f["dir_graus"])
        ph = (xx * np.cos(th) + yy * np.sin(th)) * G4 / f["comprimento_m"] + noise * 1.5
        onda = (0.5 + 0.5 * np.sin(2 * np.pi * ph)) ** 2
        campo = np.clip(0.5 + noise, 0, 1)
        h += f["alt_m"] * onda * campo * w
    elif t == "colinas":
        # Colinas/montículos espalhados dentro do polígono (posições fixas pela semente), só em terra.
        inside = poly_mask(h.shape, f["poly"])
        ys, xs = np.where(inside)
        if xs.size:
            r_ = np.random.default_rng(f.get("semente", 7))
            for _ in range(f["n"]):
                k = int(r_.integers(xs.size))
                c = (float(xs[k]), float(ys[k]))
                rr = float(r_.uniform(*f["r_m"]))
                aa = float(r_.uniform(*f["alt_m"]))
                (x0, y0, x1, y1), d = disc(h, c, rr * 1.2)
                hw = h[y0:y1, x0:x1]
                bump = aa * ss(rr, rr * 0.15, d + noise[y0:y1, x0:x1] * rr * 0.25) ** 1.4
                h[y0:y1, x0:x1] = hw + bump * (hw > 1.0)
    elif t == "enseada":
        # Enseada: a costa entra em baia rasa (fundo -prof_m) num disco de r_m.
        c = p4(f["c"])
        (x0, y0, x1, y1), d = disc(h, c, f["r_m"] * 1.4)
        hw = h[y0:y1, x0:x1]
        w = ss(f["r_m"], f["r_m"] * 0.45, d + noise[y0:y1, x0:x1] * f["r_m"] * 0.3)
        h[y0:y1, x0:x1] = np.minimum(hw, hw * (1 - w) + (-f["prof_m"]) * w)
    elif t == "mover_macico":
        # Leva um maciço (o que sobe acima do chão do entorno) para outro lugar. O chão do entorno vem de uma
        # interpolação suave das bordas (convolução normalizada); o lugar antigo fica nesse chão.
        inside = poly_mask(h.shape, f["poly"])
        m = inside.astype(np.float32)
        ms = np.clip(gblur(m, 6.0) * 1.3, 0, 1)
        far = 1 - np.clip(gblur(m, 10.0) * 1.6, 0, 1)
        base = gblur(h * far, 60.0) / np.maximum(gblur(far, 60.0), 1e-4)
        piece = np.clip(h - base, 0, None) * ms
        h -= piece
        dx, dy = int(round(f.get("dx_m", 0) / G4)), int(round(f["dy_m"] / G4))
        h += np.roll(np.roll(piece, dy, 0), dx, 1)
    elif t == "expandir":
        # Terra nova sobre o mar dentro do polígono: sobe devagar da costa nova (borda do polígono) até teto_m,
        # e o fundo do mar logo fora ganha uma plataforma rasa (sem paredão submerso).
        inside = poly_mask(h.shape, f["poly"])
        din = dilate_dist(~inside, int(f["largura_m"] * 1.4 / G4) + 2)
        dout = dilate_dist(inside, int(320 / G4))
        prof = (f["costa_m"] + f["inclinacao"] * din + f["ondulacao_m"] * noise) * inside
        # teto: nunca acima da terra vizinha (+5 m), para a terra nova não fazer lombada na costa antiga baixa
        landm = (h > 0).astype(np.float32)
        adj = gblur(np.maximum(h, 0) * landm, 40.0) / np.maximum(gblur(landm, 40.0), 1e-3)
        teto = np.minimum(f["teto_m"], adj + 5.0)
        prof = np.minimum(prof, teto + f["ondulacao_m"] * noise)
        shelf = (-1.5 - 0.12 * dout) * (~inside)
        tgt = np.where(inside, prof, shelf)
        h[:] = np.maximum(h, tgt)
    if t == "costa_gradual":
        line = [p4(p) for p in f["linha"]]
        img = Image.new("F", (h.shape[1], h.shape[0]), 0.0)
        ImageDraw.Draw(img).polygon([p4(p) for p in f["mascara"]], fill=1.0)
        w = gblur(np.asarray(img, np.float32), f["borda_m"] / G4 / 2.5)
        x0, y0, x1, y1 = window([p4(p) for p in f["mascara"]], f["borda_m"] * 1.5, h.shape)
        d, _, _ = seg_field(line, x0, y0, x1, y1)
        yy, xx = np.mgrid[y0:y1, x0:x1].astype(np.float32)
        ly = np.interp(xx, [p[0] for p in line], [p[1] for p in line])
        dm = np.where(yy < ly, d, -d)  # > 0 em terra (norte da linha)
        hw = h[y0:y1, x0:x1]
        prof = (1.0 + f["praia_alt_m"] * ss(0, f["praia_m"], dm)
                + (f["plano_alt_m"] - f["praia_alt_m"]) * ss(f["praia_m"], f["plano_m"], dm)
                + 2.0 * noise[y0:y1, x0:x1] * ss(f["praia_m"], f["plano_m"], dm))
        e = ss(f["plano_m"], f["emenda_m"], dm)
        tgt_land = prof * (1 - e) + hw * e
        tgt_sea = np.maximum(-1.5 - f["fundo_inclinacao"] * np.abs(dm), hw)
        tgt = np.where(dm >= 0, tgt_land, np.minimum(tgt_sea, -0.8))
        ww = w[y0:y1, x0:x1]
        h[y0:y1, x0:x1] = hw * (1 - ww) + tgt * ww
    elif t in ("plato", "anfiteatro"):
        c = p4(f["c"])
        (x0, y0, x1, y1), d = disc(h, c, f["r_m"] + f["borda_m"] + 8)
        hw = h[y0:y1, x0:x1]
        alt = f.get("alt_m", f.get("chao_m"))
        if alt == "auto":
            alt = max(float(np.median(hw[d < f["r_m"]])), 5.0)
        w = ss(f["r_m"] + f["borda_m"], f["r_m"], d)
        h[y0:y1, x0:x1] = hw * (1 - w) + alt * w
        f["_alt"] = float(alt)
    elif t == "corte":
        pts = [p4(p) for p in f["pts"]]
        x0, y0, x1, y1 = window(pts, f["largura_m"], h.shape)
        d, _, _ = seg_field(pts, x0, y0, x1, y1)
        hw = h[y0:y1, x0:x1]
        w = ss(f["largura_m"] / 2 + 14, f["largura_m"] / 2, d)
        h[y0:y1, x0:x1] = np.minimum(hw, hw * (1 - w) + f["chao_m"] * w)
    elif t == "agulha":
        c = p4(f["c"])
        (x0, y0, x1, y1), d = disc(h, c, f["r_m"] * 1.5)
        add = f["alt_m"] * ss(f["r_m"], 0, d) ** 0.55 * (0.85 + 0.3 * (noise[y0:y1, x0:x1] * 0.5 + 0.5))
        h[y0:y1, x0:x1] += add
    elif t == "cratera":
        c = p4(f["c"])
        (x0, y0, x1, y1), d = disc(h, c, f["r_m"] * 1.8)
        h[y0:y1, x0:x1] += (-f["prof_m"] * ss(f["r_m"], f["r_m"] * 0.4, d)
                            + f["borda_m"] * np.exp(-((d - f["r_m"]) / (f["r_m"] * 0.25)) ** 2))


def stamp_spot(h, tipo, c4, noise):
    if tipo in ("clareira", "arena"):
        r = 45.0 if tipo == "clareira" else 55.0
        (x0, y0, x1, y1), d = disc(h, c4, r + 30)
        hw = h[y0:y1, x0:x1]
        alt = float(np.median(hw[d < r])) - (5.0 if tipo == "arena" else 0.0)
        w = ss(r + 20, r, d)
        hw = hw * (1 - w) + alt * w
        if tipo == "arena":
            hw = hw + 3.5 * np.exp(-((d - r - 8) / 7.0) ** 2)
        h[y0:y1, x0:x1] = hw
    elif tipo == "mirante":
        (x0, y0, x1, y1), d = disc(h, c4, 50)
        h[y0:y1, x0:x1] += 15.0 * ss(45, 15, d)
    elif tipo == "depressao":
        (x0, y0, x1, y1), d = disc(h, c4, 60)
        h[y0:y1, x0:x1] -= 8.0 * ss(55, 20, d)
    elif tipo == "rochedo":
        (x0, y0, x1, y1), d = disc(h, c4, 26)
        h[y0:y1, x0:x1] += 25.0 * ss(20, 0, d) ** 0.5 * (0.8 + 0.4 * (noise[y0:y1, x0:x1] * 0.5 + 0.5))


def build_ramp(h, A, B, hA, hB, core=None):
    """Rampa de A até B (px4) com inclinação máxima GRADE; ziguezague quando a distância não basta.
    Devolve a polilinha (px4), a máscara de influência (para afastar spawns) e o comprimento (m)."""
    ax, ay = A
    bx, by = B
    D = float(np.hypot(bx - ax, by - ay)) * G4
    Lr = abs(hB - hA) / GRADE
    u = np.array([bx - ax, by - ay], np.float32) / max(D / G4, 1e-6)
    v = np.array([-u[1], u[0]], np.float32)
    # Passagem larga e curta: reta com uma curva suave no meio (sem ziguezague).
    mid = np.array([(ax + bx) / 2, (ay + by) / 2], np.float32) + v * (D * 0.08 / G4)
    pts = [(ax, ay), (float(mid[0]), float(mid[1])), (bx, by)]
    x0, y0, x1, y1 = window(pts, RAMP_W / 2 + SHOULDER_MAX, h.shape)
    d, along, total = seg_field(pts, x0, y0, x1, y1)
    d = d + 6.0 * np.sin(along / 37.0) + 4.0 * np.sin(along / 13.0 + 1.3)  # borda irregular
    tt = np.clip(along / max(total, 1e-3), 0, 1)
    tgt = hA + (hB - hA) * (0.3 * ss(0, 1, tt) + 0.7 * tt)  # pontas um pouco mais suaves
    # Ombro proporcional ao corte/aterro: a lateral nunca fica mais íngreme que SHOULDER_SLOPE, para a rampa
    # não virar uma vala (ou um dique) que corta os caminhos que já existiam.
    diff = np.abs(tgt - h[y0:y1, x0:x1])
    sh_w = np.clip(diff / SHOULDER_SLOPE, RAMP_SH, SHOULDER_MAX)
    w = ss(RAMP_W / 2 + sh_w, RAMP_W / 2, d)
    if core is not None:
        w = w * (1 - core[y0:y1, x0:x1])  # não passa por cima de rampa já feita
    hw = h[y0:y1, x0:x1]
    h[y0:y1, x0:x1] = hw * (1 - w) + tgt * w
    mask = np.zeros(h.shape, bool)
    mask[y0:y1, x0:x1] = w > 0.2
    wfull = np.zeros(h.shape, np.float32)
    wfull[y0:y1, x0:x1] = w
    return pts, mask, total, wfull


def nearest_cell(cand, p4_):
    ii, jj = np.where(cand)
    if ii.size == 0:
        return None
    k = int(np.argmin((jj - p4_[0]) ** 2 + (ii - p4_[1]) ** 2))
    return (float(jj[k]), float(ii[k]))


def bilinear(a, xs, ys):
    H, W = a.shape
    xs = np.clip(xs, 0, W - 1.001)
    ys = np.clip(ys, 0, H - 1.001)
    x0 = np.floor(xs).astype(np.int32)
    y0 = np.floor(ys).astype(np.int32)
    fx = xs - x0
    fy = ys - y0
    return ((a[y0, x0] * (1 - fx) + a[y0, x0 + 1] * fx) * (1 - fy)
            + (a[y0 + 1, x0] * (1 - fx) + a[y0 + 1, x0 + 1] * fx) * fy).astype(np.float32)


def encostas(h, cfg, keep, rng):
    """Encostas com cara natural: só onde há inclinação (nem plano, nem paredão), desloca o relevo de lado
    (quebra os contornos concêntricos dos degraus) e cava ravinas rasas. Devolve a máscara usada."""
    H, W = h.shape
    gy, gx = np.gradient(gblur(h, 1.5), G4)
    sl = np.hypot(gx, gy)
    w = ss(cfg["incl_min"], cfg["incl_min"] + 0.12, sl) * (1 - keep) * (h > 1.0)
    w = np.clip(gblur(w.astype(np.float32), 3.0), 0, 1)
    n1 = gblur(rng.standard_normal((H, W)).astype(np.float32), cfg["escala_m"] / G4)
    n2 = gblur(rng.standard_normal((H, W)).astype(np.float32), cfg["escala_m"] / G4)
    n1 /= max(float(n1.std()), 1e-6)
    n2 /= max(float(n2.std()), 1e-6)
    amp = cfg["deslocamento_m"] / G4
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    hw = bilinear(h, xx + n1 * amp, yy + n2 * amp)
    out = h * (1 - w) + hw * w
    # ravinas: vales finos de ruído "ridged" (1 - |n|), só nas encostas
    r = gblur(rng.standard_normal((H, W)).astype(np.float32), cfg["ravina_escala_m"] / G4)
    r /= max(float(r.std()), 1e-6)
    rav = np.clip(1 - np.abs(r) * 1.6, 0, 1) ** 3
    out -= cfg["ravina_m"] * rav * w * ss(0.2, 0.5, sl)
    h[:] = out
    return w


def astar(cost, start, goal, hgt=None, gmax=0.2, wgrade=40.0, mult=30.0, cell_m=8.0):
    """A* em 8 vizinhos na grade de custo (px8). Com 'hgt', o custo usa a inclinação do PRÓPRIO TRAJETO
    (desnível do passo / comprimento): acima de gmax fica mult vezes mais caro, então o caminho prefere
    atravessar a encosta em diagonal e faz ziguezague sozinho onde precisa. Devolve [(x, y)] ou None."""
    import heapq
    H, W = cost.shape
    sx, sy = start
    gx_, gy_ = goal
    INF = float("inf")
    g = np.full((H, W), INF, np.float64)
    came = np.full((H, W), -1, np.int64)
    g[sy, sx] = 0.0
    cmin = float(np.min(cost[np.isfinite(cost)]))
    pq = [(0.0, sx, sy)]
    nb = [(1, 0, 1.0), (-1, 0, 1.0), (0, 1, 1.0), (0, -1, 1.0),
          (1, 1, 1.4142), (1, -1, 1.4142), (-1, 1, 1.4142), (-1, -1, 1.4142)]
    while pq:
        f, x, y = heapq.heappop(pq)
        if x == gx_ and y == gy_:
            break
        gc = g[y, x]
        if f - np.hypot(x - gx_, y - gy_) * cmin > gc + 1e-6:
            continue
        for dx, dy, dl in nb:
            nx, ny = x + dx, y + dy
            if 0 <= nx < W and 0 <= ny < H:
                c = cost[ny, nx]
                if not np.isfinite(c):
                    continue
                step = dl * 0.5 * (c + cost[y, x])
                if hgt is not None:
                    gr = abs(float(hgt[ny, nx]) - float(hgt[y, x])) / (dl * cell_m)
                    step *= 1.0 + wgrade * gr * gr
                    if gr > gmax:
                        step *= mult
                ng = gc + step
                if ng < g[ny, nx]:
                    g[ny, nx] = ng
                    came[ny, nx] = y * W + x
                    heapq.heappush(pq, (ng + np.hypot(nx - gx_, ny - gy_) * cmin, nx, ny))
    if not np.isfinite(g[gy_, gx_]):
        return None
    path = []
    k = gy_ * W + gx_
    while k >= 0:
        y, x = divmod(int(k), W)
        path.append((x, y))
        if x == sx and y == sy:
            break
        k = came[y, x]
    return path[::-1]


def simplify_dp(pts, tol):
    if len(pts) < 3:
        return pts
    a, b = np.array(pts[0], float), np.array(pts[-1], float)
    ab = b - a
    L = np.hypot(*ab) or 1e-6
    dmax, idx = 0.0, 0
    for i in range(1, len(pts) - 1):
        d = abs(ab[0] * (pts[i][1] - a[1]) - ab[1] * (pts[i][0] - a[0])) / L
        if d > dmax:
            dmax, idx = d, i
    if dmax <= tol:
        return [pts[0], pts[-1]]
    return simplify_dp(pts[:idx + 1], tol)[:-1] + simplify_dp(pts[idx:], tol)


def chaikin(pts, it=3):
    for _ in range(it):
        out = [pts[0]]
        for (ax, ay), (bx, by) in zip(pts[:-1], pts[1:]):
            out.append((0.75 * ax + 0.25 * bx, 0.75 * ay + 0.25 * by))
            out.append((0.25 * ax + 0.75 * bx, 0.25 * ay + 0.75 * by))
        out.append(pts[-1])
        pts = out
    return pts


def priority_fill8(h8, outlet):
    """Priority-flood: sobe cada depressão até o ponto de escape, para a água sempre achar o mar."""
    import heapq
    H, W = h8.shape
    F = h8.astype(np.float64).copy()
    done = np.zeros((H, W), bool)
    pq = []
    ys, xs = np.where(outlet)
    for y, x in zip(ys.tolist(), xs.tolist()):
        heapq.heappush(pq, (F[y, x], y, x))
        done[y, x] = True
    nb = ((1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (1, -1), (-1, 1), (-1, -1))
    while pq:
        z, y, x = heapq.heappop(pq)
        for dy, dx in nb:
            ny, nx = y + dy, x + dx
            if 0 <= ny < H and 0 <= nx < W and not done[ny, nx]:
                done[ny, nx] = True
                F[ny, nx] = max(F[ny, nx], z + 1e-3)
                heapq.heappush(pq, (F[ny, nx], ny, nx))
    return F


def tracar_rios(h, cfg, protect):
    """Rios das nascentes (zones.json -> rios) até o mar: caminho de maior declive no relevo 'preenchido'
    (grade de 8 m), suavizado; superfície da água sempre descendo; leito escavado; cachoeiras onde a
    superfície cai mais que queda_cachoeira_m em até 40 m. Devolve (lista para rios.json, máscara do leito)."""
    h8 = gblur(h, 1.0)[::2, ::2]
    H8, W8 = h8.shape
    outlet = h8 < 0.3
    outlet[0, :] = outlet[-1, :] = outlet[:, 0] = outlet[:, -1] = True
    F = priority_fill8(h8, outlet)
    out = []
    mask = np.zeros(h.shape, bool)
    for rio in cfg["lista"]:
        x, y = int(rio["nascente"][0]), int(rio["nascente"][1])
        path = [(x, y)]
        seen = {(x, y)}
        for _ in range(4000):
            if h8[y, x] < 0.3:
                break
            best, bz = None, F[y, x]
            for dy in (-1, 0, 1):
                for dx in (-1, 0, 1):
                    ny, nx = y + dy, x + dx
                    if (dx or dy) and 0 <= ny < H8 and 0 <= nx < W8 and (nx, ny) not in seen:
                        dz = (F[y, x] - F[ny, nx]) / (1.4142 if dx and dy else 1.0)
                        if F[ny, nx] < bz + 1e-9 and (best is None or dz > best[0]):
                            best = (dz, nx, ny)
            if best is None:
                break
            x, y = best[1], best[2]
            seen.add((x, y))
            path.append((x, y))
        if len(path) < 10:
            print(f"   rio {rio['nome']}: curto demais, pulado")
            continue
        pts = chaikin(simplify_dp([(float(a), float(b)) for a, b in path], 1.2), 3)
        pts4 = [(a * 2.0, b * 2.0) for a, b in pts]
        seg = np.r_[0, np.cumsum([np.hypot(q[0] - p_[0], q[1] - p_[1]) * G4 for p_, q in zip(pts4[:-1], pts4[1:])])]
        total = float(seg[-1])
        ds = 8.0
        samp = np.linspace(0, total, max(int(total / ds), 2))
        px_ = np.interp(samp, seg, [q[0] for q in pts4])
        py_ = np.interp(samp, seg, [q[1] for q in pts4])
        hb = bilinear(h, px_, py_).astype(np.float64)
        prof = rio.get("prof_m", 1.5)
        surf = np.minimum.accumulate(hb - 0.3)  # superfície nunca sobe rio abaixo
        surf = np.maximum(surf, 0.2)
        t = samp / max(total, 1.0)
        larg = rio["largura_m"][0] + (rio["largura_m"][1] - rio["largura_m"][0]) * t
        # leito: escava até (superfície − profundidade) na largura, com margem suave
        x0, y0, x1, y1 = window(pts4, float(larg.max()) / 2 + 30, h.shape)
        d, along, _ = seg_field(pts4, x0, y0, x1, y1)
        tgt = np.interp(along, samp, surf - prof)
        half = np.interp(along, samp, larg / 2)
        w = ss(half + cfg.get("margem_m", 14), half * 0.7, d) * (1 - protect[y0:y1, x0:x1])
        hw = h[y0:y1, x0:x1]
        h[y0:y1, x0:x1] = np.minimum(hw, hw * (1 - w) + tgt * w)
        mask[y0:y1, x0:x1] |= d < half + 3
        # cachoeiras: queda da superfície > queda_cachoeira_m em até 40 m
        quedas = []
        k = 0
        n5 = max(int(40 / ds), 1)
        while k < len(samp) - n5:
            if surf[k] - surf[k + n5] > cfg.get("queda_cachoeira_m", 12):
                k2 = k + n5
                while k2 < len(samp) - 1 and surf[k2] - surf[k2 + 1] > 0.6:
                    k2 += 1
                quedas.append({"topo_cm": [round((px_[k] * G4 - 4064) * 100), round((py_[k] * G4 - 4064) * 100),
                                           round((surf[k] + SEA) * 100)],
                               "base_cm": [round((px_[k2] * G4 - 4064) * 100), round((py_[k2] * G4 - 4064) * 100),
                                           round((surf[k2] + SEA) * 100)],
                               "largura_cm": round(float(larg[k]) * 100), "queda_m": round(float(surf[k] - surf[k2]), 1)})
                k = k2 + n5
            else:
                k += 1
        step = max(int(24 / ds), 1)
        idx = list(range(0, len(samp), step))
        if idx[-1] != len(samp) - 1:
            idx.append(len(samp) - 1)
        out.append({"nome": rio["nome"], "corrompido": bool(rio.get("corrompido", False)),
                    "pontos_cm": [[round((px_[i] * G4 - 4064) * 100), round((py_[i] * G4 - 4064) * 100),
                                   round((surf[i] + SEA) * 100)] for i in idx],
                    "largura_cm": [round(float(larg[i]) * 100) for i in idx],
                    "cachoeiras": quedas, "comprimento_m": round(total)})
        print(f"   rio {rio['nome']}: {total / 1000:.1f} km, desce {surf[0] - surf[-1]:.0f} m, {len(quedas)} cachoeira(s)")
    return out, mask


def cmd_esculpir(rel_path, base_path, out_path):
    os.makedirs(OUT, exist_ok=True)
    h0 = load_rel4(rel_path)
    h = h0.copy()
    shp = h.shape
    rng = np.random.default_rng(11)
    noise = gblur(rng.standard_normal(shp).astype(np.float32), 20)
    noise /= max(float(np.abs(noise).max()), 1e-6)
    zi8 = zone_index((1017, 1017))
    zi = np.repeat(np.repeat(zi8, 2, 0), 2, 1)
    zi = np.pad(zi, ((0, max(shp[0] - zi.shape[0], 0)), (0, max(shp[1] - zi.shape[1], 0))), mode="edge")[:shp[0], :shp[1]]
    zid = {z["id"]: k for k, z in enumerate(Z["zones"])}
    G = json.load(open("D:/UmbraArt/terrain/world/out/guias.json", encoding="utf-8"))
    cities4 = [((c["pos_cm"][0] / 100 + 4064) / G4, (c["pos_cm"][1] / 100 + 4064) / G4) for c in G["cidades"] + G["pontos"]]

    print("1) relevo desenhado", flush=True)
    for f in Z.get("relevo", []):
        feat_relevo(h, f, noise)
        print(f'   {f["tipo"]:14s} {f["nome"]}')

    SV = Z.get("suavizar")
    if SV:
        keep = np.zeros(shp, np.float32)
        for c in cities4:
            (x0, y0, x1, y1), d = disc(h, c, SV["cidades_r_m"] + 60)
            keep[y0:y1, x0:x1] = np.maximum(keep[y0:y1, x0:x1], ss(SV["cidades_r_m"] + 60, SV["cidades_r_m"], d))
        for ev in Z.get("evitar", []):
            c = p4(ev["p"])
            (x0, y0, x1, y1), d = disc(h, c, ev["r_m"] + 60)
            keep[y0:y1, x0:x1] = np.maximum(keep[y0:y1, x0:x1], ss(ev["r_m"] + 60, ev["r_m"], d))
        pct = suavizar(h, SV, keep)
        print(f"   penhascos acima de {SV['relevo_min_m']} m viraram encosta (~{pct:.1f}% do mapa mexido)")
        EN = Z.get("encostas")
        if EN:
            wE = encostas(h, EN, keep, np.random.default_rng(23))
            print(f"   encostas naturais em {float((wE > 0.5).mean() * 100):.1f}% do mapa")

    print("2) spots por zona", flush=True)
    gy, gx = np.gradient(gblur(h, 2), G4)
    flat = (np.hypot(gx, gy) < 0.2) & (h > 3)
    walk = walk_of(h)
    lab, sizes = label4(walk)
    conn4 = [p4(c["p"]) for c in Z["conexoes"]]
    spots = []
    taken = list(cities4) + conn4
    # lugares a evitar (lagos etc.): pontos repetidos em volta para manter os spots a ~r_m de distância
    for ev in Z.get("evitar", []):
        c = p4(ev["p"])
        rr = max(ev["r_m"] - 220, 0) / G4
        taken += [c] + [(c[0] + rr * np.cos(a), c[1] + rr * np.sin(a)) for a in np.linspace(0, 6.28, 8, endpoint=False)]
    sub = np.zeros(shp, bool)
    sub[::8, ::8] = True
    for zk, tipos in Z.get("spots_por_zona", {}).items():
        k = zid[zk]
        inz = (zi == k)
        edge = gblur((~inz).astype(np.float32), 15) < 0.05  # longe da borda da zona
        cand = flat & inz & edge & sub & (sizes[lab] * 16 > 50000)
        ii, jj = np.where(cand)
        if ii.size == 0:
            print(f"   {zk}: sem chão plano para spots")
            continue
        for tipo in tipos:
            dmin = np.full(ii.size, 1e9)
            for (px, py) in taken + [s["_p4"] for s in spots]:
                dmin = np.minimum(dmin, np.hypot(jj - px, ii - py) * G4)
            kbest = int(np.argmax(dmin))
            if dmin[kbest] < 220:
                break
            c = (float(jj[kbest]), float(ii[kbest]))
            stamp_spot(h, tipo, c, noise)
            spots.append({"zona": zk, "tipo": tipo, "_p4": c})
        print(f'   {zk}: {sum(1 for s in spots if s["zona"] == zk)} spots')

    # áreas protegidas (lagos): rampas não mexem nem terminam lá dentro
    protect = np.zeros(shp, np.float32)
    for ev in Z.get("evitar", []):
        if "protege_rx_m" in ev:
            c = p4(ev["p"])
            yy_, xx_ = np.mgrid[0:shp[0], 0:shp[1]].astype(np.float32)
            e_ = np.hypot((xx_ - c[0]) * G4 / ev["protege_rx_m"], (yy_ - c[1]) * G4 / ev["protege_ry_m"])
            protect = np.maximum(protect, ss(1.15, 1.0, e_))
            del yy_, xx_, e_

    rios_out, rio_mask = [], np.zeros(shp, bool)
    if Z.get("rios"):
        print("2b) rios", flush=True)
        rios_out, rio_mask = tracar_rios(h, Z["rios"], protect)
        with open(os.path.join(OUT, "rios.json"), "w", encoding="utf-8") as f:
            json.dump(rios_out, f, ensure_ascii=False, indent=1)
    road_mask = np.zeros(shp, bool)
    CM = Z.get("caminhos")
    caminhos_out = []
    if CM:
        # Estradas PRIMEIRO: são a espinha dos acessos. Traçado pelo relevo (A*) e, onde precisa vencer desnível,
        # a própria estrada ganha greide (inclinação máxima greide_max) com corte/aterro de lateral suave.
        print("3) estradas com greide", flush=True)
        h8 = h[::2, ::2]
        gy8, gx8 = np.gradient(gblur(h8, 1.0), 8.0)
        sl8 = np.hypot(gx8, gy8)
        # custo por célula: só a inclinação LATERAL leve e paredões proibidos; a subida é cobrada pelo trajeto
        cost = (1.0 + 3.0 * sl8 ** 2).astype(np.float64)
        cost[sl8 > CM["paredao_max"]] = np.inf
        h8s = gblur(h8, 1.0)
        cost[h8 < 1.0] = np.inf
        cost[protect[::2, ::2] > 0.5] = np.inf
        cost[rio_mask[::2, ::2]] *= CM.get("mult_rio", 6.0)
        names = {c["nome"]: c for c in G["cidades"] + G["pontos"]}

        def find_pt(nome):
            if isinstance(nome, list):  # coordenada px8 direta
                return (float(nome[0]), float(nome[1]))
            for k_, v_ in names.items():
                if k_.startswith(nome):
                    return ((v_["pos_cm"][0] / 100 + 4064) / 8.0, (v_["pos_cm"][1] / 100 + 4064) / 8.0)
            return None

        def snap(pt):
            x, y = int(round(pt[0])), int(round(pt[1]))
            for r in range(0, 40):
                ys_, xs_ = np.mgrid[max(y - r, 0):min(y + r + 1, cost.shape[0]), max(x - r, 0):min(x + r + 1, cost.shape[1])]
                ok_ = np.isfinite(cost[ys_, xs_]) & (sl8[ys_, xs_] < 0.36)
                if ok_.any():
                    k_ = int(np.argmin(np.where(ok_, (xs_ - x) ** 2 + (ys_ - y) ** 2, 1e9)))
                    return (int(xs_.ravel()[k_]), int(ys_.ravel()[k_]))
            return None

        def greide(prof, ds, gmax):
            """Perfil mais próximo do terreno com |inclinação| <= gmax (passadas para frente e para trás)."""
            p_ = prof.copy()
            for _ in range(4):
                for i in range(1, len(p_)):
                    p_[i] = min(max(p_[i], p_[i - 1] - gmax * ds), p_[i - 1] + gmax * ds)
                for i in range(len(p_) - 2, -1, -1):
                    p_[i] = min(max(p_[i], p_[i + 1] - gmax * ds), p_[i + 1] + gmax * ds)
                p_ = 0.5 * (p_ + prof.clip(p_ - gmax * ds * 3, p_ + gmax * ds * 3))
            # garante o limite no fim
            for i in range(1, len(p_)):
                p_[i] = min(max(p_[i], p_[i - 1] - gmax * ds), p_[i - 1] + gmax * ds)
            return p_

        on_road = np.zeros(cost.shape, bool)
        for c in CM["lista"]:
            pa, pb = find_pt(c["de"]), find_pt(c["para"])
            nome_de = c["de"] if isinstance(c["de"], str) else c.get("nome_de", "ponto")
            nome_para = c["para"] if isinstance(c["para"], str) else c.get("nome_para", "ponto")
            if pa is None or pb is None:
                print(f"   ? {nome_de} -> {nome_para}: ponto não encontrado")
                continue
            sa, sb = snap(pa), snap(pb)
            cc = np.where(on_road, cost * CM["desconto_estrada"], cost)
            path = astar(cc, sa, sb, hgt=h8s, gmax=CM["greide_max"], wgrade=CM["peso_inclinacao"],
                         mult=CM["mult_ingreme"]) if sa and sb else None
            if not path and sa and sb:
                # sem rota sem paredão: deixa cruzar paredão (caro); o greide e o corte limitado fazem a subida
                cc2 = cc.copy()
                cc2[~np.isfinite(cc2) & (h8 >= 1.0) & (protect[::2, ::2] <= 0.5)] = 300.0
                path = astar(cc2, sa, sb, hgt=h8s, gmax=CM["greide_max"], wgrade=CM["peso_inclinacao"],
                             mult=CM["mult_ingreme"])
            if not path:
                print(f"   x {nome_de} -> {nome_para}: sem caminho")
                continue
            for x, y in path:
                on_road[max(y - 1, 0):y + 2, max(x - 1, 0):x + 2] = True
            pts = chaikin(simplify_dp([(float(x), float(y)) for x, y in path], 1.5), 3)
            pts4 = [(x * 2.0, y * 2.0) for x, y in pts]
            largura = CM["largura_principal_m"] if c["tipo"] == "principal" else CM["largura_secundaria_m"]
            leito = largura + 4.0
            x0, y0, x1, y1 = window(pts4, leito / 2 + CM["ombro_max_m"], shp)
            d, along, total = seg_field(pts4, x0, y0, x1, y1)
            ds = 8.0
            samp = np.linspace(0, total, max(int(total / ds), 2))
            ds = float(samp[1] - samp[0]) if len(samp) > 1 else ds
            seg_len = np.r_[0, np.cumsum([np.hypot(b_[0] - a_[0], b_[1] - a_[1]) * G4 for a_, b_ in zip(pts4[:-1], pts4[1:])])]
            px_ = np.interp(samp, seg_len, [q[0] for q in pts4])
            py_ = np.interp(samp, seg_len, [q[1] for q in pts4])
            hc = bilinear(h, px_, py_).astype(np.float64)
            k = max(int(32 / ds), 1)
            hc = np.convolve(np.pad(hc, k, mode="edge"), np.ones(2 * k + 1) / (2 * k + 1), mode="valid")
            prof = greide(hc, ds, CM["greide_max"])
            cmax = c.get("corte_max_m", CM["corte_max_m"])  # trecho de serra pode liberar mais corte
            prof = np.clip(prof, hc - cmax, hc + cmax)  # sem trincheira nem dique
            tgt = np.interp(along, samp, prof)
            hw = h[y0:y1, x0:x1]
            diff = np.abs(tgt - hw)
            sh_w = np.clip(diff / SHOULDER_SLOPE, 6.0, CM["ombro_max_m"])
            wv = ss(leito / 2 + sh_w, leito / 2, d)
            h[y0:y1, x0:x1] = hw * (1 - wv) + tgt * wv
            road_mask[y0:y1, x0:x1] |= d < leito / 2 + 4
            grade = np.abs(np.diff(prof)) / ds
            corte = float((hc - prof).max())
            aterro = float((prof - hc).max())
            L_ = float(total)
            caminhos_out.append({"de": nome_de, "para": nome_para, "tipo": c["tipo"], "largura_m": largura,
                                 "comprimento_m": round(L_), "greide_max_pct": round(float(grade.max()) * 100, 1),
                                 "corte_max_m": round(corte, 1), "aterro_max_m": round(aterro, 1),
                                 "pts_cm": [[round((x * G4 - 4064) * 100), round((y * G4 - 4064) * 100)] for x, y in pts4[::2]] +
                                           [[round((pts4[-1][0] * G4 - 4064) * 100), round((pts4[-1][1] * G4 - 4064) * 100)]]})
            print(f"   {c['tipo'][:4]} {nome_de[:20]:20s} -> {nome_para[:24]:24s} {L_ / 1000:4.1f} km  "
                  f"greide máx {grade.max() * 100:4.1f}%  corte {corte:5.1f} m  aterro {aterro:5.1f} m")
        with open(os.path.join(OUT, "caminhos.json"), "w", encoding="utf-8") as f:
            json.dump(caminhos_out, f, ensure_ascii=False, indent=1)

    print("3a) passagens (só onde a estrada não chega)", flush=True)
    walk = walk_of(h)
    lab, sizes = label4(walk)
    parent = {}

    def find(a):
        while parent.get(a, a) != a:
            a = parent.get(a, a)
        return a

    def union(a, b):
        parent[find(a)] = find(b)

    big = sizes * 16 / 1e6 >= MIN_PIECE_KM2
    big[0] = False
    walk_sel = walk & (protect < 0.01)
    ramps = []
    ramp_mask = road_mask.copy()
    core = protect.copy()  # miolo das rampas já feitas + áreas protegidas (as seguintes não passam por cima)
    report = []

    def zone_pieces(k):
        inz = (zi == k) & walk
        ids, cnt = np.unique(lab[inz], return_counts=True)
        return sorted([(int(c), int(i)) for i, c in zip(ids, cnt) if i > 0 and big[i]], reverse=True)

    def sample_cells(mask, nmax):
        ii, jj = np.where(mask)
        if ii.size == 0:
            return ii, jj
        sel = np.linspace(0, ii.size - 1, min(ii.size, nmax)).astype(int)
        return ii[sel], jj[sel]

    def crosses_water(A, B):
        n = int(np.hypot(B[0] - A[0], B[1] - A[1])) + 2
        xs = np.linspace(A[0], B[0], n).astype(int)
        ys = np.linspace(A[1], B[1], n).astype(int)
        return float(h0[ys, xs].min()) < 0.5

    def make(de, para, tipo, A, B, ca, cb):
        nonlocal core
        if crosses_water(A, B):
            report.append((de, para, tipo, "não feita: atravessaria o mar (ilhas ficam separadas)"))
            union(ca, cb)  # não tentar de novo
            return
        hA, hB = float(h[int(A[1]), int(A[0])]), float(h[int(B[1]), int(B[0])])
        D = float(np.hypot(B[0] - A[0], B[1] - A[1])) * G4
        Lr = abs(hB - hA) / GRADE
        need = Lr * 1.05 if Lr > D else 0
        if need > D:
            # afasta as pontas: A recua no pedaço de origem, B avança no destino (espaço para o ziguezague)
            u = np.array([B[0] - A[0], B[1] - A[1]], np.float32)
            u /= max(float(np.hypot(*u)), 1e-6)
            mid = ((A[0] + B[0]) / 2, (A[1] + B[1]) / 2)
            A2 = nearest_cell((lab == ca) & walk_sel, (mid[0] - u[0] * need / 2 / G4, mid[1] - u[1] * need / 2 / G4))
            B2 = nearest_cell((lab == cb) & walk_sel, (mid[0] + u[0] * need / 2 / G4, mid[1] + u[1] * need / 2 / G4))
            if A2 and B2:
                A, B = A2, B2
                hA, hB = float(h[int(A[1]), int(A[0])]), float(h[int(B[1]), int(B[0])])
        pts, m, total, wfull = build_ramp(h, A, B, hA, hB, core)
        ramp_mask[:] |= m
        union(ca, cb)
        ramps.append({"de": de, "para": para, "tipo": tipo, "A": A, "B": B, "dh_m": round(hB - hA, 1),
                      "comprimento_m": round(total), "pernas": len(pts) - 1,
                      "pts_cm": [[round((x * G4 - 4064) * 100), round((y * G4 - 4064) * 100)] for x, y in pts]})
        report.append((de, para, tipo, f"rampa {len(pts) - 1} perna(s), {total:.0f} m, Δh {hB - hA:+.0f} m"))

    # a) conexões entre zonas: sempre entre o MAIOR pedaço de cada zona
    for c in Z["conexoes"]:
        de, para, tipo = c["de"], c["para"], c["tipo"]
        kd, kp = zid[de], zid[para]
        pd, pp = zone_pieces(kd), zone_pieces(kp)
        if not pd or not pp:
            report.append((de, para, tipo, "zona sem chão andável"))
            continue
        ca, cb = pd[0][1], pp[0][1]
        if find(ca) == find(cb):
            report.append((de, para, tipo, "já ligado"))
            continue
        p = p4(c["p"])
        A = nearest_cell((lab == ca) & (zi == kd) & walk_sel, p)
        B = nearest_cell((lab == cb) & (zi == kp) & walk_sel, p)
        if A is None or B is None:
            report.append((de, para, tipo, "sem ponta fora das áreas protegidas"))
            continue
        make(de, para, tipo, A, B, ca, cb)

    # b) pedaços ilhados de cada zona: liga ao pedaço já ligado mais perto (não necessariamente o maior)
    for z in Z["zones"]:
        k = zid[z["id"]]
        pieces = zone_pieces(k)
        if len(pieces) < 2:
            continue
        root = find(pieces[0][1])
        pending = [pid for _, pid in pieces[1:] if find(pid) != root]
        while pending:
            conn_ids = [pid for _, pid in pieces if find(pid) == find(pieces[0][1])]
            ti, tj = sample_cells(np.isin(lab, conn_ids) & (zi == k) & walk_sel, 2500)
            best = None
            for pid in pending:
                ii, jj = sample_cells((lab == pid) & (zi == k) & walk_sel, 300)
                if ii.size == 0 or ti.size == 0:
                    continue
                dd = (jj[:, None] - tj[None, :]) ** 2 + (ii[:, None] - ti[None, :]) ** 2
                a, b = np.unravel_index(int(np.argmin(dd)), dd.shape)
                if best is None or dd[a, b] < best[0]:
                    best = (dd[a, b], pid, (float(jj[a]), float(ii[a])), (float(tj[b]), float(ti[b])))
            if best is None:
                break
            _, pid, A, B = best
            cb = int(lab[int(B[1]), int(B[0])])
            make(z["id"], z["id"], f"interno {pid}", A, B, pid, cb)
            pending = [q for q in pending if find(q) != find(pieces[0][1])]
    for r in report:
        print(f"   {r[0]}->{r[1]} ({r[2]}): {r[3]}")

    print("3b) reparo (ligação real)", flush=True)
    for rodada in range(2):
        walk = walk_of(h)
        lab, sizes = label4(walk)
        main = int(np.argmax(sizes[1:]) + 1)
        walk_sel = walk & (protect < 0.01)
        ids = [i for i in range(1, len(sizes)) if i != main and sizes[i] * 16 / 1e6 >= Z.get("reparo_min_km2", 0.05)]
        if not ids:
            break
        ti, tj = sample_cells((lab == main) & walk_sel, 6000)
        feitos = 0
        for pid in ids:
            ii, jj = sample_cells((lab == pid) & walk_sel, 400)
            if ii.size == 0:
                continue
            dd = (jj[:, None] - tj[None, :]) ** 2 + (ii[:, None] - ti[None, :]) ** 2
            a_, b_ = np.unravel_index(int(np.argmin(dd)), dd.shape)
            if dd[a_, b_] * G4 * G4 > 700 ** 2:
                continue
            A = (float(jj[a_]), float(ii[a_]))
            B = (float(tj[b_]), float(ti[b_]))
            zk = Z["zones"][zi[int(A[1]), int(A[0])]]["id"]
            n0 = len(ramps)
            make(zk, zk, f"reparo {pid}", A, B, pid, main)
            feitos += len(ramps) - n0
        print(f"   rodada {rodada + 1}: {feitos} passagem(ns) de reparo")
        if not feitos:
            break
    for r in report[-12:]:
        if "reparo" in r[2]:
            print(f"   {r[0]} ({r[2]}): {r[3]}")

    print("4) validação de acesso", flush=True)
    walk = walk_of(h)
    lab, sizes = label4(walk)
    fails = 0
    for r in ramps:
        la = lab[int(r["A"][1]), int(r["A"][0])]
        lb_ = lab[int(r["B"][1]), int(r["B"][0])]
        r["ok"] = bool(la and la == lb_)
        fails += 0 if r["ok"] else 1
    main = int(np.argmax(sizes[1:]) + 1)
    for z in Z["zones"]:
        k = zid[z["id"]]
        inz = (zi == k) & walk
        frac = float((lab[inz] == main).mean()) if inz.any() else 0.0
        print(f'   {z["id"]} {z["nome"][:32]:32s} chão ligado à rede principal: {frac * 100:5.1f}%')
    print(f"   rampas que não ligaram: {fails} de {len(ramps)}")

    print("5) spawns", flush=True)
    gy, gx = np.gradient(gblur(h, 1.5), G4)
    okc = walk & (np.hypot(gx, gy) < 0.35) & (h > 1.5) & ~ramp_mask & ~rio_mask & (lab == main)
    for c in cities4:
        (x0, y0, x1, y1), d = disc(h, c, 250)
        okc[y0:y1, x0:x1] &= d > 250
    for s in spots:
        if s["tipo"] == "rochedo":
            (x0, y0, x1, y1), d = disc(h, s["_p4"], 30)
            okc[y0:y1, x0:x1] &= d > 30
    spawns = []
    grid = {}
    cell = 140.0 / G4
    sub = np.zeros(shp, bool)
    sub[::4, ::4] = True
    ii, jj = np.where(okc & sub)
    order = rng.permutation(ii.size)
    quota = {}
    for z in Z["zones"]:
        quota[z["id"]] = int(((zi == zid[z["id"]]) & (h > 0)).sum() * 16 / 1e6 * 20)
    used = {z["id"]: 0 for z in Z["zones"]}
    for idx in order:
        y, x = int(ii[idx]), int(jj[idx])
        zk = Z["zones"][zi[y, x]]["id"]
        if used[zk] >= quota[zk]:
            continue
        gxk, gyk = int(x // cell), int(y // cell)
        near = False
        for ox in (-1, 0, 1):
            for oy in (-1, 0, 1):
                for (qx, qy) in grid.get((gxk + ox, gyk + oy), []):
                    if (qx - x) ** 2 + (qy - y) ** 2 < cell * cell:
                        near = True
        if near:
            continue
        grid.setdefault((gxk, gyk), []).append((x, y))
        used[zk] += 1
        spawns.append((zk, x, y))
    # acampamentos: clareiras e arenas ganham um grupo de 3 pontos
    for s in spots:
        if s["tipo"] in ("clareira", "arena"):
            for a in (0.0, 2.1, 4.2):
                spawns.append((s["zona"], s["_p4"][0] + np.cos(a) * 6, s["_p4"][1] + np.sin(a) * 6))
    zmap = {z["id"]: z for z in Z["zones"]}

    def cm(x, y):
        return [round((x * G4 - 4064) * 100), round((y * G4 - 4064) * 100),
                round((float(h[int(y), int(x)]) + SEA) * 100 + 150)]

    spawn_out = []
    for n_, (zk, x, y) in enumerate(spawns):
        z = zmap[zk]
        cri = CRIATURAS.get(z["bioma"], ["criaturas"])
        spawn_out.append({"id": f"SP{n_ + 1:04d}", "zona": zk, "zona_nome": z["nome"], "nivel": z["nivel"],
                          "bioma": z["bioma"], "sugestao": cri[n_ % len(cri)], "pos_cm": cm(x, y)})
    spot_out = [{"id": f"SPOT{n_ + 1:03d}", "zona": s["zona"], "tipo": s["tipo"], "pos_cm": cm(*s["_p4"])}
                for n_, s in enumerate(spots)]
    print(f"   {len(spawn_out)} spawns, {len(spot_out)} spots")
    for name, data in (("spawns.json", spawn_out), ("spots.json", spot_out), ("acessos.json", ramps)):
        with open(os.path.join(OUT, name), "w", encoding="utf-8") as f:
            json.dump(data, f, ensure_ascii=False, indent=1, default=float)

    print("6) diferença -> base nova", flush=True)
    h = h * (1 - protect) + h0 * protect  # áreas protegidas (lagos) ficam exatamente como estavam
    delta = (h - h0).astype(np.float32)
    base = np.fromfile(base_path, "<u2").reshape(N, N)
    outb = np.empty((N, N), np.uint16)
    H4, W4 = delta.shape
    for y0 in range(0, N, 256):
        y1 = min(N, y0 + 256)
        yy = np.arange(y0, y1, dtype=np.float32) / 4.0
        xx = np.arange(N, dtype=np.float32) / 4.0
        j0 = np.clip(np.floor(yy).astype(np.int32), 0, H4 - 2)
        i0 = np.clip(np.floor(xx).astype(np.int32), 0, W4 - 2)
        fy = (yy - j0)[:, None]
        fx = (xx - i0)[None, :]
        dd = ((delta[j0][:, i0] * (1 - fx) + delta[j0][:, i0 + 1] * fx) * (1 - fy)
              + (delta[j0 + 1][:, i0] * (1 - fx) + delta[j0 + 1][:, i0 + 1] * fx) * fy)
        outb[y0:y1] = np.clip(base[y0:y1].astype(np.int32) + np.round(dd * 64).astype(np.int32), 0, 65535)
    outb.astype("<u2").tofile(out_path)
    print(f"   maior subida {float(delta.max()):.0f} m, maior descida {float(-delta.min()):.0f} m -> {out_path}")

    print("7) preview", flush=True)
    hh = h[::2, ::2]
    gy, gx = np.gradient(hh, 8.0)
    sh = np.clip((gx * 0.5 + gy * 0.6 + 0.62) / np.sqrt(gx * gx + gy * gy + 1), 0, 1)
    zz = zi[::2, ::2]
    img = np.zeros(zz.shape + (3,), np.float32) + 110
    for k in range(len(Z["zones"])):
        img[zz == k] = COLORS[k % len(COLORS)]
    wk = walk[::2, ::2]
    img[~wk & (hh > 0)] *= 0.45
    img[hh <= 0] = (25, 45, 80)
    img = np.clip(img * (0.45 + 0.6 * sh[..., None]), 0, 255).astype(np.uint8)
    im = Image.fromarray(img)
    dr = ImageDraw.Draw(im)

    def to8(c):
        return ((c[0] / 100 + 4064) / 8, (c[1] / 100 + 4064) / 8)

    for r in ramps:
        dr.line([to8(c) for c in r["pts_cm"]], fill=(255, 240, 0) if r["ok"] else (255, 0, 0), width=2)
    for c in caminhos_out:
        dr.line([to8(q) for q in c["pts_cm"]], fill=(255, 220, 150) if c["tipo"] == "principal" else (220, 180, 120),
                width=3 if c["tipo"] == "principal" else 2)
    for s in spot_out:
        x, y = to8(s["pos_cm"])
        dr.rectangle([x - 3, y - 3, x + 3, y + 3], outline=(255, 255, 255), width=2)
    for s in spawn_out:
        x, y = to8(s["pos_cm"])
        dr.point([(x, y)], fill=(255, 60, 60))
    im.save(os.path.join(OUT, "mapa_acessos.png"))
    print("fim")


if __name__ == "__main__":
    if len(sys.argv) >= 3 and sys.argv[1] == "mapa":
        cmd_mapa(sys.argv[2])
    elif len(sys.argv) >= 5 and sys.argv[1] == "esculpir":
        cmd_esculpir(sys.argv[2], sys.argv[3], sys.argv[4])
    else:
        print(__doc__ if __doc__ else "uso: sculpt_zones.py mapa <relevo.raw>")
