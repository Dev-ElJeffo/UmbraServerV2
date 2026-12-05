# dressing.py — vegetação e marcos do mundo de Arraxis (posições calculadas fora do UE).
#
# Lê o relevo exportado (mundo_atual.raw), as zonas (zones.json), as estradas (caminhos.json), os spots e os
# pontos da lore (guias.json) e escreve em D:/UmbraArt/terrain/world/out/dressing/:
#   foliage.json   {tipo: [[x_cm, y_cm, z_cm, yaw, escala], ...]} — instâncias de foliage (tools/ue/world_dressing.py)
#   marcos.json    [{rotulo, mesh, pos_cm, yaw, escala}] — ruínas, portais, farol, ossadas, obeliscos (atores)
#   preview.png    onde ficou cada coisa
#
# Regras: nada na água, nas estradas (12 m), nas cidades (200 m), nos spots (40 m) e no lago; árvores só em
# inclinação baixa; rochedos nas encostas. A quantidade por zona é fixa (orçamento), para a GPU integrada.
#
#   py tools/world/dressing.py
import json
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.argv = sys.argv[:1]
import sculpt_zones as sz  # noqa: E402

OUT = "D:/UmbraArt/terrain/world/out/dressing"
REL = "D:/UmbraServerV2/UmbraEternumUE/Saved/Heightmaps/mundo_atual.raw"
ZOUT = "D:/UmbraArt/terrain/world/out/zonas"
G4 = 4.0
SEA = sz.SEA
rng = np.random.default_rng(2026)

# tipo -> (mesh, escala min/max, alinhar ao chão)
TIPOS = {
    "Faia_Floresta": ("/Game/EuropeanBeech/Geometry/PivotPainter/SM_EuropeanBeech_Forest_01_PP", 0.40, 0.55),
    "Faia_Floresta2": ("/Game/EuropeanBeech/Geometry/PivotPainter/SM_EuropeanBeech_Forest_03_PP", 0.40, 0.55),
    "Faia_Campo": ("/Game/EuropeanBeech/Geometry/PivotPainter/SM_EuropeanBeech_Field_01_PP", 0.60, 0.90),
    "Abeto": ("/Game/PN_interactiveSpruceForest/Meshes/full/low/spruce_full_01_low", 1.2, 2.0),
    "Abeto2": ("/Game/PN_interactiveSpruceForest/Meshes/full/low/spruce_full_02_low", 1.2, 2.0),
    "Arvore_Morta": ("/Game/Valley_Gul/Meshes/SM_Lord_Tree_Old_1", 1.5, 2.5),
    "Arvore_Morta2": ("/Game/Valley_Gul/Meshes/SM_Lord_Tree_Old_2", 1.5, 2.5),
    "Arbusto": ("/Game/Light_Foliage/Meshes/SM_Bush_01", 0.9, 1.6),
    "Arbusto2": ("/Game/Light_Foliage/Meshes/SM_Bush_03", 0.9, 1.6),
    "Rochedo": ("/Game/Megascans/3D_Assets/MainPalette/Nordic_Boulder_vi2gecbmw/S_Nordic_Boulder_vi2gecbmw_high_Var1", 0.5, 1.6),
}

# orçamento por zona: {tipo: quantidade}; "onde": regra de lugar
ORC = {
    "Z04": {"Faia_Floresta": 800, "Faia_Floresta2": 700, "Arbusto": 500, "Rochedo": 40},
    "Z01": {"Faia_Campo": 120, "Faia_Floresta": 80, "Arbusto": 150, "Rochedo": 50},
    "Z02": {"Faia_Campo": 180, "Faia_Floresta": 80, "Arbusto": 200, "Rochedo": 60},
    "Z03": {"Faia_Campo": 100, "Abeto": 60, "Arbusto": 120, "Rochedo": 60},
    "Z07": {"Arvore_Morta": 90, "Arvore_Morta2": 90, "Faia_Campo": 60, "Arbusto2": 200, "Rochedo": 30},
    "Z05": {"Arvore_Morta2": 70, "Faia_Campo": 60, "Arbusto2": 120, "Rochedo": 80},
    "Z09": {"Abeto": 300, "Abeto2": 300, "Rochedo": 120},
    "Z11": {"Abeto": 220, "Abeto2": 200, "Arbusto": 100, "Rochedo": 120},
    "Z10": {"Arvore_Morta": 90, "Arvore_Morta2": 60, "Rochedo": 60},
    "Z08": {"Arvore_Morta": 90, "Arvore_Morta2": 70, "Rochedo": 80},
    "Z12": {"Arvore_Morta": 40, "Rochedo": 40},
    "Z06": {"Rochedo": 120},
    "Z14": {"Arbusto2": 120, "Rochedo": 60},
    "Z13": {"Arvore_Morta": 40, "Arvore_Morta2": 30, "Rochedo": 40},
}
ARVORES = {"Faia_Floresta", "Faia_Floresta2", "Faia_Campo", "Abeto", "Abeto2", "Arvore_Morta", "Arvore_Morta2"}


def main():
    os.makedirs(OUT, exist_ok=True)
    h = sz.load_rel4(REL)
    H, W = h.shape
    gy, gx = np.gradient(sz.gblur(h, 1.0), G4)
    sl = np.hypot(gx, gy)
    zi8 = sz.zone_index((1017, 1017))
    zi = np.repeat(np.repeat(zi8, 2, 0), 2, 1)
    zi = np.pad(zi, ((0, max(H - zi.shape[0], 0)), (0, max(W - zi.shape[1], 0))), mode="edge")[:H, :W]
    zid = {z["id"]: k for k, z in enumerate(sz.Z["zones"])}

    # exclusões
    road = Image.new("L", (W, H), 0)
    dr = ImageDraw.Draw(road)
    for c in json.load(open(os.path.join(ZOUT, "caminhos.json"), encoding="utf-8")):
        dr.line([((q[0] / 100 + 4064) / G4, (q[1] / 100 + 4064) / G4) for q in c["pts_cm"]], fill=255,
                width=int(round((c["largura_m"] + 24) / G4)))
    rj = os.path.join(ZOUT, "rios.json")
    if os.path.isfile(rj):  # nada dentro do rio nem na margem imediata
        for r in json.load(open(rj, encoding="utf-8")):
            pts_ = [((q[0] / 100 + 4064) / G4, (q[1] / 100 + 4064) / G4) for q in r["pontos_cm"]]
            dr.line(pts_, fill=255, width=int(round((max(r["largura_cm"]) / 100 + 16) / G4)))
    bj0 = os.path.join(ZOUT, "bancadas.json")
    if os.path.isfile(bj0):  # nada de árvore em cima das rampas das bancadas
        for r in json.load(open(bj0, encoding="utf-8"))["rampas"]:
            dr.line([((q[0] / 100 + 4064) / G4, (q[1] / 100 + 4064) / G4) for q in r["pts_cm"]], fill=255,
                    width=int(round(30 / G4)))
    bloq = np.asarray(road) > 0
    G = json.load(open("D:/UmbraArt/terrain/world/out/guias.json", encoding="utf-8"))
    spots = json.load(open(os.path.join(ZOUT, "spots.json"), encoding="utf-8"))
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)

    def furo(cx, cy, r_m):
        x0, x1 = max(int(cx - r_m / G4) - 1, 0), min(int(cx + r_m / G4) + 2, W)
        y0, y1 = max(int(cy - r_m / G4) - 1, 0), min(int(cy + r_m / G4) + 2, H)
        bloq[y0:y1, x0:x1] |= np.hypot(xx[y0:y1, x0:x1] - cx, yy[y0:y1, x0:x1] - cy) * G4 < r_m

    to4 = lambda p: ((p[0] / 100 + 4064) / G4, (p[1] / 100 + 4064) / G4)  # noqa: E731
    for c in G["cidades"]:
        furo(*to4(c["pos_cm"]), 200)
    for c in G["pontos"]:
        furo(*to4(c["pos_cm"]), 60)
    for s in spots:
        furo(*to4(s["pos_cm"]), 40)
    for ev in sz.Z.get("evitar", []):
        furo(ev["p"][0] * 2, ev["p"][1] * 2, ev.get("r_m", 300))
    seco = h > 1.5

    # bosques: ruído em manchas (árvores juntas, clareiras entre elas)
    bosque = sz.gblur(rng.standard_normal((H, W)).astype(np.float32), 30)
    bosque = (bosque - bosque.mean()) / max(float(bosque.std()), 1e-6)

    foliage = {t: [] for t in TIPOS}

    def z_cm(i, j):
        return round((float(h[i, j]) + SEA) * 100 - 30)

    for zk, orc in ORC.items():
        k = zid[zk]
        inz = (zi == k) & seco & ~bloq
        for tipo, n in orc.items():
            if tipo in ARVORES:
                ok = inz & (sl < 0.45)
                peso = np.clip(bosque + (1.2 if tipo.startswith("Faia_Floresta") else 0.3), 0, None) ** 2
            elif tipo == "Rochedo":
                ok = inz & (sl > 0.25) & (sl < 0.9)
                peso = np.ones((H, W), np.float32)
            else:  # arbustos: borda dos bosques
                ok = inz & (sl < 0.5)
                peso = np.exp(-np.abs(bosque - 0.3) * 2)
            if zk == "Z09" and tipo.startswith("Abeto"):
                ok &= (h < 330) & (h > 60)  # abaixo da neve
            ii, jj = np.where(ok[::2, ::2])
            if ii.size == 0:
                continue
            ii, jj = ii * 2, jj * 2
            w = peso[ii, jj].astype(np.float64) + 1e-6
            take = rng.choice(ii.size, size=min(n, ii.size), replace=False, p=w / w.sum())
            lo, hi = TIPOS[tipo][1], TIPOS[tipo][2]
            for t_ in take:
                i, j = int(ii[t_]), int(jj[t_])
                jx, jy = rng.uniform(-1.5, 1.5, 2)
                foliage[tipo].append([round(((j + jx) * G4 - 4064) * 100), round(((i + jy) * G4 - 4064) * 100),
                                      z_cm(i, j), round(float(rng.uniform(0, 360)), 1), round(float(rng.uniform(lo, hi)), 2)])

    # marcos
    marcos = []
    MESH = {
        "coluna": ("/Game/Valley_Gul/Meshes/SM_Column_Circle", 2.0),
        "fogueira": ("/Game/Valley_Gul/Meshes/SM_Fireplace_1", 1.5),
        "obelisco": ("/Game/Necropolis/Placeables/Details/SM_obelisk", 1.5),
        "rocha": ("/Game/Valley_Gul/Meshes/SM_Rock_1", 0.7),
        "portal": ("/Game/Necropolis/Placeables/Arches_Doors/SM_gate_arch", 2.5),
        "arco": ("/Game/Valley_Gul/Meshes/SM_Broken_Arch", 2.0),
        "coluna_quebrada": ("/Game/Valley_Gul/Meshes/SM_Broken_Column", 2.0),
        "torre": ("/Game/Valley_Gul/Meshes/SM_Wall_Castle_Tower", 3.0),
        "muro": ("/Game/Valley_Gul/Meshes/SM_Broken_Wall_Big", 2.0),
        "muralha": ("/Game/Valley_Gul/Meshes/SM_Wall_Castle_Broke", 2.0),
        "torre_ruina": ("/Game/Valley_Gul/Meshes/SM_Wall_Castle_Tower_Destroy", 2.0),
        "estatua": ("/Game/Valley_Gul/Meshes/SM_Statue", 2.5),
        "ossos": ("/Game/Valley_Gul/Meshes/SM_Bones_Skulls_Pile", 2.0),
        "esqueleto": ("/Game/Valley_Gul/Meshes/SM_Skeleton_Full", 1.5),
        "gargula": ("/Game/Necropolis/Placeables/Details/SM_statue_gargoyle_winged", 2.5),
    }

    def add(rot, tipo, cx4, cy4, yaw=None, esc=None):
        i, j = int(np.clip(cy4, 0, H - 1)), int(np.clip(cx4, 0, W - 1))
        if h[i, j] < 0.5:
            return
        m, e = MESH[tipo]
        marcos.append({"rotulo": rot, "mesh": m, "pos_cm": [round((cx4 * G4 - 4064) * 100), round((cy4 * G4 - 4064) * 100), z_cm(i, j)],
                       "yaw": round(float(rng.uniform(0, 360)) if yaw is None else yaw, 1), "escala": esc or e})

    def ring(rot, tipo, c4, r_m, n, ang0=0.0):
        for a in range(n):
            ang = ang0 + 2 * math.pi * a / n
            add(f"{rot}_{a + 1}", tipo, c4[0] + math.cos(ang) * r_m / G4, c4[1] + math.sin(ang) * r_m / G4,
                yaw=math.degrees(ang) + 90)

    for s in spots:
        c4 = to4(s["pos_cm"])
        if s["tipo"] == "arena":
            ring(f"Arena_{s['id']}", "coluna", c4, 50, 6)
        elif s["tipo"] == "clareira":
            add(f"Acampamento_{s['id']}", "fogueira", *c4)
        elif s["tipo"] == "mirante":
            add(f"Mirante_{s['id']}", "obelisco", *c4)
        elif s["tipo"] == "depressao":
            add(f"Pedra_{s['id']}", "rocha", *c4)
    pts = {c["nome"].split(" ")[0]: to4(c["pos_cm"]) for c in G["cidades"] + G["pontos"]}
    vale = to4(next(c["pos_cm"] for c in G["pontos"] if c["nome"].startswith("Vale dos Portais")))
    for k_, dx in enumerate((-12, 0, 12)):
        add(f"Portal_Vale_{k_ + 1}", "portal", vale[0] + dx, vale[1] - 8, yaw=0)
    ring("Colunas_Vale", "coluna_quebrada", vale, 70, 5, 0.4)
    oss = to4(next(c["pos_cm"] for c in G["pontos"] if c["nome"].startswith("Ossuário")))
    for k_ in range(6):
        add(f"Ossos_Ossuario_{k_ + 1}", "ossos", oss[0] + rng.uniform(-15, 15), oss[1] + rng.uniform(-15, 15))
    for k_ in range(2):
        add(f"Esqueleto_Ossuario_{k_ + 1}", "esqueleto", oss[0] + rng.uniform(-10, 10), oss[1] + rng.uniform(-10, 10))
    av = to4(next(c["pos_cm"] for c in G["cidades"] if c["nome"].startswith("Ruínas de Avaris")))
    for k_, (tipo, r_m, ang) in enumerate([("muralha", 90, 0.3), ("muralha", 110, 2.4), ("torre_ruina", 80, 1.3),
                                            ("torre_ruina", 120, 4.0), ("muro", 60, 3.2), ("muro", 70, 5.0),
                                            ("muro", 100, 5.7), ("estatua", 30, 0.0), ("estatua", 30, 3.14)]):
        add(f"Ruina_Avaris_{k_ + 1}", tipo, av[0] + math.cos(ang) * r_m / G4, av[1] + math.sin(ang) * r_m / G4)
    # farol: ponto alto da Costa de Khar-Duum junto ao mar (Z14)
    k14 = zid["Z14"]
    cand = (zi == k14) & (h > 8) & (h < 45) & ~bloq
    dc = sz.dilate_dist(h < 0.5, 40)
    cand &= dc < 80
    ii, jj = np.where(cand)
    if ii.size:
        b = int(np.argmax(h[ii, jj]))
        add("Farol_Costa", "torre", float(jj[b]), float(ii[b]))
        add("Farol_Muro_1", "muro", float(jj[b]) + 8, float(ii[b]) + 3)
        add("Farol_Muro_2", "muro", float(jj[b]) - 7, float(ii[b]) + 5)
    # bancadas: acampamento/mirante nos patamares grandes e entradas de caverna no pé dos paredões
    bj = os.path.join(ZOUT, "bancadas.json")
    if os.path.isfile(bj):
        BAN = json.load(open(bj, encoding="utf-8"))
        MESH["caverna"] = ("/Game/Necropolis/Placeables/Arches_Doors/SM_gate_stone", 2.0)
        for k_, p in enumerate(sorted(BAN["patamares"], key=lambda q: -q["ha"])[:20]):
            add(f"Patamar_{k_ + 1}", "fogueira" if k_ % 2 == 0 else "obelisco", *to4(p["pos_cm"]))
        for k_, c in enumerate(BAN["cavernas"]):
            add(f"Caverna_{k_ + 1}", "caverna", *to4(c["pos_cm"]), yaw=c["yaw"])
    # Rubicina: obeliscos e gárgulas na borda da cratera
    rub = (878 * 2.0, 758 * 2.0)
    ring("Obelisco_Rubicina", "obelisco", rub, 105, 4)
    ring("Gargula_Rubicina", "gargula", rub, 105, 4, math.pi / 4)

    with open(os.path.join(OUT, "foliage.json"), "w", encoding="utf-8") as f:
        json.dump({"tipos": {k: {"mesh": v[0]} for k, v in TIPOS.items()}, "instancias": foliage}, f)
    with open(os.path.join(OUT, "marcos.json"), "w", encoding="utf-8") as f:
        json.dump(marcos, f, ensure_ascii=False, indent=1)
    tot = sum(len(v) for v in foliage.values())
    print(f"foliage: {tot} instâncias  " + ", ".join(f"{k} {len(v)}" for k, v in foliage.items()))
    print(f"marcos: {len(marcos)}")

    # preview
    hh = h[::2, ::2]
    g2y, g2x = np.gradient(hh, 8.0)
    shd = np.clip((g2x * 0.5 + g2y * 0.6 + 0.62) / np.sqrt(g2x ** 2 + g2y ** 2 + 1), 0, 1)
    img = np.stack([110 + 60 * shd, 120 + 60 * shd, 100 + 50 * shd], -1)
    img[hh <= 0.5] = (25, 45, 80)
    im = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(im)
    cor = {"Faia_Floresta": (20, 90, 20), "Faia_Floresta2": (20, 90, 20), "Faia_Campo": (60, 140, 40),
           "Abeto": (10, 60, 50), "Abeto2": (10, 60, 50), "Arvore_Morta": (90, 60, 40), "Arvore_Morta2": (90, 60, 40),
           "Arbusto": (120, 170, 60), "Arbusto2": (120, 170, 60), "Rochedo": (150, 150, 150)}
    for t, lst in foliage.items():
        for x, y, *_ in lst:
            px, py = (x / 100 + 4064) / 8, (y / 100 + 4064) / 8
            d.point((px, py), fill=cor[t])
    for m in marcos:
        px, py = (m["pos_cm"][0] / 100 + 4064) / 8, (m["pos_cm"][1] / 100 + 4064) / 8
        d.rectangle([px - 2, py - 2, px + 2, py + 2], fill=(255, 220, 0))
    im.save(os.path.join(OUT, "preview.png"))


if __name__ == "__main__":
    main()
