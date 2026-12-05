# mountain_benches.py — montanhas exploráveis em bancadas (Arraxis), no padrão que o usuário esculpiu em Velkaris.
#
# Trabalha em cima do relevo ATUAL (base + Escultura do usuário) e soma a diferença só na base, para a Escultura
# continuar por cima, intacta:
#   py tools/world/mountain_benches.py <relevo_atual.raw> <base_atual.raw> <base_nova.raw>
#
# 1) Bancadas novas (zones.json -> bancadas.montanhas): em cada montanha, nos setores dados, patamares que seguem
#    a curva de nível a cada `espaco_m` de altura, com largura `largura_m` (piso plano, paredão entre níveis).
# 2) Ligações (bancadas.ligar_zonas): todo patamar andável (>= min_ha) dessas zonas que não está na rede principal
#    ganha uma RAMPA DE ENCOSTA até o patamar ligado mais conveniente: a rampa corre na diagonal do paredão
#    (comprimento ~ desnível / greide), não reto contra ele. Patamares grandes ganham uma segunda ligação (volta),
#    para nenhuma área depender de um caminho único.
# 3) Relatório + bancadas.json (rampas, patamares, spots e entradas de caverna para o dressing).
#
# Princípios (pesquisa de level design de MMO): progressão em espiral subindo (mais alto = mais difícil, marco no
# topo); nunca um caminho sinuoso único (cada conjunto com volta/atalho); terreno legível (rampas pintadas como
# trilha); patamar largo o bastante para combate em grupo (>= 25 m); greide de rampa até ~25%.
import json
import math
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

G4 = sz.G4
OUT = sz.OUT
N = sz.N


def angle_mask(shape, c4, setores):
    yy, xx = np.mgrid[0:shape[0], 0:shape[1]].astype(np.float32)
    ang = (np.degrees(np.arctan2(yy - c4[1], xx - c4[0])) + 360) % 360  # 0 = leste, 90 = sul (y para baixo)
    m = np.zeros(shape, bool)
    for a0, a1 in setores:
        a0, a1 = a0 % 360, a1 % 360
        m |= ((ang >= a0) & (ang <= a1)) if a0 <= a1 else ((ang >= a0) | (ang <= a1))
    return m, np.hypot(xx - c4[0], yy - c4[1]) * G4


def carve_benches(h, mt, keep):
    c4 = sz.p4(mt["centro"])
    sec, dist = angle_mask(h.shape, c4, mt["setores"])
    zona = sec & (dist < mt["raio_m"]) & (h > 2)
    vals = h[zona]
    if vals.size < 100:
        return []
    lo = float(np.percentile(vals, 15)) + mt.get("margem_base_m", 15)
    hi = float(np.percentile(vals, 97)) - 15
    esp = mt["espaco_m"]
    niveis = list(np.arange(lo, hi, esp))
    gy, gx = np.gradient(sz.gblur(h, 1.5), G4)
    sl = np.hypot(gx, gy)
    feitos = []
    flanco = zona & (sl > 0.25) & (keep < 0.5)
    for L in niveis:
        k = np.minimum(mt["largura_m"] * np.clip(sl, 0.3, 1.5), 0.6 * esp)
        cut = flanco & (h > L) & (h < L + k)
        if cut.sum() * 16 < 1500:  # menos de 0,15 ha: não vale a pena
            continue
        w = np.clip(sz.gblur(cut.astype(np.float32), 1.0) * 1.4, 0, 1) * flanco
        h[:] = np.where(w > 0, h * (1 - w) + L * w, h)
        feitos.append(round(float(L)))
    return feitos


def ramp_edge(h, A, B, largura):
    """Rampa reta de A até B (px4), alturas lineares, laterais com no máx. 50% (ombro proporcional)."""
    hA, hB = float(h[int(A[1]), int(A[0])]), float(h[int(B[1]), int(B[0])])
    pts = [A, B]
    x0, y0, x1, y1 = sz.window(pts, largura / 2 + 60, h.shape)
    d, along, total = sz.seg_field(pts, x0, y0, x1, y1)
    t = np.clip(along / max(total, 1e-3), 0, 1)
    tgt = hA + (hB - hA) * t
    hw = h[y0:y1, x0:x1]
    sh = np.clip(np.abs(tgt - hw) / 0.5, 6.0, 60.0)
    w = sz.ss(largura / 2 + sh, largura / 2, d)
    h[y0:y1, x0:x1] = hw * (1 - w) + tgt * w
    return total, hB - hA


def cmd(rel_path, base_path, out_path):
    Z = sz.Z
    B = Z["bancadas"]
    h0 = sz.load_rel4(rel_path)
    h = h0.copy()
    shp = h.shape
    zi8 = sz.zone_index((1017, 1017))
    zi = np.repeat(np.repeat(zi8, 2, 0), 2, 1)
    zi = np.pad(zi, ((0, max(shp[0] - zi.shape[0], 0)), (0, max(shp[1] - zi.shape[1], 0))), mode="edge")[:shp[0], :shp[1]]
    zid = {z["id"]: k for k, z in enumerate(Z["zones"])}
    G = json.load(open("D:/UmbraArt/terrain/world/out/guias.json", encoding="utf-8"))
    keep = np.zeros(shp, np.float32)  # cidades e lago ficam como estão
    for c in G["cidades"]:
        c4 = ((c["pos_cm"][0] / 100 + 4064) / G4, (c["pos_cm"][1] / 100 + 4064) / G4)
        (x0, y0, x1, y1), d = sz.disc(h, c4, 260)
        keep[y0:y1, x0:x1] = np.maximum(keep[y0:y1, x0:x1], sz.ss(260, 200, d))
    for ev in Z.get("evitar", []):
        c4 = sz.p4(ev["p"])
        (x0, y0, x1, y1), d = sz.disc(h, c4, ev["r_m"] + 40)
        keep[y0:y1, x0:x1] = np.maximum(keep[y0:y1, x0:x1], sz.ss(ev["r_m"] + 40, ev["r_m"], d))

    print("1) bancadas novas", flush=True)
    for mt in B["montanhas"]:
        niv = carve_benches(h, mt, keep)
        print(f"   {mt['nome']}: {len(niv)} patamares {niv}")

    print("2) ligações entre patamares", flush=True)
    gmax = B["greide"]
    larg = B["largura_rampa_m"]
    alvo = np.isin(zi, [zid[z] for z in B["ligar_zonas"]])
    rampas = []
    for rodada in range(3):
        walk = sz.walk_of(h)
        lab, sizes = sz.label4(walk)
        main = int(np.argmax(sizes[1:]) + 1)
        pecas = [i for i in range(1, len(sizes))
                 if i != main and sizes[i] * 16 / 1e4 >= B["min_ha"] and alvo[lab == i].mean() > 0.5]
        if not pecas:
            break
        ligado = {main}
        sample = {}

        def amostra(i, n):
            if (i, n) not in sample:
                ii, jj = np.where(lab == i)
                sel = np.linspace(0, ii.size - 1, min(ii.size, n)).astype(int)
                sample[(i, n)] = (jj[sel].astype(np.float32), ii[sel].astype(np.float32))
            return sample[(i, n)]

        mx, my = amostra(main, 6000)
        pend = sorted(pecas, key=lambda i: -sizes[i])
        feitos = 0
        while pend:
            best = None
            for i in pend:
                px, py = amostra(i, 300)
                hp = h[py.astype(int), px.astype(int)]
                for j in list(ligado):
                    qx, qy = (mx, my) if j == main else amostra(j, 300)
                    hq = h[qy.astype(int), qx.astype(int)]
                    dd = np.hypot(px[:, None] - qx[None, :], py[:, None] - qy[None, :]) * G4
                    dh = np.abs(hp[:, None] - hq[None, :])
                    need = np.maximum(dh / gmax, 20.0)
                    # rampa de encosta: distância parecida com a necessária (nem reta contra o paredão,
                    # nem longa demais); penaliza desnível grande (prefere o vizinho de nível)
                    score = np.abs(dd - need * 1.1) + 0.6 * dh + np.where(dd < need, 1e4, 0)
                    k = int(np.argmin(score))
                    a, b = np.unravel_index(k, score.shape)
                    if best is None or score[a, b] < best[0]:
                        best = (float(score[a, b]), i, j, (float(px[a]), float(py[a])), (float(qx[b]), float(qy[b])))
            if best is None or best[0] > 5e3:
                break
            _, i, j, A, Bp = best
            n0 = int(np.hypot(Bp[0] - A[0], Bp[1] - A[1])) + 2
            xs_ = np.linspace(A[0], Bp[0], n0).astype(int)
            ys_ = np.linspace(A[1], Bp[1], n0).astype(int)
            if float(h0[ys_, xs_].min()) < 0.5:  # não atravessa água
                pend.remove(i)
                continue
            total, dh = ramp_edge(h, A, Bp, larg)
            rampas.append({"de": int(i), "para": int(j), "comprimento_m": round(total), "desnivel_m": round(dh, 1),
                           "greide_pct": round(abs(dh) / max(total, 1) * 100, 1),
                           "pts_cm": [[round((A[0] * G4 - 4064) * 100), round((A[1] * G4 - 4064) * 100)],
                                      [round((Bp[0] * G4 - 4064) * 100), round((Bp[1] * G4 - 4064) * 100)]]})
            ligado.add(i)
            pend.remove(i)
            feitos += 1
            # volta: patamar grande ganha uma segunda ligação a outro patamar já ligado (sem caminho único)
            if sizes[i] * 16 / 1e4 >= B["volta_min_ha"] and len(ligado) > 2:
                px, py = amostra(i, 300)
                hp = h[py.astype(int), px.astype(int)]
                best2 = None
                for j2 in list(ligado - {i, j}):
                    qx, qy = (mx, my) if j2 == main else amostra(j2, 300)
                    hq = h[qy.astype(int), qx.astype(int)]
                    dd = np.hypot(px[:, None] - qx[None, :], py[:, None] - qy[None, :]) * G4
                    dh = np.abs(hp[:, None] - hq[None, :])
                    need = np.maximum(dh / gmax, 20.0)
                    score = np.abs(dd - need * 1.1) + 0.6 * dh + np.where(dd < need, 1e4, 0) + np.where(dd > 900, 1e4, 0)
                    kk = int(np.argmin(score))
                    a2, b2 = np.unravel_index(kk, score.shape)
                    if best2 is None or score[a2, b2] < best2[0]:
                        best2 = (float(score[a2, b2]), j2, (float(px[a2]), float(py[a2])), (float(qx[b2]), float(qy[b2])))
                if best2 and best2[0] < 2000:
                    _, j2, A2, B2 = best2
                    n2 = int(np.hypot(B2[0] - A2[0], B2[1] - A2[1])) + 2
                    if float(h0[np.linspace(A2[1], B2[1], n2).astype(int), np.linspace(A2[0], B2[0], n2).astype(int)].min()) >= 0.5:
                        t2, d2 = ramp_edge(h, A2, B2, larg)
                        rampas.append({"de": int(i), "para": int(j2), "volta": True, "comprimento_m": round(t2),
                                       "desnivel_m": round(d2, 1), "greide_pct": round(abs(d2) / max(t2, 1) * 100, 1),
                                       "pts_cm": [[round((A2[0] * G4 - 4064) * 100), round((A2[1] * G4 - 4064) * 100)],
                                                  [round((B2[0] * G4 - 4064) * 100), round((B2[1] * G4 - 4064) * 100)]]})
        print(f"   rodada {rodada + 1}: {feitos} rampas de encosta")
        if not feitos:
            break

    walk = sz.walk_of(h)
    lab, sizes = sz.label4(walk)
    main = int(np.argmax(sizes[1:]) + 1)

    print("3) validação", flush=True)
    for zk in B["ligar_zonas"]:
        k = zid[zk]
        inz = (zi == k) & walk
        frac = float((lab[inz] == main).mean()) if inz.any() else 0
        print(f"   {zk} {Z['zones'][k]['nome'][:30]:30s} chão ligado: {frac * 100:5.1f}%")

    # patamares (para spots/cavernas): áreas planas grandes fora da rede antiga, dentro das zonas
    gy, gx = np.gradient(sz.gblur(h, 1.5), G4)
    plano = (np.hypot(gx, gy) < 0.2) & walk & alvo
    labp, sizp = sz.label4(plano)
    patamares = []
    for i in range(1, len(sizp)):
        if sizp[i] * 16 / 1e4 < B["spot_min_ha"]:
            continue
        ii, jj = np.where(labp == i)
        k = len(ii) // 2
        # ponto mais central (mais longe da borda) do patamar
        cx, cy = float(np.median(jj)), float(np.median(ii))
        d2 = (jj - cx) ** 2 + (ii - cy) ** 2
        k = int(np.argmin(d2))
        patamares.append({"ha": round(sizp[i] * 16 / 1e4, 1), "alt_m": round(float(np.median(h[ii, jj]))),
                          "pos_cm": [round((jj[k] * G4 - 4064) * 100), round((ii[k] * G4 - 4064) * 100),
                                     round((float(h[ii[k], jj[k]]) + sz.SEA) * 100)]})
    # entradas de caverna: pé do paredão acima de um patamar (um por montanha nova e por patamar grande)
    cavernas = []
    sl = np.hypot(gx, gy)
    for p in sorted(patamares, key=lambda q: -q["ha"])[:B["max_cavernas"]]:
        cx4, cy4 = p["pos_cm"][0] / 100 / G4 + 4064 / G4, p["pos_cm"][1] / 100 / G4 + 4064 / G4
        (x0, y0, x1, y1), d = sz.disc(h, (cx4, cy4), 120)
        hw = h[y0:y1, x0:x1]
        parede = (sl[y0:y1, x0:x1] > 1.0) & (hw > p["alt_m"] - sz.SEA * 0 - 0) & (d < 120)
        if not parede.any():
            continue
        ii, jj = np.where(parede)
        k = int(np.argmin(d[ii, jj]))
        wy, wx = ii[k] + y0, jj[k] + x0
        yaw = math.degrees(math.atan2(-gy[wy, wx], -gx[wy, wx]))  # de frente para a descida
        cavernas.append({"pos_cm": [round((wx * G4 - 4064) * 100), round((wy * G4 - 4064) * 100),
                                    round((float(h[int(cy4), int(cx4)]) + sz.SEA) * 100)], "yaw": round(yaw, 1)})
    with open(os.path.join(OUT, "bancadas.json"), "w", encoding="utf-8") as f:
        json.dump({"rampas": rampas, "patamares": patamares, "cavernas": cavernas}, f, ensure_ascii=False, indent=1)
    print(f"   {len(rampas)} rampas, {len(patamares)} patamares (>= {B['spot_min_ha']} ha), {len(cavernas)} entradas de caverna")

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
    print(f"   base nova -> {out_path} (subida máx {float(delta.max()):.0f} m, descida máx {float(-delta.min()):.0f} m)")

    # preview
    hh = h[::2, ::2]
    gy2, gx2 = np.gradient(hh, 8.0)
    shd = np.clip((gx2 * 0.5 + gy2 * 0.6 + 0.62) / np.sqrt(gx2 ** 2 + gy2 ** 2 + 1), 0, 1)
    img = np.stack([100 + 120 * shd, 110 + 110 * shd, 90 + 100 * shd], -1)
    w2 = walk[::2, ::2]
    img[~w2 & (hh > 0.5)] *= 0.5
    img[(lab[::2, ::2] == main) & w2] = img[(lab[::2, ::2] == main) & w2] * 0.7 + np.array([60, 160, 60]) * 0.3
    img[hh <= 0.5] = (25, 45, 80)
    im = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8))
    dr = ImageDraw.Draw(im)
    for r in rampas:
        dr.line([((q[0] / 100 + 4064) / 8, (q[1] / 100 + 4064) / 8) for q in r["pts_cm"]], fill=(255, 220, 0), width=3)
    for c in cavernas:
        x, y = (c["pos_cm"][0] / 100 + 4064) / 8, (c["pos_cm"][1] / 100 + 4064) / 8
        dr.rectangle([x - 3, y - 3, x + 3, y + 3], fill=(200, 60, 255))
    im.save(os.path.join(OUT, "mapa_bancadas.png"))


if __name__ == "__main__":
    cmd(sys.argv[1], sys.argv[2], sys.argv[3])
