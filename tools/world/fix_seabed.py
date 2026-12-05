# fix_seabed.py — fundo do mar em declive natural em volta da ilha esculpida (Arraxis / Umbra Eternum).
#
# Lê o relevo atual do landscape (export_heightmap do MCP, já com a escultura) e a base gerada, acha a ilha e
# troca o mar por um fundo que desce da costa (faixa rasa + queda irregular até DEEP_M abaixo do mar) e faz a
# costa descer até a água numa faixa de COAST_M (trechos de praia e de encosta íngreme). O resto da ilha não muda.
#
# A saída é uma DIFERENÇA (32768 = sem mudança, 64 unidades = 1 m com escala Z 200) para importar numa Edit
# Layer própria ("Mar"), que soma por cima da base e da escultura e pode ser escondida/apagada.
#
#   py tools/world/fix_seabed.py <relevo_atual.raw> <base.raw> <saida_diferenca.raw> [--sea -191.73]
#
# "Ilha" = tudo que não é mar: mar = fundo antigo da base que ninguém mexeu, ligado à borda do mapa, mais a água
# (abaixo do nível do mar) ligada a ele.
import math
import sys
import time
from collections import deque

import numpy as np
from PIL import Image

T0 = time.time()


def log(m):
    print(f"[seabed {time.time() - T0:5.1f}s] {m}", flush=True)


args = [a for a in sys.argv[1:] if not a.startswith("--")]
CUR, BASE, OUT = args[:3]
SEA = float(sys.argv[sys.argv.index("--sea") + 1]) if "--sea" in sys.argv else -191.73
N = 8129
U = 64.0  # unidades por metro (escala Z 200)
SHELF_M, SHELF_DEPTH = 60.0, 8.0     # faixa rasa junto à costa
DROP_M, DEEP_M = 700.0, 250.0        # queda até DEEP_M abaixo do mar em ~DROP_M
S = 4                                # grade de trabalho (m)


def load(p):
    return (np.fromfile(p, "<u2").reshape(N, N).astype(np.float32) - 32768) / U


h = load(CUR)
a = load(BASE)
hs, as_ = h[::S, ::S], a[::S, ::S]
H, W = hs.shape
log(f"grade {H}² ({S} m); mar em {SEA} m")

# 1) Mar: fundo antigo intocado ligado à borda + água ligada a ele.
old = (as_ < 0) & (np.abs(hs - as_) < 0.5)
wet = hs < SEA
# Fundo antigo que você só rebaixou (o fosso, inclusive as paredes dele acima da água) também é mar.
passable = (old | wet | ((as_ < 0) & (hs <= as_ + 0.5))).tolist()
olds = old.tolist()
seen = np.zeros((H, W), bool)
sl = seen.tolist()
q = deque()
for i in range(H):
    for j in (0, W - 1):
        if olds[i][j] and not sl[i][j]:
            sl[i][j] = True
            q.append((i, j))
for j in range(W):
    for i in (0, H - 1):
        if olds[i][j] and not sl[i][j]:
            sl[i][j] = True
            q.append((i, j))
while q:
    i, j = q.popleft()
    for x, y in ((i + 1, j), (i - 1, j), (i, j + 1), (i, j - 1)):
        if 0 <= x < H and 0 <= y < W and passable[x][y] and not sl[x][y]:
            sl[x][y] = True
            q.append((x, y))
ocean = np.array(sl, bool)
island = ~ocean
log(f"ilha {island.mean() * 100:.1f}% do landscape, mar {ocean.mean() * 100:.1f}%")

def dilate_dist(seed, reach):
    """Distância (m) até 'seed' por dilatação alternando vizinhança 4/8 (≈ octógono)."""
    dd = np.where(seed, 0.0, np.inf).astype(np.float32)
    fr = seed.copy()
    for k in range(1, reach):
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
        dd[f & ~fr] = k * S * 0.92
        fr = f
    dd[np.isinf(dd)] = reach * S
    return dd


# 2) Distância até a ilha (dilatação alternando vizinhança 4/8 ≈ octógono), em metros.
dist = np.where(island, 0.0, np.inf).astype(np.float32)
front = island.copy()
reach = int((SHELF_M + DROP_M) * 1.6 / S) + 2
for k in range(1, reach):
    f = front.copy()
    f[1:, :] |= front[:-1, :]
    f[:-1, :] |= front[1:, :]
    f[:, 1:] |= front[:, :-1]
    f[:, :-1] |= front[:, 1:]
    if k % 2 == 0:
        f[1:, 1:] |= front[:-1, :-1]
        f[:-1, :-1] |= front[1:, 1:]
        f[1:, :-1] |= front[:-1, 1:]
        f[:-1, 1:] |= front[1:, :-1]
    new = f & ~front
    dist[new] = k * S * 0.92  # correção média do octógono
    front = f
dist[np.isinf(dist)] = reach * S


def gblur(x, sigma):
    """Blur gaussiano por FFT (bordas espelhadas não importam aqui: longe da ilha é tudo fundo)."""
    n0, n1 = x.shape
    fy = np.fft.fftfreq(n0)[:, None]
    fx = np.fft.rfftfreq(n1)[None, :]
    k = np.exp(-2 * (math.pi * sigma) ** 2 * (fx * fx + fy * fy))
    return np.fft.irfft2(np.fft.rfft2(x) * k, s=x.shape).astype(np.float32)


def smooth(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0, 1)
    return t * t * (3 - 2 * t)


rng = np.random.default_rng(7)
noise = gblur(rng.standard_normal((H, W)).astype(np.float32), 300 / S)
noise /= max(float(noise.std()), 1e-6)
noise2 = gblur(rng.standard_normal((H, W)).astype(np.float32), 90 / S)
noise2 /= max(float(noise2.std()), 1e-6)
d = gblur(dist, 3) + noise * 90 * smooth(0, 200, dist)  # contorno do declive irregular, costa fiel
drop_len = DROP_M * (1 + 0.35 * noise)
depth = (1.0 + (SHELF_DEPTH - 1.0) * smooth(0, SHELF_M, d)
         + (DEEP_M - SHELF_DEPTH) * smooth(SHELF_M * 0.6, SHELF_M + drop_len, d) ** 1.3
         + 6 * noise2 * smooth(SHELF_M, SHELF_M + 300, d))
target = np.maximum(SEA - depth, -511.0)
delta_s = np.where(ocean, target - hs, 0.0).astype(np.float32)

# 2b) Costa descendo até a água: na faixa de COAST_M da costa, o terreno acima de um perfil de encosta é
# rebaixado até ele. O perfil alterna praia (~30% da costa), encosta e falésia (~20%) ao longo da costa.
COAST_M = 400.0
din = dilate_dist(ocean, int(COAST_M * 1.3 / S) + 2)
cn = gblur(rng.standard_normal((H, W)).astype(np.float32), 450 / S)
cn = (cn - cn.mean()) / max(float(cn.std()), 1e-6)
din = gblur(din, 12 / S) + noise * 25 * smooth(0, 60, din)  # sem estrias da dilatação; contorno irregular
beach = smooth(0.35, 0.75, cn)          # ~30% da costa: praia
cliff = smooth(-0.55, -0.95, cn)        # ~20%: falésia
steep = 0.12 * beach + 2.2 * cliff + 0.6 * (1 - beach - cliff)  # m de subida por m de distância
prof = SEA + 1.5 + steep * np.maximum(din, 0) + 6 * noise2 * smooth(0, 80, din)
fade = smooth(COAST_M, COAST_M * 0.6, din)
cut = np.maximum(hs - prof, 0) * fade
delta_s = np.where(island, -cut, delta_s).astype(np.float32)
log(f"costa: rebaixo médio {float(cut[island & (din < COAST_M)].mean()):.0f} m na faixa de {COAST_M:.0f} m; "
    f"praia em {float((beach > 0.5)[island & (din < 40)].mean() * 100):.0f}% da costa")
log(f"maior descida {float(-delta_s.min()):.0f} m, maior subida {float(delta_s.max()):.0f} m")

# 3) Resolução cheia: bilinear da diferença; ilha (máscara nearest) sempre 0.
out = np.full((N, N), 32768, np.uint16)
for y0 in range(0, N, 256):
    y1 = min(N, y0 + 256)
    yy = np.arange(y0, y1, dtype=np.float32) / S
    xx = np.arange(N, dtype=np.float32) / S
    j0 = np.clip(np.floor(yy).astype(np.int32), 0, H - 2)
    i0 = np.clip(np.floor(xx).astype(np.int32), 0, W - 2)
    fy = (yy - j0)[:, None]
    fx = (xx - i0)[None, :]
    dd = ((delta_s[j0][:, i0] * (1 - fx) + delta_s[j0][:, i0 + 1] * fx) * (1 - fy)
          + (delta_s[j0 + 1][:, i0] * (1 - fx) + delta_s[j0 + 1][:, i0 + 1] * fx) * fy)
    isl = island[np.clip(np.round(yy).astype(np.int32), 0, H - 1)][:, np.clip(np.round(xx).astype(np.int32), 0, W - 1)]
    # nunca deixar o mar acima do nível da água
    hh = h[y0:y1]
    dd = np.where(~isl, np.minimum(dd, SEA - 0.5 - hh), np.minimum(dd, 0.0))
    out[y0:y1] = np.clip(32768 + np.round(dd * U), 0, 65535).astype(np.uint16)
out.astype("<u2").tofile(OUT)
log(f"-> {OUT}")

# preview
fin = hs + delta_s
gy, gx = np.gradient(fin, float(S))
sh = np.clip((gx * 0.5 + gy * 0.6 + 0.62) / np.sqrt(gx * gx + gy * gy + 1), 0, 1)
rel = fin - SEA
col = np.where((rel < 0)[..., None],
               np.array([20, 50, 90]) * (0.4 + 0.6 * np.clip(1 + rel / DEEP_M, 0, 1))[..., None],
               (np.array([95, 125, 65]) * (1 - np.clip(rel / 600, 0, 1))[..., None]
                + np.array([205, 195, 175]) * np.clip(rel / 600, 0, 1)[..., None]))
img = np.clip(col * (0.4 + 0.75 * sh[..., None]), 0, 255).astype(np.uint8)
Image.fromarray(img).resize((1024, 1024), Image.LANCZOS).save(OUT.rsplit(".", 1)[0] + "_preview.png")
log("fim")
