# refit_rivers.py — retraça os rios no relevo ATUAL (depois de bancadas ou escultura) e soma o leito na base.
#
#   py tools/world/refit_rivers.py <relevo_atual.raw> <base_atual.raw> <base_nova.raw>
#
# Usa tracar_rios do sculpt_zones (nascentes de zones.json -> rios): escava o leito onde o chão subiu e
# recalcula a superfície da água (sempre descendo) e as cachoeiras. Reescreve out/zonas/rios.json; depois rode
# tools/ue/world_rivers.py no editor. A diferença vai só para a base (a Escultura do usuário fica intacta).
import json
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
_argv = sys.argv[:]
sys.argv = sys.argv[:1]
import sculpt_zones as sz  # noqa: E402
sys.argv = _argv
from mountain_benches import N  # noqa: E402


def main(rel_path, base_path, out_path):
    h0 = sz.load_rel4(rel_path)
    h = h0.copy()
    shp = h.shape
    protect = np.zeros(shp, np.float32)
    for ev in sz.Z.get("evitar", []):
        if "protege_rx_m" in ev:
            c = sz.p4(ev["p"])
            yy, xx = np.mgrid[0:shp[0], 0:shp[1]].astype(np.float32)
            e = np.hypot((xx - c[0]) * sz.G4 / ev["protege_rx_m"], (yy - c[1]) * sz.G4 / ev["protege_ry_m"])
            protect = np.maximum(protect, sz.ss(1.15, 1.0, e))
    rios, _ = sz.tracar_rios(h, sz.Z["rios"], protect)
    with open(os.path.join(sz.OUT, "rios.json"), "w", encoding="utf-8") as f:
        json.dump(rios, f, ensure_ascii=False, indent=1)
    h = h * (1 - protect) + h0 * protect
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
    print(f"leito: descida máx {float(-delta.min()):.1f} m -> {out_path}")


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2], sys.argv[3])
