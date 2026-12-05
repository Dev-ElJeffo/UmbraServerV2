# terrain_pintura_inicial.py — PONTO DE PARTIDA da pintura do material editável (M_Umbra_LandscapeEditavel).
#
#   py -I tools/world/terrain_pintura_inicial.py
#
# Gera, em out/pintura_inicial/, um PNG 8129² de 8 bits por camada: os 8 biomas (das zonas, com a transição
# das máscaras de terrain_masks.py), Estrada (estradas principais) e Trilha (secundárias + rampas das bancadas).
# A soma de todas é 255 em todo ponto. A camada Rocha não tem arquivo: começa vazia, só para pintar à mão.
# Importar UMA VEZ (Landscape > Paint > Target Layers > cada camada > Import, heightmap desmarcado); dali em
# diante a pintura é do usuário. Rodar de novo sobrescreveria a pintura feita à mão.
import json
import os
import sys

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
CFG = json.load(open(os.path.join(HERE, "..", "ue", "terrain_biomes.json"), encoding="utf-8"))
A = CFG["auto"]
SRC = A["mascaras_dir"]
OUT = os.path.join(os.path.dirname(SRC), "pintura_inicial")
N = 8129


def up(a, y0, y1):
    """Amostra bilinear de a (k x k) nas linhas y0..y1 da grade N (mesma cobertura do landscape)."""
    k = a.shape[0]
    yy = (np.arange(y0, y1, dtype=np.float32) + 0.5) / N * k - 0.5
    xx = (np.arange(N, dtype=np.float32) + 0.5) / N * k - 0.5
    j0 = np.clip(np.floor(yy).astype(np.int32), 0, k - 2)
    i0 = np.clip(np.floor(xx).astype(np.int32), 0, k - 2)
    fy = np.clip(yy - j0, 0, 1)[:, None]
    fx = np.clip(xx - i0, 0, 1)[None, :]
    return ((a[j0][:, i0] * (1 - fx) + a[j0][:, i0 + 1] * fx) * (1 - fy)
            + (a[j0 + 1][:, i0] * (1 - fx) + a[j0 + 1][:, i0 + 1] * fx) * fy)


def main():
    os.makedirs(OUT, exist_ok=True)
    idx = np.asarray(Image.open(os.path.join(SRC, "T_Umbra_BiomeIdx.png")))
    mix = np.asarray(Image.open(os.path.join(SRC, "T_Umbra_BiomeMix.png")).convert("L"), np.float32) / 255.0
    cam = np.asarray(Image.open(os.path.join(SRC, "T_Umbra_Caminhos.png")).convert("RGB"), np.float32) / 255.0
    a, b = idx[..., 0].astype(np.int32), idx[..., 1].astype(np.int32)
    biomas = A["biomas"]
    wk = [((a == k) * (1 - mix) + (b == k) * mix).astype(np.float32) for k in range(len(biomas))]
    names = biomas + ["Estrada", "Trilha"]
    out = {n: np.zeros((N, N), np.uint8) for n in names}
    for y0 in range(0, N, 512):
        y1 = min(N, y0 + 512)
        road = np.clip((up(cam[..., 0], y0, y1) - 0.3) / 0.4, 0, 1)
        trail = np.clip((up(cam[..., 2], y0, y1) - 0.3) / 0.4, 0, 1) * (1 - road)
        rest = 1 - road - trail
        layers = [up(w, y0, y1) for w in wk]
        tot = np.maximum(sum(layers), 1e-6)
        vals = [l / tot * rest for l in layers] + [road, trail]
        q = [np.floor(v * 255).astype(np.int32) for v in vals]
        # o resto do arredondamento vai para a camada de maior peso: soma exata 255
        s = sum(q)
        big = np.argmax(np.stack(vals), axis=0)
        for i in range(len(q)):
            q[i] = q[i] + np.where(big == i, 255 - s, 0)
        for n, v in zip(names, q):
            out[n][y0:y1] = np.clip(v, 0, 255).astype(np.uint8)
    for n in names:
        Image.fromarray(out[n], "L").save(os.path.join(OUT, f"{n}.png"))
    print(f"[pintura] {len(names)} camadas em {OUT}: {', '.join(names)}")


if __name__ == "__main__":
    main()
