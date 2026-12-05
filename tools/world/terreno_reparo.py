# terreno_reparo.py — reparo do relevo de Arraxis num passe só (fases 1–3 do plano de 2026-12-03).
#
#   py -I tools/world/terreno_reparo.py <relevo_atual.raw> <saida.raw> [--k 0.65]
#
# Trabalha em metros do MUNDO com a transformação atual do Landscape (escala Z = 200*K, posição Z = MAR*(1-K)),
# então declives e alturas batem com o que se vê no editor. Faz, nesta ordem:
#   1) picos/buracos de 1 vértice (laplaciano alto) -> média local;
#   2) círculos artificiais do gerador (buracos cilíndricos e anéis de carimbo) -> preenchimento harmônico;
#   3) degraus diagonais da ampliação antiga: blur leve SÓ em terreno plano (<15–25°) e na plataforma do mar;
#   4) rampas (≤ 26°) ligando os platôs isolados à região caminhável principal;
#   5) leito dos rios onde o chão subiu por cima deles (água sempre descendo) + rios.json novo com as cachoeiras.
# Grava o .raw (importar com import_heightmap), out/zonas/rios_reparo.json e imagens antes/depois em
# out/analise_2026-12-03/reparo_*.png. Não mexe em nada fora dessas áreas.
import json
import math
import os
import sys
from collections import deque

import numpy as np
from PIL import Image, ImageDraw

N = 8129
MAR = -191.73                     # m (mundo)
OUT = "D:/UmbraArt/terrain/world/out"
IMG = f"{OUT}/analise_2026-12-03"
RIOS_IN = f"{OUT}/zonas/rios.json"         # traçado original (escala 200)
RIOS_OUT = f"{OUT}/zonas/rios_reparo.json"

# círculos artificiais confirmados à vista (centro km, raio m)
CIRCULOS = [(-1.41, 0.22, 60), (2.27, -0.35, 36), (-1.86, 0.26, 36), (-2.14, -1.92, 36), (3.26, -1.50, 56),
            (-2.88, -1.70, 56), (2.62, 1.15, 28)]
RAMPA_GRAUS = 26.0
RAMPA_LARG = 12.0                 # m de leito plano
RAMPA_BORDA = 12.0                # m de transição para o terreno
PLATO_MIN_KM2 = 0.04


def box(a, w, axis):
    """Média deslizante (janela w ímpar) ao longo de um eixo, em faixas p/ economizar memória."""
    r = w // 2
    out = np.empty_like(a)
    if axis == 1:
        a = a.T
        out = out.T
    for s in range(0, a.shape[0], 1024):
        b = a[s:s + 1024].astype(np.float64)
        p = np.pad(b, ((0, 0), (r + 1, r)), mode="edge")
        c = np.cumsum(p, axis=1)
        out[s:s + 1024] = ((c[:, w:] - c[:, :-w]) / w).astype(np.float32)
    return out.T if axis == 1 else out


def blur(a, w, passes=3):
    for _ in range(passes):
        a = box(box(a, w, 0), w, 1)
    return a


def slope_deg(a):
    gy, gx = np.gradient(a)
    return np.degrees(np.arctan(np.hypot(gx, gy)))


def smooth01(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0, 1)
    return t * t * (3 - 2 * t)


def km2px(x):
    return int(round(x * 1000 + 4064))


def hill(a):
    gy, gx = np.gradient(a)
    sl = np.arctan(np.hypot(gx, gy))
    asp = np.arctan2(-gx, gy)
    hs = np.clip(0.707 * np.cos(sl) + 0.707 * np.sin(sl) * np.cos(np.radians(315) - asp), 0, 1)
    rgb = np.stack([hs] * 3, -1)
    rgb[a <= MAR] *= np.array([0.3, 0.45, 0.8])
    return (rgb * 255).astype(np.uint8)


# ---------------------------------------------------------------- 1) picos

def tira_picos(G):
    lap = np.zeros_like(G)
    lap[1:-1, 1:-1] = G[1:-1, 1:-1] * 4 - G[:-2, 1:-1] - G[2:, 1:-1] - G[1:-1, :-2] - G[1:-1, 2:]
    m = np.abs(lap) > 5.0
    m = blur(m.astype(np.float32), 3, 1) > 0
    loc = blur(G, 5, 2)
    G[m] = loc[m]
    return int(m.sum())


# ---------------------------------------------------------------- 2) círculos

def tampa_circulo(G, cx, cy, rad):
    R = int(rad * 1.9) + 2
    j, i = km2px(cx), km2px(cy)
    i0, i1, j0, j1 = i - R - 3, i + R + 4, j - R - 3, j + R + 4
    sub = G[i0:i1, j0:j1].copy()
    yy, xx = np.mgrid[i0:i1, j0:j1]
    d = np.hypot(yy - i, xx - j)
    hole = d < R
    f = sub.copy()
    f[hole] = sub[(d >= R) & (d < R + 3)].mean()
    # Jacobi (Laplace) a partir da média da borda: superfície lisa que encosta no terreno em volta
    for _ in range(int(min(R * R, 40 * R))):
        nb = 0.25 * (np.roll(f, 1, 0) + np.roll(f, -1, 0) + np.roll(f, 1, 1) + np.roll(f, -1, 1))
        f[hole] = nb[hole]
    w = smooth01(R, R * 0.75, d)         # 1 dentro, 0 na borda
    G[i0:i1, j0:j1] = sub * (1 - w) + f * w


# ---------------------------------------------------------------- 3) degraus

def suaviza_degraus(G):
    s = slope_deg(blur(G, 5, 1))
    w_plano = 1 - smooth01(15.0, 25.0, s)
    fino = blur(G, 5)
    G2 = G * (1 - w_plano) + fino * w_plano
    w_mar = smooth01(MAR - 0.5, MAR - 3.0, G2)            # só abaixo da água
    largo = blur(G2, 7)
    G2 = G2 * (1 - w_mar) + largo * w_mar
    return G2.astype(np.float32)


# ---------------------------------------------------------------- 4) rampas

def regioes(G, B=8):
    M = (N - 1) // B
    # bloco caminhável = pelo menos metade dele abaixo de 40° (um corredor de rampa conta; um paredão não)
    s = (slope_deg(G[:M * B, :M * B]) < 40).reshape(M, B, M, B).mean(axis=(1, 3))
    z = G[:M * B, :M * B].reshape(M, B, M, B).mean(axis=(1, 3))
    walk = ((s >= 0.5) & (z > MAR + 0.5)).tolist()
    lab = [[0] * M for _ in range(M)]
    sizes = [0]
    n = 0
    for i in range(M):
        for j in range(M):
            if walk[i][j] and not lab[i][j]:
                n += 1
                q = deque([(i, j)])
                lab[i][j] = n
                c = 0
                while q:
                    a, b = q.popleft()
                    c += 1
                    for da, db in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                        x, y = a + da, b + db
                        if 0 <= x < M and 0 <= y < M and walk[x][y] and not lab[x][y]:
                            lab[x][y] = n
                            q.append((x, y))
                sizes.append(c)
    return np.array(lab, np.int32), np.array(sizes) * B * B, z, B


def amostra(G, x, y):
    i = np.clip(np.round(y).astype(int), 0, N - 1)
    j = np.clip(np.round(x).astype(int), 0, N - 1)
    return G[i, j]


def corredor(G, P, Q, zP, zQ, larg, borda, so_baixa=False):
    """Leva o chão para a reta P->Q (cota zP->zQ) num corredor; borda suave. Retorna a caixa mexida."""
    (px, py), (qx, qy) = P, Q
    R = larg / 2 + borda
    x0, x1 = int(min(px, qx) - R - 2), int(max(px, qx) + R + 3)
    y0, y1 = int(min(py, qy) - R - 2), int(max(py, qy) + R + 3)
    x0, y0 = max(x0, 0), max(y0, 0)
    x1, y1 = min(x1, N), min(y1, N)
    yy, xx = np.mgrid[y0:y1, x0:x1].astype(np.float32)
    dx, dy = qx - px, qy - py
    L2 = dx * dx + dy * dy
    t = np.clip(((xx - px) * dx + (yy - py) * dy) / L2, 0, 1)
    d = np.hypot(xx - (px + t * dx), yy - (py + t * dy))
    alvo = zP + t * (zQ - zP)
    w = smooth01(R, larg / 2, d)
    sub = G[y0:y1, x0:x1]
    if so_baixa:
        w = w * (sub > alvo)
    G[y0:y1, x0:x1] = sub * (1 - w) + alvo * w
    return (x0, y0, x1, y1)


def rampas(G, log):
    feitas = []
    rng = np.random.RandomState(7)
    for _ in range(14):
        lab, sizes, zb, B = regioes(G)
        main = int(np.argmax(sizes[1:])) + 1
        cand = [k for k in np.argsort(sizes)[::-1] if k != main and k > 0 and sizes[k] >= PLATO_MIN_KM2 * 1e6]
        cand = [k for k in cand if not any(f.get("reg_px") and lab[f["reg_px"][1] // B, f["reg_px"][0] // B] == k
                                           for f in feitas)]
        if not cand:
            break
        k = cand[0]
        reg = np.argwhere(lab == k)
        # borda do platô (células da região com vizinho fora dela)
        pad = np.pad(lab == k, 1)
        inner = pad[1:-1, 1:-1] & pad[:-2, 1:-1] & pad[2:, 1:-1] & pad[1:-1, :-2] & pad[1:-1, 2:]
        borda = np.argwhere((lab == k) & ~inner)
        if len(borda) > 160:
            borda = borda[rng.choice(len(borda), 160, replace=False)]
        mcells = np.argwhere(lab == main)
        ctr = reg.mean(0)
        opcoes = []
        for bi, bj in borda:
            zP = zb[bi, bj]
            dmax = 2000.0 / B
            near = mcells[(np.abs(mcells[:, 0] - bi) < dmax) & (np.abs(mcells[:, 1] - bj) < dmax)]
            if len(near) == 0:
                continue
            if len(near) > 3000:
                near = near[rng.choice(len(near), 3000, replace=False)]
            zQ = zb[near[:, 0], near[:, 1]]
            dist = np.hypot(near[:, 0] - bi, near[:, 1] - bj) * B
            dh = np.abs(zP - zQ)
            ok = (dist >= dh / math.tan(math.radians(RAMPA_GRAUS))) & (dist <= np.clip(3 * dh / math.tan(math.radians(RAMPA_GRAUS)), 120, 250))
            # rampa saindo para fora do platô (não atravessa o próprio platô)
            out = ((near[:, 0] - bi) * (bi - ctr[0]) + (near[:, 1] - bj) * (bj - ctr[1])) > 0
            sel = np.nonzero(ok & out)[0]
            for s in sel[:400]:
                qi, qj = near[s]
                P = ((bj + 0.5) * B, (bi + 0.5) * B)
                Q = ((qj + 0.5) * B, (qi + 0.5) * B)
                L = dist[s]
                n = max(int(L / 4), 3)
                tt = np.linspace(0, 1, n)
                xs = P[0] + tt * (Q[0] - P[0])
                ys = P[1] + tt * (Q[1] - P[1])
                g = amostra(G, xs, ys)
                r = zP + tt * (zQ[s] - zP)
                # não faz ponte sobre água nem trincheira/aterro gigante
                if (r < MAR + 1).any() or (g < MAR + 0.5).any():
                    continue
                mov = np.abs(g - r).mean()
                if mov > 8.0:
                    continue
                opcoes.append((mov + 0.02 * L, mov, P, Q, float(zP), float(zQ[s]), L))
        reg_px = [int(reg[len(reg) // 2][1] * B), int(reg[len(reg) // 2][0] * B)]
        opcoes.sort(key=lambda o: o[0])
        # testa as melhores (pontos de saída distintos): cava, confere se ligou; se não, desfaz e tenta a próxima
        usados, ligou = [], None
        for o in opcoes:
            if len(usados) >= 6:
                break
            if any(math.hypot(o[2][0] - u[0], o[2][1] - u[1]) < 40 for u in usados):
                continue
            usados.append(o[2])
            cost, mov, P, Q, zP, zQ, L = o
            vx, vy = P[0] - Q[0], P[1] - Q[1]
            nv = math.hypot(vx, vy)
            P2 = (P[0] + vx / nv * 8, P[1] + vy / nv * 8)       # entra 8 m no platô: começa no plano
            Gb = G.copy()
            caixa = corredor(G, P2, Q, zP, zQ, RAMPA_LARG, RAMPA_BORDA)
            lab2, _, _, _ = regioes(G)
            mi, mj = mcells[len(mcells) // 2]
            if lab2[reg_px[1] // B, reg_px[0] // B] == lab2[mi, mj] != 0:
                ligou = (P2, Q, zP, zQ, L, mov, caixa)
                break
            G[:] = Gb
        if ligou is None:
            log(f"  platô {sizes[k] / 1e6:.2f} km² sem rampa viável ({len(usados)} traçados testados)")
            feitas.append({"reg_px": reg_px, "falhou": True})
            continue
        P2, Q, zP, zQ, L, mov, caixa = ligou
        ang = math.degrees(math.atan(abs(zP - zQ) / (L + 8)))
        log(f"  rampa: platô {sizes[k] / 1e6:.2f} km² em ({(P2[0] - 4064) / 1000:+.2f},{(P2[1] - 4064) / 1000:+.2f}) km "
            f"-> ({(Q[0] - 4064) / 1000:+.2f},{(Q[1] - 4064) / 1000:+.2f}) km, {L:.0f} m, {ang:.0f}°, desnível "
            f"{abs(zP - zQ):.0f} m, corte/aterro médio {mov:.1f} m")
        feitas.append({"reg_px": reg_px, "P": P2, "Q": Q, "caixa": caixa, "graus": ang, "comp_m": L})
    lab, sizes, _, _ = regioes(G)
    main = int(np.argmax(sizes[1:])) + 1
    resto = sorted([s for k, s in enumerate(sizes) if k and k != main and s >= PLATO_MIN_KM2 * 1e6], reverse=True)
    log(f"  região principal {sizes[main] / 1e6:.1f} km²; platôs ≥{PLATO_MIN_KM2} km² ainda isolados: "
        f"{[round(s / 1e6, 2) for s in resto]}")
    return [f for f in feitas if "P" in f]


# ---------------------------------------------------------------- 5) rios

def rios(G, K, OFF_cm, log):
    rs = json.load(open(RIOS_IN, encoding="utf-8"))
    for r in rs:
        pts = np.array(r["pontos_cm"], np.float64)
        pts[:, 2] = OFF_cm + K * pts[:, 2]
        larg = np.array(r["largura_cm"], np.float64) / 100.0
        px = pts[:, 0] / 100 + 4064
        py = pts[:, 1] / 100 + 4064
        seg = np.hypot(np.diff(px), np.diff(py))
        cum = np.concatenate([[0], np.cumsum(seg)])
        tt = np.arange(0, cum[-1], 1.0)
        xs = np.interp(tt, cum, px)
        ys = np.interp(tt, cum, py)
        ws = np.interp(tt, cum, larg)
        g = amostra(G, xs, ys)
        s = np.minimum.accumulate(g + 0.3)
        s = np.maximum(s, MAR)
        cav = g > s - 0.25
        n_cav = 0
        prof = 0.0
        if cav.any():
            idx = np.nonzero(cav)[0]
            # agrupa trechos contínuos e cava cada um como corredor que segue a superfície
            grupos = np.split(idx, np.nonzero(np.diff(idx) > 3)[0] + 1)
            for gr in grupos:
                a, b = max(gr[0] - 6, 0), min(gr[-1] + 6, len(tt) - 1)
                for u in range(a, b, 6):
                    v = min(u + 6, b)
                    corredor(G, (xs[u], ys[u]), (xs[v], ys[v]), s[u] - 0.8, s[v] - 0.8, max(ws[u], 4.0),
                             6.0, so_baixa=True)
                prof = max(prof, float((g[gr] - s[gr]).max()))
                n_cav += len(gr)
        # superfície nos pontos do traçado. Cachoeira = trecho seguido de quedas > 3 m entre pontos cuja queda
        # total passa de 8 m com inclinação média ≥ 15°; o resto é corredeira (a fita do rio já desce)
        sp = np.interp(cum, tt, s) if len(tt) > 1 else pts[:, 2] / 100
        r["pontos_cm"] = [[float(x), float(y), float(z * 100)] for (x, y, _), z in zip(pts, sp)]
        cach = []
        i = 0
        while i < len(sp) - 1:
            if sp[i] - sp[i + 1] > 3.0 and sp[i + 1] > MAR + 0.1:
                j = i
                while j + 1 < len(sp) - 1 and sp[j + 1] - sp[j + 2] > 3.0 and sp[j + 2] > MAR + 0.1:
                    j += 1
                queda = sp[i] - sp[j + 1]
                horiz = cum[j + 1] - cum[i]
                if queda >= 8.0 and math.degrees(math.atan2(queda, horiz)) >= 15.0:
                    cach.append({"topo_cm": [float(pts[i, 0]), float(pts[i, 1]), float(sp[i] * 100)],
                                 "base_cm": [float(pts[j + 1, 0]), float(pts[j + 1, 1]), float(sp[j + 1] * 100)],
                                 "largura_cm": float(larg[i] * 100), "queda_m": round(float(queda), 1)})
                i = j + 1
            else:
                i += 1
        r["cachoeiras"] = cach
        log(f"  {r['nome']}: leito cavado em {n_cav} m de rio (até {prof:.1f} m), {len(cach)} cachoeiras")
    with open(RIOS_OUT, "w", encoding="utf-8") as f:
        json.dump(rs, f, ensure_ascii=False, indent=1)
    return rs


# ---------------------------------------------------------------- imagens

def painel(G0, G1, alvos, nome):
    T = 300
    cols = min(len(alvos), 5)
    lin = (len(alvos) + cols - 1) // cols
    W = Image.new("RGB", (cols * (2 * T + 16), lin * (T + 26)), (18, 18, 22))
    D = ImageDraw.Draw(W)
    for k, (cx, cy, R, rot) in enumerate(alvos):
        i, j = int(cy), int(cx)
        i0, i1, j0, j1 = max(i - R, 0), min(i + R, N), max(j - R, 0), min(j + R, N)
        x = (k % cols) * (2 * T + 16)
        y = (k // cols) * (T + 26)
        for c, A in enumerate((G0, G1)):
            im = Image.fromarray(hill(A[i0:i1, j0:j1])).resize((T, T))
            W.paste(im, (x + c * (T + 4), y))
        D.text((x, y + T + 4), f"{rot}  (antes | depois)", fill=(235, 235, 235))
    W.save(f"{IMG}/reparo_{nome}.png")


def main(src, dst, K):
    OFF_cm = MAR * 100 * (1 - K)
    raw = np.fromfile(src, "<u2").reshape(N, N).astype(np.float32)
    G = ((OFF_cm + K * (raw - 32768) * 200 / 128) / 100).astype(np.float32)
    G0 = G.copy()
    linhas = []

    def log(m):
        print(m)
        linhas.append(m)

    log(f"[reparo] K={K}: pico {G.max() - MAR:.0f} m acima do mar")
    log(f"1) picos de vértice corrigidos: {tira_picos(G)}")
    for cx, cy, rad in CIRCULOS:
        tampa_circulo(G, cx, cy, rad)
    log(f"2) círculos tampados: {len(CIRCULOS)}")
    G = suaviza_degraus(G)
    log("3) degraus suavizados (plano < 15–25° e fundo do mar)")
    G3 = G.copy()
    log("4) rampas:")
    rp = rampas(G, log)
    log("5) rios:")
    rios(G, K, OFF_cm, log)
    d = np.abs(G - G0)
    log(f"mudança: {100 * (d > 0.3).mean():.1f}% da área > 30 cm; máx {d.max():.1f} m")
    out = np.clip(np.round((G * 100 - OFF_cm) / K * 128 / 200 + 32768), 0, 65535).astype("<u2")
    out.tofile(dst)
    log(f"gravado {dst}")
    # imagens
    painel(G0, G, [(km2px(cx), km2px(cy), int(rad * 2.5), f"círculo ({cx:+.2f},{cy:+.2f})")
                   for cx, cy, rad in CIRCULOS], "circulos")
    if rp:
        alv = []
        for f in rp:
            (px, py), (qx, qy) = f["P"], f["Q"]
            R = int(max(abs(px - qx), abs(py - qy)) / 2 + 120)
            alv.append(((px + qx) / 2, (py + qy) / 2, R, f"rampa {f['comp_m']:.0f} m {f['graus']:.0f}°"))
        painel(G3, G, alv, "rampas")
    painel(G0, G, [(km2px(-2.6), km2px(-1.5), 450, "plataforma do mar NO"),
                   (km2px(-1.6), km2px(-1.3), 300, "plano baixo"),
                   (km2px(2.95), km2px(2.15), 450, "ilha SE")], "degraus")
    with open(f"{IMG}/reparo_log.txt", "w", encoding="utf-8") as f:
        f.write("\n".join(linhas))


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    a = sys.argv[1:]
    k = 0.65
    if "--k" in a:
        k = float(a[a.index("--k") + 1])
        del a[a.index("--k"):a.index("--k") + 2]
    main(a[0], a[1], k)
