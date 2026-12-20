# make_cc_icons.py — ícones dos efeitos de combate (T_CC_*), desenhados por código.
#
# Uso: python tools/textures/make_cc_icons.py <pasta de saída> [nomes, ex.: Stun Dot]
# Gera T_CC_<Nome>.png (256x256, fundo transparente). Cor e símbolo próprios por efeito.
# O símbolo tem contorno escuro grosso porque no jogo o ícone aparece com 16 a 32 px.
# Importar no UE: tools/ue/import_cc_icons.py
import math
import os
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFilter

S = 1024          # tela de desenho (reduzida para OUT no fim)
OUT = 256
C = S // 2


def curve(pts, closed=False, n=24):
    """Catmull-Rom pelos pontos."""
    p = list(pts)
    p = [p[-1]] + p + [p[0], p[1]] if closed else [p[0]] + p + [p[-1]]
    out = []
    for i in range(1, len(p) - 2):
        a, b, c, d = p[i - 1], p[i], p[i + 1], p[i + 2]
        for k in range(n):
            t = k / n
            out.append(tuple(.5 * (2 * b[j] + (c[j] - a[j]) * t + (2 * a[j] - 5 * b[j] + 4 * c[j] - d[j]) * t * t
                                   + (3 * b[j] - a[j] - 3 * c[j] + d[j]) * t ** 3) for j in (0, 1)))
    if not closed:
        out.append(p[-2])
    return out


def mask():
    m = Image.new("L", (S, S), 0)
    return m, ImageDraw.Draw(m)


def brush(d, pts, w0, w1=None, fill=255):
    """Traço redondo com a largura indo de w0 a w1."""
    w1 = w0 if w1 is None else w1
    dense = []
    for a, b in zip(pts, pts[1:]):
        k = max(1, int(math.dist(a, b) / 3))
        dense += [(a[0] + (b[0] - a[0]) * i / k, a[1] + (b[1] - a[1]) * i / k) for i in range(k)]
    dense.append(pts[-1])
    for i, (x, y) in enumerate(dense):
        r = (w0 + (w1 - w0) * i / max(1, len(dense) - 1)) / 2
        d.ellipse((x - r, y - r, x + r, y + r), fill=fill)


def star(cx, cy, r, rot=-90, inner=.46):
    return [(cx + math.cos(math.radians(rot + i * 36)) * (r if i % 2 == 0 else r * inner),
             cy + math.sin(math.radians(rot + i * 36)) * (r if i % 2 == 0 else r * inner)) for i in range(10)]


def grow(m, px):
    """Engorda a máscara (contorno)."""
    return m.filter(ImageFilter.GaussianBlur(px * .6)).point(lambda v: min(255, max(0, (v - 24) * 12)))


def vgrad(top, bottom):
    g = Image.linear_gradient("L").resize((S, S))
    return Image.composite(Image.new("RGB", (S, S), bottom), Image.new("RGB", (S, S), top), g)


def medal(light, dark, rim):
    """Disco com brilho central e aro de metal na cor do efeito."""
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.ellipse((12, 12, S - 12, S - 12), fill=(10, 9, 12, 255))
    ring, rd = mask()
    rd.ellipse((34, 34, S - 34, S - 34), fill=255)
    im.paste(vgrad(rim, tuple(int(c * .42) for c in rim)), (0, 0), ring)
    d.ellipse((80, 80, S - 80, S - 80), fill=(10, 9, 12, 255))
    disc, dd = mask()
    dd.ellipse((98, 98, S - 98, S - 98), fill=255)
    glow = Image.radial_gradient("L").resize((S, S))
    im.paste(Image.composite(Image.new("RGB", (S, S), dark), Image.new("RGB", (S, S), light), glow), (0, 0), disc)
    return im


def stamp(im, m, top, bottom, outline=30, ink=(12, 9, 14)):
    """Símbolo com contorno escuro, degradê vertical e luz na borda de cima."""
    im.paste(Image.new("RGB", (S, S), ink), (0, 0), grow(m, outline))
    im.paste(vgrad(top, bottom), (0, 0), m)
    edge = ImageChops.subtract(m, ImageChops.offset(m, 0, 12)).filter(ImageFilter.GaussianBlur(3))
    im.paste(Image.new("RGB", (S, S), (255, 255, 255)), (0, 0), edge.point(lambda v: v * 6 // 10))


def stun():
    """Cabeça nocauteada com estrelas em volta."""
    im = medal((214, 140, 22), (92, 46, 4), (255, 206, 84))
    head, d = mask()
    d.ellipse((C - 152, 424, C + 152, 734), fill=255)
    d.polygon(curve([(250, 872), (300, 770), (420, 728), (C, 735), (604, 728), (724, 770), (774, 872), (640, 922), (C, 934), (384, 922)], True), fill=255)
    stamp(im, head, (255, 246, 222), (206, 160, 88))
    eyes, d = mask()
    for x in (C - 62, C + 62):
        brush(d, [(x - 32, 548), (x + 32, 612)], 24)
        brush(d, [(x + 32, 548), (x - 32, 612)], 24)
    im.paste(Image.new("RGB", (S, S), (84, 44, 8)), (0, 0), eyes)
    stars, d = mask()
    for x, y, r, rot in ((C, 258, 168, -90), (232, 432, 138, -112), (S - 232, 432, 138, -68)):
        d.polygon(star(x, y, r, rot), fill=255)
    stamp(im, stars, (255, 250, 170), (255, 200, 20), 30)
    return im


def silence():
    """Balão de fala riscado."""
    im = medal((142, 52, 190), (48, 10, 78), (214, 140, 255))
    b, d = mask()
    d.rounded_rectangle((214, 262, 810, 650), 150, fill=255)
    d.polygon([(330, 610), (520, 640), (322, 808)], fill=255)
    stamp(im, b, (255, 250, 255), (206, 172, 232))
    bar, d = mask()
    brush(d, [(238, 796), (786, 208)], 92)
    stamp(im, bar, (255, 108, 92), (206, 22, 34), 32)
    return im


def boot(dx=0, dy=0):
    pts = [(392, 196), (604, 196), (600, 420), (618, 520), (720, 578), (806, 640), (812, 728), (392, 728), (384, 560), (398, 420)]
    return [(x + dx, y + dy) for x, y in pts]


def root():
    """Bota presa ao chão por raízes."""
    im = medal((62, 132, 40), (12, 44, 12), (150, 224, 96))
    b, d = mask()
    p = boot(-58, 0)
    d.polygon([p[0], p[1]] + curve(p[1:7], n=16) + [p[7]] + curve(p[7:] + [p[0]], n=16), fill=255)
    stamp(im, b, (252, 244, 222), (190, 164, 120))
    v, d = mask()
    for pts, a, c in (
        ([(172, 806), (262, 690), (330, 560), (452, 498), (582, 470), (640, 388), (606, 330)], 78, 30),
        ([(846, 806), (772, 690), (640, 628), (480, 640), (346, 600), (268, 520), (262, 420), (318, 372)], 78, 28),
        ([(304, 400), (410, 352), (520, 322), (580, 264)], 44, 24),
        ([(150, 812), (330, 770), (C, 812), (700, 768), (874, 812)], 88, 88),
        ([(330, 800), (300, 870), (340, 918)], 64, 20),
        ([(C, 812), (540, 884), (500, 940)], 64, 20),
        ([(700, 800), (734, 862), (700, 910)], 64, 20),
    ):
        brush(d, curve(pts), a, c)
    disc, dd = mask()
    dd.ellipse((98, 98, S - 98, S - 98), fill=255)
    stamp(im, ImageChops.darker(v, disc), (178, 240, 92), (64, 148, 34), 24, (8, 24, 8))
    return im


def slow():
    """Caracol."""
    im = medal((30, 124, 196), (6, 36, 84), (128, 214, 255))
    body, d = mask()
    d.polygon(curve([(158, 762), (236, 716), (420, 690), (600, 690), (672, 600), (694, 470), (752, 410), (836, 424), (866, 500), (842, 590),
                     (806, 700), (722, 776), (560, 790), (300, 792)], True), fill=255)
    brush(d, [(770, 440), (738, 316)], 36, 30)
    brush(d, [(822, 440), (862, 326)], 36, 30)
    for x, y in ((736, 306), (866, 316)):
        d.ellipse((x - 34, y - 34, x + 34, y + 34), fill=255)
    stamp(im, body, (246, 252, 255), (150, 206, 236))
    shell, d = mask()
    d.ellipse((216, 268, 660, 712), fill=255)
    stamp(im, shell, (122, 220, 255), (22, 124, 206), 32)
    sp, d = mask()
    brush(d, [(438 + math.cos(a) * r, 490 + math.sin(a) * r) for a, r in
              ((math.radians(70 + t * 7.2), 178 - t * 1.75) for t in range(0, 98))], 46, 34)
    im.paste(Image.new("RGB", (S, S), (6, 44, 88)), (0, 0), sp)
    return im


def poly(*shapes):
    """Máscara com a união de polígonos."""
    m, d = mask()
    for pts in shapes:
        d.polygon(pts, fill=255)
    return m


def clip_disc(m, r=98):
    disc, d = mask()
    d.ellipse((r, r, S - r, S - r), fill=255)
    return ImageChops.darker(m, disc)


def rotate(pts, deg, cx=C, cy=C):
    a = math.radians(deg)
    return [(cx + (x - cx) * math.cos(a) - (y - cy) * math.sin(a), cy + (x - cx) * math.sin(a) + (y - cy) * math.cos(a)) for x, y in pts]


def arc(cx, cy, r, a0, a1, ry=None):
    ry = r if ry is None else ry
    n = max(8, int(abs(a1 - a0) / 4))
    return [(cx + math.cos(math.radians(a0 + (a1 - a0) * i / n)) * r, cy + math.sin(math.radians(a0 + (a1 - a0) * i / n)) * ry) for i in range(n + 1)]


def arrow(x, y0, y1, w=110, head=250, hh=200):
    """Seta vertical de y0 (base) até y1 (ponta)."""
    s = 1 if y1 < y0 else -1
    return [(x - w / 2, y0), (x - w / 2, y1 + s * hh), (x - head / 2, y1 + s * hh), (x, y1), (x + head / 2, y1 + s * hh), (x + w / 2, y1 + s * hh), (x + w / 2, y0)]


def drop(cx, cy, r):
    """Gota com a ponta para cima (cy = centro da parte redonda)."""
    return [(cx, cy - r * 2.1)] + curve([(cx + r * .42, cy - r * 1.15), (cx + r * .95, cy - r * .3), (cx + r * .92, cy + r * .42), (cx, cy + r), (cx - r * .92, cy + r * .42),
                                         (cx - r * .95, cy - r * .3), (cx - r * .42, cy - r * 1.15)])


def heart(cx, cy, k):
    return curve([(cx, cy - .50 * k), (cx + .42 * k, cy - .86 * k), (cx + .92 * k, cy - .58 * k), (cx + .90 * k, cy - .02 * k), (cx + .48 * k, cy + .50 * k), (cx, cy + .92 * k),
                  (cx - .48 * k, cy + .50 * k), (cx - .90 * k, cy - .02 * k), (cx - .92 * k, cy - .58 * k), (cx - .42 * k, cy - .86 * k)], True)


def cross(cx, cy, r, w):
    return [(cx - w, cy - r), (cx + w, cy - r), (cx + w, cy - w), (cx + r, cy - w), (cx + r, cy + w), (cx + w, cy + w), (cx + w, cy + r), (cx - w, cy + r), (cx - w, cy + w), (cx - r, cy + w),
            (cx - r, cy - w), (cx - w, cy - w)]


def spark(cx, cy, r, k=.2):
    """Brilho de quatro pontas."""
    return [(cx + math.cos(math.radians(i * 45 - 90)) * (r if i % 2 == 0 else r * k * 1.4), cy + math.sin(math.radians(i * 45 - 90)) * (r if i % 2 == 0 else r * k * 1.4)) for i in range(8)]


def shield_pts(cx, cy, k):
    return [(cx, cy - k)] + curve([(cx, cy - k), (cx + .42 * k, cy - .80 * k), (cx + .84 * k, cy - .74 * k)]) + curve(
        [(cx + .84 * k, cy - .74 * k), (cx + .80 * k, cy + .10 * k), (cx + .46 * k, cy + .68 * k), (cx, cy + 1.04 * k), (cx - .46 * k, cy + .68 * k), (cx - .80 * k, cy + .10 * k),
         (cx - .84 * k, cy - .74 * k)]) + curve([(cx - .84 * k, cy - .74 * k), (cx - .42 * k, cy - .80 * k), (cx, cy - k)])


WHITE = ((255, 255, 255), (206, 214, 226))
STEEL = ((248, 252, 255), (150, 166, 188))
GOLD = ((255, 246, 168), (240, 172, 30))
RED = ((255, 122, 98), (204, 22, 34))
BONE = ((255, 250, 232), (204, 186, 150))


def half_dark(im, m, x=C, color=(0, 0, 0), alpha=70):
    """Escurece a metade direita do símbolo (volume)."""
    h, d = mask()
    d.rectangle((x, 0, S, S), fill=alpha)
    im.paste(Image.new("RGB", (S, S), color), (0, 0), ImageChops.darker(m, h))


def slash(im):
    bar, d = mask()
    brush(d, [(238, 796), (786, 208)], 92)
    stamp(im, bar, *RED, 32)


def shield():
    """Escudo."""
    im = medal((60, 108, 190), (14, 30, 78), (150, 190, 255))
    stamp(im, poly(shield_pts(C, 500, 340)), *STEEL)
    m = poly(shield_pts(C, 498, 252))
    im.paste(vgrad((86, 156, 250), (24, 66, 170)), (0, 0), m)
    half_dark(im, m, alpha=60)
    return im


def buff_stat():
    """Setas para cima."""
    im = medal((40, 146, 110), (6, 56, 46), (128, 240, 190))
    stamp(im, poly(arrow(318, 730, 400, 92, 220, 170), arrow(706, 730, 400, 92, 220, 170)), (150, 244, 190), (34, 160, 104), 26)
    stamp(im, poly(arrow(C, 820, 196, 136, 330, 250)), (244, 255, 246), (136, 236, 176))
    return im


def debuff_stat():
    """Setas para baixo."""
    im = medal((166, 66, 40), (66, 14, 12), (255, 150, 112))
    stamp(im, poly(arrow(318, 294, 624, 92, 220, 170), arrow(706, 294, 624, 92, 220, 170)), (255, 150, 96), (190, 56, 28), 26)
    stamp(im, poly(arrow(C, 204, 828, 136, 330, 250)), (255, 240, 226), (255, 150, 112))
    return im


def dot():
    """Gotas de sangue."""
    im = medal((150, 20, 34), (50, 2, 14), (255, 104, 104))
    stamp(im, poly(drop(330, 690, 108), drop(716, 640, 124)), (255, 120, 110), (176, 12, 30), 28)
    stamp(im, poly(drop(500, 560, 176)), (255, 168, 150), (214, 20, 36), 32)
    g, d = mask()
    brush(d, arc(500, 560, 112, 150, 205), 34)
    im.paste(Image.new("RGB", (S, S), (255, 226, 218)), (0, 0), g)
    return im


def hot():
    """Coração com cruzes subindo."""
    im = medal((52, 150, 74), (8, 58, 34), (150, 246, 160))
    stamp(im, poly(heart(452, 590, 290)), (255, 150, 160), (214, 34, 70))
    stamp(im, poly(cross(708, 338, 132, 46), cross(796, 600, 86, 30)), (244, 255, 240), (140, 240, 150), 28)
    return im


def heal():
    """Cruz de cura."""
    im = medal((60, 170, 84), (8, 66, 36), (168, 255, 170))
    stamp(im, poly(cross(C, C, 306, 108)), (255, 255, 255), (170, 246, 180), 34)
    return im


def taunt():
    """Rosto furioso."""
    im = medal((206, 96, 20), (88, 24, 4), (255, 176, 90))
    m, d = mask()
    d.ellipse((212, 224, 812, 824), fill=255)
    stamp(im, m, (255, 130, 84), (206, 34, 26), 32)
    ink, d = mask()
    d.polygon([(262, 392), (478, 486), (466, 546), (268, 460)], fill=255)
    d.polygon([(762, 392), (546, 486), (558, 546), (756, 460)], fill=255)
    d.rounded_rectangle((352, 640, 672, 752), 40, fill=255)
    im.paste(Image.new("RGB", (S, S), (54, 8, 10)), (0, 0), ink)
    t, d = mask()
    for x in (366, 442, 518, 594):
        d.rounded_rectangle((x, 654, x + 64, 738), 12, fill=255)
    for x in (398, 626):
        d.ellipse((x - 36, 528, x + 36, 600), fill=255)
    im.paste(Image.new("RGB", (S, S), (255, 246, 220)), (0, 0), t)
    return im


def stealth():
    """Olho riscado."""
    im = medal((84, 84, 120), (20, 18, 40), (176, 176, 220))
    stamp(im, poly(curve([(168, C), (320, 356), (C, 300), (704, 356), (856, C)]) + curve([(856, C), (704, 668), (C, 724), (320, 668), (168, C)])), (240, 240, 255), (168, 168, 206))
    i, d = mask()
    d.ellipse((C - 136, C - 136, C + 136, C + 136), fill=255)
    im.paste(vgrad((110, 90, 190), (44, 30, 96)), (0, 0), i)
    p, d = mask()
    d.ellipse((C - 62, C - 62, C + 62, C + 62), fill=255)
    im.paste(Image.new("RGB", (S, S), (12, 8, 24)), (0, 0), p)
    slash(im)
    return im


def invulnerable():
    """Escudo dourado com raios."""
    im = medal((214, 160, 40), (96, 54, 6), (255, 230, 130))
    rays, d = mask()
    for a in range(0, 360, 30):
        d.polygon(rotate([(C - 38, C), (C, 112), (C + 38, C)], a), fill=255)
    im.paste(Image.new("RGB", (S, S), (255, 240, 160)), (0, 0), rays.point(lambda v: v * 7 // 10))
    stamp(im, poly(shield_pts(C, 504, 272)), *GOLD, 34)
    m = poly(star(C, 492, 150, -90, .44))
    im.paste(Image.new("RGB", (S, S), (255, 255, 246)), (0, 0), m)
    return im


def _fangs(im, d_top, d_bottom):
    """Boca com presas e uma gota."""
    lips, d = mask()
    d.polygon(curve([(176, 400), (340, 290), (C, 330), (684, 290), (848, 400)]) + curve([(848, 400), (760, 590), (C, 660), (264, 590), (176, 400)]), fill=255)
    stamp(im, lips, (236, 92, 100), (136, 14, 36), 30)
    hole, d = mask()
    d.polygon(curve([(262, 412), (C, 396), (762, 412)]) + curve([(762, 412), (690, 534), (C, 578), (334, 534), (262, 412)]), fill=255)
    im.paste(Image.new("RGB", (S, S), (34, 4, 14)), (0, 0), hole)
    stamp(im, poly([(316, 404), (452, 398), (392, 640)], [(708, 404), (572, 398), (632, 640)]), *BONE, 18)
    stamp(im, poly(drop(C, 766, 96)), d_top, d_bottom, 28)


def lifesteal():
    """Presas com gota de sangue."""
    im = medal((128, 18, 40), (40, 2, 16), (244, 98, 112))
    _fangs(im, (255, 130, 120), (214, 12, 32))
    return im


def manasteal():
    """Presas com gota de mana."""
    im = medal((48, 70, 190), (10, 14, 74), (134, 166, 255))
    _fangs(im, (170, 236, 255), (26, 120, 240))
    return im


def reflect():
    """Golpe que bate no escudo e volta."""
    im = medal((40, 150, 168), (4, 54, 70), (140, 240, 250))
    stamp(im, poly(shield_pts(690, C, 268)), *STEEL)
    m, d = mask()
    path = curve([(190, 320), (330, 380), (500, 470), (430, 590), (330, 640)])
    brush(d, path, 74)
    d.polygon([(372, 530), (176, 704), (430, 752)], fill=255)
    stamp(im, m, (255, 222, 130), (250, 130, 20), 30)
    return im


def damage():
    """Espada."""
    im = medal((176, 44, 34), (66, 6, 10), (255, 136, 112))
    r = lambda pts: rotate(pts, 45)
    blade = poly(r([(C - 62, 640), (C - 62, 236), (C, 130), (C + 62, 236), (C + 62, 640)]))
    stamp(im, blade, *STEEL, 32)
    im.paste(Image.new("RGB", (S, S), (112, 128, 152)), (0, 0), poly(r([(C, 640), (C, 130), (C + 62, 236), (C + 62, 640)])))
    g, d = mask()
    d.polygon(r([(C - 168, 628), (C + 168, 628), (C + 168, 700), (C - 168, 700)]), fill=255)
    d.polygon(r([(C - 38, 690), (C + 38, 690), (C + 38, 850), (C - 38, 850)]), fill=255)
    x, y = r([(C, 872)])[0]
    d.ellipse((x - 58, y - 58, x + 58, y + 58), fill=255)
    stamp(im, g, *GOLD, 28)
    return im


def cleanse():
    """Gota limpa com brilhos."""
    im = medal((70, 180, 214), (8, 76, 112), (190, 248, 255))
    stamp(im, poly(drop(456, 620, 212)), (255, 255, 255), (116, 214, 250), 34)
    stamp(im, poly(spark(734, 356, 188), spark(780, 682, 120), spark(236, 344, 110)), (255, 255, 255), (255, 244, 170), 26)
    return im


def dispel():
    """Bônus do alvo removido: seta para cima riscada."""
    im = medal((150, 70, 150), (52, 10, 62), (240, 160, 240))
    stamp(im, poly(arrow(C, 826, 190, 180, 430, 300)), (236, 255, 240), (120, 226, 166), 32)
    slash(im)
    return im


def knockback():
    """Corpo arremessado pelo impacto."""
    im = medal((196, 122, 40), (78, 36, 6), (255, 206, 130))
    stamp(im, poly(star(296, C, 210, 0, .5)), (255, 250, 190), (255, 176, 30), 28)
    m, d = mask()
    d.ellipse((560, 216, 716, 372), fill=255)
    brush(d, curve([(600, 420), (520, 520), (592, 640)]), 150, 120)
    brush(d, curve([(600, 440), (720, 420), (826, 370)]), 62)
    brush(d, curve([(600, 650), (720, 640), (830, 580)]), 74, 58)
    brush(d, curve([(590, 680), (690, 740), (790, 752)]), 74, 58)
    stamp(im, clip_disc(m), *BONE, 30)
    return im


def summon():
    """Pata sobre círculo mágico."""
    im = medal((110, 60, 176), (32, 10, 74), (196, 150, 255))
    ring, d = mask()
    brush(d, arc(C, C, 340, 0, 360), 24)
    brush(d, [rotate([(C, C - 340)], a)[0] for a in (0, 120, 240, 360)], 18)
    brush(d, [rotate([(C, C - 340)], a)[0] for a in (60, 180, 300, 420)], 18)
    im.paste(Image.new("RGB", (S, S), (206, 150, 255)), (0, 0), ring)
    paw, d = mask()
    d.polygon(curve([(C, 500), (612, 566), (660, 676), (590, 740), (C, 712), (434, 740), (364, 676), (412, 566)], True), fill=255)
    for x, y, rx, ry in ((336, 500, 56, 76), (444, 386, 60, 86), (580, 386, 60, 86), (688, 500, 56, 76)):
        d.ellipse((x - rx, y - ry, x + rx, y + ry), fill=255)
    stamp(im, paw, (255, 250, 255), (214, 180, 250), 32)
    return im


def teleport():
    """Portal em espiral."""
    im = medal((40, 80, 190), (8, 12, 70), (120, 190, 255))
    m, d = mask()
    for k in (0, 120, 240):
        pts = [(C + math.cos(math.radians(k + t * 2.6)) * (40 + t * 2.9), C + math.sin(math.radians(k + t * 2.6)) * (40 + t * 2.9)) for t in range(0, 101, 2)]
        brush(d, pts, 34, 104)
    stamp(im, m, (214, 250, 255), (96, 120, 250), 28)
    c, d = mask()
    d.ellipse((C - 74, C - 74, C + 74, C + 74), fill=255)
    stamp(im, c, (255, 255, 255), (220, 240, 255), 18)
    return im


def execute():
    """Caveira."""
    im = medal((120, 24, 24), (30, 2, 6), (230, 90, 80))
    m, d = mask()
    d.ellipse((222, 176, 802, 700), fill=255)
    d.rounded_rectangle((352, 560, 672, 846), 60, fill=255)
    stamp(im, m, *BONE, 34)
    k, d = mask()
    d.ellipse((300, 396, 478, 580), fill=255)
    d.ellipse((546, 396, 724, 580), fill=255)
    d.polygon([(C, 574), (C - 50, 668), (C + 50, 668)], fill=255)
    for x in (432, C, 592):
        brush(d, [(x, 740), (x, 840)], 22)
    im.paste(Image.new("RGB", (S, S), (28, 6, 10)), (0, 0), k)
    e, d = mask()
    for x in (396, 628):
        d.ellipse((x - 30, 470, x + 30, 530), fill=255)
    im.paste(Image.new("RGB", (S, S), (255, 60, 40)), (0, 0), e)
    return im


def cooldown_reset():
    """Relógio com seta de reinício."""
    im = medal((40, 140, 176), (6, 48, 76), (136, 226, 255))
    m, d = mask()
    brush(d, arc(C, C, 292, -50, 222), 86)
    d.polygon(rotate([(C + 292 - 136, C), (C + 292 + 136, C), (C + 292, C - 196)], -50), fill=255)
    stamp(im, m, (236, 255, 255), (112, 214, 244), 32)
    h, d = mask()
    brush(d, [(C, 372), (C, C)], 54)
    brush(d, [(C, C), (606, 586)], 54)
    stamp(im, h, (255, 244, 170), (255, 190, 50), 22)
    return im


def resource_restore():
    """Frasco de mana."""
    im = medal((56, 90, 200), (10, 20, 84), (150, 190, 255))
    m, d = mask()
    d.ellipse((248, 366, 776, 866), fill=255)
    d.rectangle((424, 236, 600, 460), fill=255)
    d.rounded_rectangle((388, 206, 636, 280), 30, fill=255)
    stamp(im, m, (240, 250, 255), (170, 200, 236), 32)
    liq, d = mask()
    d.ellipse((292, 410, 732, 822), fill=255)
    cut, d = mask()
    d.polygon(curve([(260, 590), (400, 550), (C, 590), (640, 626), (770, 580)]) + [(770, 880), (260, 880)], fill=255)
    im.paste(vgrad((110, 214, 255), (16, 60, 220)), (0, 0), ImageChops.darker(liq, cut))
    stamp(im, poly([(424, 132), (600, 132), (580, 216), (444, 216)]), (214, 160, 100), (126, 78, 40), 24)
    b, d = mask()
    for x, y, r in ((430, 700, 34), (560, 742, 24), (596, 668, 30)):
        d.ellipse((x - r, y - r, x + r, y + r), fill=255)
    im.paste(Image.new("RGB", (S, S), (214, 244, 255)), (0, 0), b)
    return im


ICONS = {"Stun": stun, "Silence": silence, "Root": root, "Slow": slow, "Shield": shield, "BuffStat": buff_stat, "DebuffStat": debuff_stat, "Dot": dot, "Hot": hot, "Heal": heal,
         "Taunt": taunt, "Stealth": stealth, "Invulnerable": invulnerable, "Lifesteal": lifesteal, "Manasteal": manasteal, "Reflect": reflect, "Damage": damage, "Cleanse": cleanse,
         "Dispel": dispel, "Knockback": knockback, "Summon": summon, "Teleport": teleport, "Execute": execute, "CooldownReset": cooldown_reset, "ResourceRestore": resource_restore}


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    for name in sys.argv[2:] or ICONS:
        ICONS[name]().resize((OUT, OUT), Image.LANCZOS).save(os.path.join(out, f"T_CC_{name}.png"))
    print("ok", len(sys.argv[2:] or ICONS))


if __name__ == "__main__":
    main()
