# compact_escarpas.py — compacta escarpas largas (40–55°, "encosta morta") em paredão único entre platôs.
#
#   py -I tools/world/compact_escarpas.py simular <relevo_atual.raw>
#   py -I tools/world/compact_escarpas.py aplicar <relevo_atual.raw> <base_atual.raw> <base_nova.raw>
#
# Problema: o relevo tem faixas de 80–150 m entre 40° e 55° nas bordas de zona e entre bancadas: íngremes demais
# para andar (WALK_SLOPE da zone = 40°) e largas demais para ler como paredão. Ocupam 20–48% de algumas zonas.
# Algoritmo (grade de 4 m):
#   1. Platôs = chão confortável (≤ plato_graus). Dilatação progressiva das alturas dos platôs dá, para cada
#      ponto de escarpa, o platô MAIS PRÓXIMO acima (Hu, d_up) e abaixo (Hl, d_dn).
#   2. A transição vira um paredão de ~parede_graus no meio da faixa (t = d_dn / (d_dn + d_up)); os dois platôs
#      crescem para dentro dela. Nenhuma altura nova: tudo fica entre Hl e Hu.
#   3. Não mexe em: estradas/rampas/rios (máscara T_Umbra_Caminhos), lago protegido, costa (< 3 m do mar),
#      faces com desnível > desnivel_max_m (montanha continua montanha), faixa mais estreita que o paredão alvo.
# Critério (padrão de MMO, zonas de nivelamento): andável ≥ 80%, encosta morta (40–55°) ≤ 5%, chão ligado à rede
# principal ≥ 95%. "simular" só mede e gera imagens em out/escarpas; "aplicar" soma a diferença na base (o import
# do MCP grava na camada base; a Escultura do usuário fica intacta).
import json
import os
import sys

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
_argv = sys.argv[:]
sys.argv = sys.argv[:1]
import sculpt_zones as sz  # noqa: E402
sys.argv = _argv

OUT = os.path.join(os.path.dirname(sz.OUT), "escarpas")
CAMINHOS = os.path.join(os.path.dirname(sz.OUT), "auto", "T_Umbra_Caminhos.png")
CFG = {
    "plato_graus": 26.0,      # chão confortável que serve de platô
    "escarpa_graus": 38.0,    # a partir daqui o ponto pode ser compactado
    "parede_graus": 58.0,     # inclinação média do paredão novo (o pico da curva fica ~10° acima)
    "alcance_m": 200.0,       # distância máxima até um platô (cada lado)
    "desnivel_min_m": 8.0,
    "desnivel_max_m": 120.0,  # acima disso é face de montanha: fica como está
    "protege_caminho_m": 10.0,
    "zonas_fora": [],         # ids de zona a não mexer
}
G = 4.0
WALK_DEG = float(np.degrees(np.arctan(sz.WALK_SLOPE)))


def log(msg):
    print("[escarpas] " + msg)


def deg_of(a):
    gy, gx = np.gradient(a, G)
    return np.degrees(np.arctan(np.hypot(gx, gy))).astype(np.float32)


def shift_stack(a, fill):
    p = np.pad(a, 1, constant_values=fill)
    return (p[:-2, 1:-1], p[2:, 1:-1], p[1:-1, :-2], p[1:-1, 2:], p[:-2, :-2], p[:-2, 2:], p[2:, :-2], p[2:, 2:])


def nearest_plateaus(h, seed):
    """Para cada ponto: altura e distância (m) do platô mais próximo ACIMA e ABAIXO dele."""
    big = np.float32(1e9)
    hmax = np.where(seed, h, -big).astype(np.float32)
    hmin = np.where(seed, h, big).astype(np.float32)
    Hu = np.full(h.shape, np.nan, np.float32)
    Hl = np.full(h.shape, np.nan, np.float32)
    du = np.full(h.shape, np.nan, np.float32)
    dd = np.full(h.shape, np.nan, np.float32)
    steps = int(CFG["alcance_m"] / G)
    for k in range(1, steps + 1):
        hmax = np.maximum.reduce((hmax,) + shift_stack(hmax, -big))
        hmin = np.minimum.reduce((hmin,) + shift_stack(hmin, big))
        up = np.isnan(du) & (hmax > h + 2.0)
        Hu[up], du[up] = hmax[up], k * G
        dn = np.isnan(dd) & (hmin < h - 2.0)
        Hl[dn], dd[dn] = hmin[dn], k * G
    return Hu, Hl, du, dd


def protection(h):
    prot = np.zeros(h.shape, np.float32)
    if os.path.isfile(CAMINHOS):
        cam = np.asarray(Image.open(CAMINHOS).convert("RGB").resize(h.shape[::-1], Image.BILINEAR), np.float32) / 255.0
        r = CFG["protege_caminho_m"] / G
        prot = np.clip(sz.gblur((np.maximum(cam[..., 0], cam[..., 1]) > 0.2).astype(np.float32), r) * 4.0, 0, 1)
    else:
        log(f"AVISO: {CAMINHOS} ausente (rode terrain_masks.py): estradas/rios sem proteção")
    yy, xx = np.mgrid[0:h.shape[0], 0:h.shape[1]].astype(np.float32)
    for ev in sz.Z.get("evitar", []):
        if "protege_rx_m" in ev:
            c = sz.p4(ev["p"])
            e = np.hypot((xx - c[0]) * G / ev["protege_rx_m"], (yy - c[1]) * G / ev["protege_ry_m"])
            prot = np.maximum(prot, sz.ss(1.15, 1.0, e))
    prot = np.maximum(prot, 1 - sz.ss(1.0, 3.0, h))       # costa
    return prot


def compact(h):
    deg = deg_of(h)
    land = h > 0.5
    seed = land & (deg <= CFG["plato_graus"])
    log("procurando platôs acima/abaixo de cada escarpa")
    Hu, Hl, du, dd = nearest_plateaus(h, seed)
    ok = ~np.isnan(Hu) & ~np.isnan(Hl)
    Hu, Hl = np.where(ok, Hu, h), np.where(ok, Hl, h)
    du, dd = np.where(ok, du, 1.0), np.where(ok, dd, 1.0)
    dh = Hu - Hl
    dtot = du + dd
    t = dd / dtot
    wall_w = dh / np.tan(np.radians(CFG["parede_graus"]))      # largura horizontal do paredão (m)
    f = np.clip(wall_w / np.maximum(dtot, 1e-3), 0.05, 1.0)
    prof = sz.ss(0.5 - f / 2, 0.5 + f / 2, t)
    hn = Hl + dh * prof
    # Só onde JÁ não dá para andar (+1 ponto de margem): encosta andável de 30–40° é caminho natural entre
    # platôs e não vira paredão.
    band = land & (np.maximum.reduce((deg,) + shift_stack(deg, 0.0)) > WALK_DEG)
    zi = np.repeat(np.repeat(sz.zone_index((1017, 1017)), 2, 0), 2, 1)[:h.shape[0], :h.shape[1]]
    fora = np.isin(zi, [k for k, z in enumerate(sz.Z["zones"]) if z["id"] in CFG["zonas_fora"]])
    valid = (band & ok & (dh >= CFG["desnivel_min_m"]) & (dh <= CFG["desnivel_max_m"])
             & (dtot > wall_w * 1.3) & ~fora).astype(np.float32)
    w = np.clip(sz.gblur(valid, 1.0), 0, 1) * (1 - protection(h))
    walk0 = deg <= WALK_DEG
    # Regra: chão que era andável continua andável. Cada ponto perdido reduz a mudança em volta dele aos poucos
    # (raio curto, 50% por rodada): desfazer tudo num raio grande anulava a escarpa inteira.
    # Depois de 20 rodadas suaves, desfaz por completo até não sobrar NENHUM ponto perdido: um único ponto numa
    # passagem estreita corta uma região inteira da rede.
    for it in range(80):
        h2 = (h * (1 - w) + hn * w).astype(np.float32)
        lost = land & walk0 & (deg_of(h2) > WALK_DEG)
        if not lost.any():
            log(f"  rodada {it + 1}: nenhum ponto andável perdido")
            break
        hard = it >= 20
        undo = np.clip(sz.gblur(lost.astype(np.float32), 1.0 if not hard else 2.0) * 4.0, 0, 1) * (0.5 if not hard else 1.0)
        w = w * (1 - undo)
        if it % 5 == 0:
            log(f"  rodada {it + 1}: {int(lost.sum())} pontos andáveis perdidos -> mudança reduzida em volta")
    h2 = (h * (1 - w) + hn * w).astype(np.float32)
    global FACE
    FACE = ok & (dh > CFG["desnivel_max_m"])      # face de montanha: cenário/borda, fora da métrica jogável
    return h2, w, zi


FACE = None


def label_walk(walk):
    """Componentes andáveis na grade de 4 m (a mesma da regra), vizinhança de 4."""
    from collections import deque
    H, W = walk.shape
    lab = np.zeros((H, W), np.int32)
    wl = walk.ravel()
    lb = lab.ravel()
    cid = 0
    for start in np.flatnonzero(wl):
        if lb[start]:
            continue
        cid += 1
        lb[start] = cid
        q = deque([start])
        while q:
            p = q.popleft()
            y, x = divmod(p, W)
            for n in ((p - W) if y else -1, (p + W) if y < H - 1 else -1, (p - 1) if x else -1, (p + 1) if x < W - 1 else -1):
                if n >= 0 and wl[n] and not lb[n]:
                    lb[n] = cid
                    q.append(n)
    return lab


def metrics(h, zi):
    deg = deg_of(h)
    land = h > 0.5
    walk_all = land & (deg <= WALK_DEG)
    lab = label_walk(walk_all)
    face = FACE if FACE is not None else np.zeros(h.shape, bool)
    out = {}
    rows = [("_total", land)] + [(z["id"], land & (zi == k)) for k, z in enumerate(sz.Z["zones"])]
    for name, m in rows:
        a = max(int(m.sum()), 1)
        walk = m & walk_all
        # "ligado" = fração do chão andável da zona que está no maior pedaço andável DA ZONA + vizinhança
        # (ilhas como a Z13 contam pelo próprio maior pedaço, não pelo continente)
        cnt = np.bincount(lab[walk].ravel()) if walk.any() else np.zeros(2, int)
        biggest = cnt[1:].max() if cnt.size > 1 else 0
        jog = m & ~face
        out[name] = {"andavel": round(walk.sum() / a * 100, 1),
                     "confortavel": round((m & (deg <= 25)).sum() / a * 100, 1),
                     "encosta_morta": round((m & (deg > WALK_DEG) & (deg < 55)).sum() / a * 100, 1),
                     "encosta_morta_jogavel": round((jog & (deg > WALK_DEG) & (deg < 55)).sum() / max(int(jog.sum()), 1) * 100, 1),
                     "paredao": round((m & (deg >= 55)).sum() / a * 100, 1),
                     "ligado": round(biggest / max(int(walk.sum()), 1) * 100, 1)}
    return out, deg


def class_img(h, deg):
    land = h > 0.5
    img = np.zeros(h.shape + (3,), np.uint8)
    img[land] = (70, 110, 60)
    img[land & (deg > 25)] = (140, 150, 70)
    img[land & (deg > WALK_DEG) & (deg < 55)] = (230, 120, 30)
    img[land & (deg >= 55)] = (150, 40, 40)
    img[~land] = (20, 30, 50)
    return Image.fromarray(img)


def simular(rel):
    os.makedirs(OUT, exist_ok=True)
    h = sz.load_rel4(rel)[:2032, :2032]
    h2, w, zi = compact(h)
    m0, d0 = metrics(h, zi)
    m1, d1 = metrics(h2, zi)
    nz = {z["id"]: z for z in sz.Z["zones"]}
    print(f"{'zona':6s} {'bioma':11s} {'andavel':>13s} {'enc.morta':>11s} {'e.m.jogavel':>11s} {'paredao':>11s}"
          f" {'confort.':>11s} {'ligado':>12s}")
    for k in m0:
        a, b = m0[k], m1[k]
        bio = nz[k]["pintura"] if k in nz else "(mapa)"
        print(f"{k:6s} {bio:11s} {a['andavel']:5.1f}->{b['andavel']:5.1f}  {a['encosta_morta']:4.1f}->{b['encosta_morta']:4.1f}"
              f"  {a['encosta_morta_jogavel']:4.1f}->{b['encosta_morta_jogavel']:4.1f}"
              f"  {a['paredao']:4.1f}->{b['paredao']:4.1f}  {a['confortavel']:4.1f}->{b['confortavel']:4.1f}"
              f"  {a['ligado']:5.1f}->{b['ligado']:5.1f}")
    dz = h2 - h
    log(f"área mexida: {(w > 0.05).mean() * 100 / max((h > 0.5).mean(), 1e-6):.1f}% da terra; "
        f"mudança máx +{dz.max():.1f}/{dz.min():.1f} m, media |dz| na area mexida {np.abs(dz)[w > 0.05].mean():.1f} m")
    a = class_img(h, d0).resize((1016, 1016), Image.NEAREST)
    b = class_img(h2, d1).resize((1016, 1016), Image.NEAREST)
    side = Image.new("RGB", (2032, 1016))
    side.paste(a, (0, 0))
    side.paste(b, (1016, 0))
    side.save(os.path.join(OUT, "antes_depois.png"))
    dimg = np.zeros(h.shape + (3,), np.uint8) + 30
    dimg[..., 0] = np.clip(128 + dz * 6, 0, 255)
    dimg[..., 2] = np.clip(128 - dz * 6, 0, 255)
    dimg[h <= 0.5] = (15, 20, 35)
    Image.fromarray(dimg).resize((1016, 1016)).save(os.path.join(OUT, "diferenca.png"))
    json.dump({"cfg": CFG, "antes": m0, "depois": m1}, open(os.path.join(OUT, "relatorio.json"), "w", encoding="utf-8"),
              ensure_ascii=False, indent=1)
    log(f"imagens em {OUT}")
    return h, h2


def aplicar(rel, base_path, out_path):
    h, h2 = simular(rel)
    delta = (h2 - h).astype(np.float32)
    N = sz.N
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
        d = ((delta[j0][:, i0] * (1 - fx) + delta[j0][:, i0 + 1] * fx) * (1 - fy)
             + (delta[j0 + 1][:, i0] * (1 - fx) + delta[j0 + 1][:, i0 + 1] * fx) * fy)
        outb[y0:y1] = np.clip(base[y0:y1].astype(np.int32) + np.round(d * 64).astype(np.int32), 0, 65535)
    outb.astype("<u2").tofile(out_path)
    log(f"base nova: {out_path}")


if __name__ == "__main__":
    if len(sys.argv) >= 3 and sys.argv[1] == "simular":
        simular(sys.argv[2])
    elif len(sys.argv) >= 5 and sys.argv[1] == "aplicar":
        aplicar(sys.argv[2], sys.argv[3], sys.argv[4])
    else:
        print(__doc__ or "uso: simular <relevo.raw> | aplicar <relevo.raw> <base.raw> <base_nova.raw>")
