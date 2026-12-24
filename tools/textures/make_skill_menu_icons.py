# make_skill_menu_icons.py — ícones das skills sem arte (renomeadas na migração action + ataques básicos)
# e ícones do micro-menu do HUD, desenhados por código no mesmo traço dos T_CC_* (make_cc_icons.py).
#
# Uso: python tools/textures/make_skill_menu_icons.py <pasta de saída> [nomes]
# Gera <Classe>/T_<Nome>.png (skills, 256x256, quadro escuro) e Menu/T_Menu_<Nome>.png (128x128, transparente).
# Importar no UE: tools/ue/import_skill_menu_icons.py (cria as linhas no DT_Skills_Client e liga o MenuIcons).
import math
import os
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFilter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from make_cc_icons import (C, RED, S, STEEL, arc, boot, brush, curve, mask, rotate,  # noqa: E402
                           shield_pts, spark, stamp, star, vgrad)

OUT_SKILL = 256
OUT_MENU = 128


# ---------------------------------------------------------------- base

def tile(light, dark, rim):
    """Quadro de skill: fundo quase preto, brilho central na cor da classe e aro fino."""
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle((0, 0, S - 1, S - 1), 70, fill=(9, 8, 11, 255))
    ring, rd = mask()
    rd.rounded_rectangle((14, 14, S - 15, S - 15), 62, fill=255)
    rd.rounded_rectangle((44, 44, S - 45, S - 45), 44, fill=0)
    im.paste(vgrad(rim, tuple(int(c * .4) for c in rim)), (0, 0), ring)
    inner, idr = mask()
    idr.rounded_rectangle((52, 52, S - 53, S - 53), 40, fill=255)
    glow = Image.radial_gradient("L").resize((S, S))
    im.paste(Image.composite(Image.new("RGB", (S, S), dark), Image.new("RGB", (S, S), light), glow), (0, 0), inner)
    # Vinheta nos cantos para o símbolo destacar.
    vig = glow.point(lambda v: max(0, v - 150) * 2)
    im.paste(Image.new("RGB", (S, S), (6, 5, 8)), (0, 0), ImageChops.darker(vig, inner))
    return im


def clip_inner(m):
    inner, d = mask()
    d.rounded_rectangle((52, 52, S - 53, S - 53), 40, fill=255)
    return ImageChops.darker(m, inner)


def glyph():
    """Ícone do menu: transparente; o botão já tem o quadrado escuro."""
    return Image.new("RGBA", (S, S), (0, 0, 0, 0))


MENU_INK = ((255, 240, 196), (214, 164, 72))   # dourado do design system
MENU_OUT = 46


# Paletas por classe (claro, escuro, aro).
BARB = ((190, 52, 30), (46, 8, 6), (236, 110, 70))
TEMP = ((214, 170, 70), (60, 40, 8), (255, 220, 120))
DMAGE = ((120, 40, 170), (26, 6, 46), (196, 120, 255))
CLERIC = ((220, 210, 150), (60, 54, 20), (255, 244, 180))
ASSN = ((70, 80, 110), (10, 12, 22), (150, 170, 220))
MONK = ((40, 140, 120), (6, 40, 34), (120, 230, 200))
ALCH = ((70, 160, 50), (12, 44, 10), (160, 236, 110))


# ---------------------------------------------------------------- armas / peças

def sword_mask(cx=C, top=150, bottom=860, w=96, deg=45):
    m, d = mask()
    blade = [(cx, top), (cx + w / 2, top + 110), (cx + w / 2, 640), (cx - w / 2, 640), (cx - w / 2, top + 110)]
    guard = [(cx - 170, 640), (cx + 170, 640), (cx + 170, 700), (cx - 170, 700)]
    grip = [(cx - 34, 700), (cx + 34, 700), (cx + 34, bottom - 60), (cx - 34, bottom - 60)]
    for p in (blade, guard, grip):
        d.polygon(rotate(p, deg), fill=255)
    px, py = rotate([(cx, bottom - 20)], deg)[0]
    d.ellipse((px - 58, py - 58, px + 58, py + 58), fill=255)
    return m


def flask_mask(cx=C, cy=600, r=250, neck=90):
    m, d = mask()
    d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=255)
    d.rectangle((cx - neck, cy - r - 150, cx + neck, cy - r + 60), fill=255)
    d.rounded_rectangle((cx - neck - 36, cy - r - 196, cx + neck + 36, cy - r - 130), 26, fill=255)
    return m


def flask(im, liquid_top, liquid_bottom, cx=C, cy=600, r=250):
    stamp(im, flask_mask(cx, cy, r), (240, 250, 255), (170, 196, 214), 32)
    liq, d = mask()
    d.ellipse((cx - r + 40, cy - r + 40, cx + r - 40, cy + r - 40), fill=255)
    cut, d = mask()
    d.polygon(curve([(cx - r, cy - 30), (cx - r / 2, cy - 70), (cx, cy - 30), (cx + r / 2, cy + 4), (cx + r, cy - 40)]) +
              [(cx + r, cy + r + 10), (cx - r, cy + r + 10)], fill=255)
    im.paste(vgrad(liquid_top, liquid_bottom), (0, 0), ImageChops.darker(liq, cut))


def chain_links(d, pts, rx=70, ry=44, w=30):
    """Elos de corrente ao longo de uma linha (alternando de lado)."""
    for i, ((x0, y0), (x1, y1)) in enumerate(zip(pts, pts[1:])):
        ang = math.degrees(math.atan2(y1 - y0, x1 - x0))
        cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
        k = 1 if i % 2 == 0 else .55
        ring = [(cx + math.cos(math.radians(t)) * rx, cy + math.sin(math.radians(t)) * ry * k) for t in range(0, 361, 8)]
        brush(d, rotate(ring, ang, cx, cy), w)


def bomb(im, body_top, body_bottom, cx=C, cy=610, r=230):
    b, d = mask()
    d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=255)
    d.rounded_rectangle((cx + 70, cy - r - 70, cx + 200, cy - r + 50), 24, fill=255)
    stamp(im, b, body_top, body_bottom, 32)
    hl, d = mask()
    d.ellipse((cx - 150, cy - 150, cx - 70, cy - 70), fill=255)
    im.paste(Image.new("RGB", (S, S), (255, 255, 255)), (0, 0), hl.filter(ImageFilter.GaussianBlur(10)))
    fuse, d = mask()
    brush(d, curve([(cx + 140, cy - r - 60), (cx + 200, cy - r - 150), (cx + 280, cy - r - 170)]), 30)
    stamp(im, fuse, (214, 170, 110), (120, 80, 40), 18)


def flame_mask(cx, cy, k=1.0):
    m, d = mask()
    d.polygon(curve([(cx, cy - 190 * k), (cx + 70 * k, cy - 60 * k), (cx + 110 * k, cy + 40 * k), (cx + 60 * k, cy + 120 * k),
                     (cx, cy + 140 * k), (cx - 60 * k, cy + 120 * k), (cx - 110 * k, cy + 40 * k), (cx - 50 * k, cy - 40 * k),
                     (cx - 20 * k, cy - 110 * k)], True), fill=255)
    return m


def puff(d, cx, cy, r):
    for dx, dy, rr in ((0, 0, 1), (-.8, .25, .75), (.8, .2, .8), (-.35, -.45, .7), (.4, -.4, .65)):
        x, y, q = cx + dx * r, cy + dy * r, rr * r
        d.ellipse((x - q, y - q, x + q, y + q), fill=255)


def bolt_pts(cx, cy, k=1.0):
    return [(cx + x * k, cy + y * k) for x, y in ((40, -230), (-90, 20), (0, 20), (-50, 230), (110, -40), (20, -40), (80, -230))]


# ---------------------------------------------------------------- skills

def basic_templar():
    im = tile(*TEMP)
    stamp(im, sword_mask(deg=45), *STEEL, 32)
    return im


def basic_dmage():
    """Foice."""
    im = tile(*DMAGE)
    m, d = mask()
    brush(d, [(300, 900), (700, 150)], 54, 46)
    d.polygon(curve([(690, 170), (520, 150), (330, 220), (200, 360), (250, 330), (420, 270), (600, 260), (700, 250)]), fill=255)
    stamp(im, m, (240, 226, 255), (150, 110, 200), 32)
    return im


def basic_alchemist():
    """Frasco arremessado (o básico do Alchemist é o projétil em arco; chave CLERIC_BASIC_ATTACK, classe 4)."""
    im = tile(*ALCH)
    t, d = mask()
    brush(d, arc(C, 760, 330, 200, 300), 16, 46)
    stamp(im, clip_inner(t), (220, 255, 190), (90, 190, 60), 18)
    flask(im, (190, 255, 90), (50, 170, 20), cx=620, cy=560, r=170)
    return im


def basic_assassin():
    """Duas adagas cruzadas."""
    im = tile(*ASSN)
    m = ImageChops.lighter(sword_mask(top=230, bottom=820, w=80, deg=40), sword_mask(top=230, bottom=820, w=80, deg=-40))
    stamp(im, m, *STEEL, 30)
    return im


def basic_monk():
    """Punho."""
    im = tile(*MONK)
    m, d = mask()
    d.rounded_rectangle((280, 360, 760, 760), 110, fill=255)
    d.rounded_rectangle((360, 700, 700, 900), 60, fill=255)
    stamp(im, m, (255, 236, 210), (206, 160, 120), 32)
    k, d = mask()
    for x in (400, 510, 620):
        brush(d, [(x, 380), (x, 540)], 18)
    brush(d, [(300, 600), (560, 600), (620, 660)], 22)
    im.paste(Image.new("RGB", (S, S), (110, 70, 50)), (0, 0), k)
    return im


def stomp():
    """Bota descendo e onda de choque no chão."""
    im = tile(*BARB)
    w, d = mask()
    for r, wd in ((330, 34), (230, 30)):
        brush(d, arc(C, 800, r, 190, 350, r * .28), wd)
    for a in (205, 240, 300, 335):
        x0, y0 = C + math.cos(math.radians(a)) * 120, 800 + math.sin(math.radians(a)) * -40
        brush(d, [(x0, y0 + 40), (x0 + (x0 - C) * .5, y0 + 120)], 22, 8)
    stamp(im, clip_inner(w), (255, 220, 150), (240, 120, 40), 22)
    b, d = mask()
    p = boot(-40, -40)
    d.polygon([p[0], p[1]] + curve(p[1:7], n=16) + [p[7]] + curve(p[7:] + [p[0]], n=16), fill=255)
    stamp(im, b, (255, 244, 226), (196, 150, 110), 32)
    return im


def chain_throw():
    """Corrente com gancho lançada na diagonal."""
    im = tile(*BARB)
    m, d = mask()
    pts = [(170 + i * 96, 860 - i * 96) for i in range(6)]
    chain_links(d, pts)
    stamp(im, m, *STEEL, 26)
    h, d = mask()
    brush(d, curve([(700, 330), (800, 220), (850, 300), (820, 420), (740, 460)]), 48, 26)
    d.polygon([(720, 420), (800, 470), (700, 520)], fill=255)
    stamp(im, h, (255, 230, 200), (200, 120, 90), 30)
    return im


def shadow_chains():
    """Duas correntes cruzadas em roxo."""
    im = tile(*DMAGE)
    m, d = mask()
    chain_links(d, [(160 + i * 118, 200 + i * 118) for i in range(7)], 72, 44, 28)
    chain_links(d, [(160 + i * 118, 860 - i * 118) for i in range(7)], 72, 44, 28)
    stamp(im, clip_inner(m), (240, 210, 255), (150, 70, 220), 26)
    return im


def void_wave():
    """Três ondas em crescente avançando."""
    im = tile(*DMAGE)
    m, d = mask()
    for i, (x, w) in enumerate(((330, 70), (500, 84), (680, 100))):
        r = 200 + i * 70
        brush(d, arc(x - r * .6, C, r, -55, 55), w * .7, w * .7)
    stamp(im, clip_inner(m), (236, 214, 255), (130, 50, 210), 30)
    c, d = mask()
    d.ellipse((190, 430, 350, 590), fill=255)
    stamp(im, c, (60, 20, 90), (14, 4, 24), 20, (220, 170, 255))
    return im


def spinning_kick():
    """Perna em giro com arco de movimento."""
    im = tile(*MONK)
    a, d = mask()
    brush(d, arc(C, C, 330, 150, 400), 40, 70)
    # Ponta da seta no fim do arco (40°), apontando no sentido do giro.
    d.polygon(rotate([(C + 230, C - 40), (C + 430, C - 40), (C + 330, C + 120)], 40), fill=255)
    stamp(im, clip_inner(a), (210, 255, 240), (60, 200, 170), 26)
    b, d = mask()
    p = rotate(boot(0, 0), -60)
    d.polygon(p, fill=255)
    stamp(im, b, (255, 236, 210), (206, 160, 120), 32)
    return im


def sweep():
    """Varredura baixa: crescente rente ao chão com poeira."""
    im = tile(*MONK)
    m, d = mask()
    brush(d, arc(C, 520, 360, 20, 160, 230), 30, 110)
    stamp(im, clip_inner(m), (220, 255, 240), (60, 200, 170), 30)
    g, d = mask()
    brush(d, [(150, 820), (874, 820)], 26)
    for x in (300, 470, 640):
        puff(d, x, 770, 46)
    stamp(im, clip_inner(g), (230, 214, 180), (150, 120, 90), 20)
    return im


def challenge():
    """Escudo com exclamação (provocar)."""
    im = tile(*TEMP)
    m, d = mask()
    d.polygon(shield_pts(C, 520, 330), fill=255)
    stamp(im, m, *STEEL, 32)
    e, d = mask()
    brush(d, [(C, 360), (C, 600)], 80, 56)
    d.ellipse((C - 46, 650, C + 46, 742), fill=255)
    stamp(im, e, (255, 120, 90), (190, 20, 20), 20)
    return im


def acid_flask():
    im = tile(*ALCH)
    flask(im, (190, 255, 90), (50, 170, 20))
    dr, d = mask()
    for x, y, r in ((300, 860, 30), (720, 880, 26), (C, 900, 22)):
        d.ellipse((x - r, y - r, x + r, y + r), fill=255)
    stamp(im, clip_inner(dr), (190, 255, 90), (50, 170, 20), 14)
    return im


def offensive_elixir():
    im = tile(*BARB)
    flask(im, (255, 110, 80), (180, 14, 20), cx=440, r=220)
    stamp(im, sword_mask(cx=700, top=200, bottom=760, w=70, deg=25), *STEEL, 26)
    return im


def defensive_elixir():
    im = tile((40, 90, 180), (6, 16, 50), (120, 180, 255))
    flask(im, (120, 200, 255), (20, 70, 200), cx=420, r=220)
    s, d = mask()
    d.polygon(shield_pts(710, 600, 190), fill=255)
    stamp(im, s, *STEEL, 26)
    return im


def paralyzing_gas():
    im = tile((170, 170, 40), (44, 40, 6), (240, 230, 110))
    c, d = mask()
    puff(d, C, 560, 210)
    stamp(im, clip_inner(c), (236, 240, 190), (160, 170, 90), 30)
    b, d = mask()
    d.polygon(bolt_pts(C, 560, 1.0), fill=255)
    stamp(im, b, (255, 250, 160), (255, 196, 20), 22)
    return im


def incendiary_bomb():
    im = tile(*BARB)
    bomb(im, (110, 100, 100), (36, 30, 34))
    f = flame_mask(830, 230, .55)
    stamp(im, f, (255, 240, 140), (255, 90, 20), 18)
    return im


def smoke_bomb():
    im = tile(*ASSN)
    s, d = mask()
    puff(d, 300, 330, 120)
    puff(d, 690, 300, 100)
    stamp(im, clip_inner(s), (220, 224, 232), (120, 128, 146), 24)
    bomb(im, (120, 130, 150), (30, 34, 46), cx=470, cy=640, r=210)
    return im


# chave do DT_Skills_Client -> (pasta da classe, nome do asset, função)
SKILLS = {
    "TEMP_BASIC_ATTACK": ("Templar", "T_Basic_Attack", basic_templar),
    "DMAGE_BASIC_ATTACK": ("DarkMage", "T_Basic_Attack", basic_dmage),
    "CLERIC_BASIC_ATTACK": ("Alchemist", "T_Basic_Attack", basic_alchemist),
    "ASSN_BASIC_ATTACK": ("Assassin", "T_Basic_Attack", basic_assassin),
    "MONK_BASIC_ATTACK": ("Monk", "T_Basic_Attack", basic_monk),
    "BARB_STOMP": ("Barbarian", "T_Stomp", stomp),
    "BARB_CHAIN_THROW": ("Barbarian", "T_Chain_Throw", chain_throw),
    "DMAGE_SHADOW_CHAINS": ("DarkMage", "T_Shadow_Chains", shadow_chains),
    "DMAGE_VOID_WAVE": ("DarkMage", "T_Void_Wave", void_wave),
    "MONK_SPINNING_KICK": ("Monk", "T_Spinning_Kick", spinning_kick),
    "MONK_SWEEP": ("Monk", "T_Sweep", sweep),
    "TEMP_CHALLENGE": ("Templar", "T_Challenge", challenge),
    "ALCH_ACID_FLASK": ("Alchemist", "T_Acid_Flask", acid_flask),
    "ALCH_OFFENSIVE_ELIXIR": ("Alchemist", "T_Offensive_Elixir", offensive_elixir),
    "ALCH_DEFENSIVE_ELIXIR": ("Alchemist", "T_Defensive_Elixir", defensive_elixir),
    "ALCH_PARALYZING_GAS": ("Alchemist", "T_Paralyzing_Gas", paralyzing_gas),
    "ALCH_INCENDIARY_BOMB": ("Alchemist", "T_Incendiary_Bomb", incendiary_bomb),
    "ASSN_SMOKE_BOMB": ("Assassin", "T_Smoke_Bomb", smoke_bomb),
}


# ---------------------------------------------------------------- menu

def m_book():
    im = glyph()
    m, d = mask()
    d.polygon([(150, 280), (490, 220), (490, 820), (150, 860)], fill=255)
    d.polygon([(534, 220), (874, 280), (874, 860), (534, 820)], fill=255)
    stamp(im, m, *MENU_INK, MENU_OUT)
    ln, d = mask()
    for y in (380, 480, 580):
        brush(d, [(230, y), (420, y - 20)], 18)
        brush(d, [(604, y - 20), (794, y)], 18)
    im.paste(Image.new("RGB", (S, S), (90, 60, 20)), (0, 0), ln)
    return im


def m_quest():
    im = glyph()
    m, d = mask()
    d.rounded_rectangle((250, 170, 774, 860), 40, fill=255)
    d.ellipse((190, 120, 834, 240), fill=255)
    d.ellipse((190, 800, 834, 920), fill=255)
    stamp(im, m, *MENU_INK, MENU_OUT)
    e, d = mask()
    brush(d, [(C, 320), (C, 600)], 80, 56)
    d.ellipse((C - 46, 660, C + 46, 752), fill=255)
    im.paste(Image.new("RGB", (S, S), (150, 30, 20)), (0, 0), e)
    return im


def m_store():
    """Saco de moedas."""
    im = glyph()
    m, d = mask()
    d.polygon(curve([(C, 330), (700, 420), (820, 640), (760, 860), (C, 900), (264, 860), (204, 640), (324, 420)], True), fill=255)
    d.polygon([(400, 330), (624, 330), (700, 170), (324, 170)], fill=255)
    stamp(im, m, *MENU_INK, MENU_OUT)
    s, d = mask()
    brush(d, [(C, 520), (C, 800)], 30)
    brush(d, curve([(600, 560), (C, 520), (430, 590), (C, 660), (600, 720), (C, 790), (420, 760)]), 34)
    im.paste(Image.new("RGB", (S, S), (90, 60, 20)), (0, 0), s)
    return im


def m_auction():
    """Martelo de leilão."""
    im = glyph()
    m, d = mask()
    d.polygon(rotate([(300, 260), (700, 260), (700, 440), (300, 440)], -35), fill=255)
    brush(d, [(560, 430), (830, 820)], 70)
    d.rounded_rectangle((150, 790, 560, 880), 30, fill=255)
    stamp(im, m, *MENU_INK, MENU_OUT)
    return im


def m_storage():
    """Baú."""
    im = glyph()
    m, d = mask()
    d.rounded_rectangle((150, 420, 874, 860), 40, fill=255)
    d.pieslice((150, 200, 874, 640), 180, 360, fill=255)
    stamp(im, m, *MENU_INK, MENU_OUT)
    ln, d = mask()
    brush(d, [(150, 450), (874, 450)], 26)
    d.rounded_rectangle((452, 400, 572, 540), 20, fill=255)
    im.paste(Image.new("RGB", (S, S), (90, 60, 20)), (0, 0), ln)
    return im


def m_refine():
    """Bigorna."""
    im = glyph()
    m, d = mask()
    d.polygon([(120, 330), (874, 330), (874, 470), (700, 520), (640, 640), (384, 640), (330, 520), (240, 470)], fill=255)
    d.polygon([(330, 640), (694, 640), (774, 860), (250, 860)], fill=255)
    stamp(im, m, *MENU_INK, MENU_OUT)
    return im


def m_enchant():
    im = glyph()
    m, d = mask()
    d.polygon(spark(C, C, 380, .22), fill=255)
    d.polygon(spark(800, 230, 130, .25), fill=255)
    d.polygon(spark(230, 790, 110, .25), fill=255)
    stamp(im, m, (240, 220, 255), (170, 110, 255), MENU_OUT)
    return im


def m_craft():
    """Martelo."""
    im = glyph()
    m, d = mask()
    d.polygon(rotate([(260, 200), (760, 200), (760, 400), (260, 400)], 40), fill=255)
    brush(d, [(560, 360), (260, 820)], 80)
    stamp(im, m, *MENU_INK, MENU_OUT)
    return im


def person(d, cx, cy, k=1.0):
    d.ellipse((cx - 110 * k, cy - 300 * k, cx + 110 * k, cy - 80 * k), fill=255)
    d.pieslice((cx - 230 * k, cy - 40 * k, cx + 230 * k, cy + 400 * k), 180, 360, fill=255)


def m_friends():
    im = glyph()
    m, d = mask()
    person(d, 640, 540, .85)
    stamp(im, m, (220, 200, 160), (150, 120, 70), MENU_OUT)
    m2, d = mask()
    person(d, 400, 600, 1.0)
    stamp(im, m2, *MENU_INK, MENU_OUT)
    return im


def m_blocked():
    im = glyph()
    m, d = mask()
    person(d, C, 600, 1.0)
    stamp(im, m, *MENU_INK, MENU_OUT)
    r, d = mask()
    brush(d, arc(C, C, 350, 0, 360), 70)
    brush(d, [(C - 250, C - 250), (C + 250, C + 250)], 70)
    stamp(im, r, *RED, 30)
    return im


def m_mail():
    im = glyph()
    m, d = mask()
    d.rounded_rectangle((130, 260, 894, 780), 40, fill=255)
    stamp(im, m, *MENU_INK, MENU_OUT)
    ln, d = mask()
    brush(d, [(170, 300), (C, 560), (854, 300)], 32)
    im.paste(Image.new("RGB", (S, S), (90, 60, 20)), (0, 0), ln)
    return im


def m_guild():
    """Estandarte."""
    im = glyph()
    m, d = mask()
    brush(d, [(200, 130), (200, 920)], 50)
    d.polygon([(220, 160), (830, 160), (830, 720), (525, 600), (220, 720)], fill=255)
    stamp(im, m, *MENU_INK, MENU_OUT)
    s, d = mask()
    d.polygon(star(525, 380, 130), fill=255)
    im.paste(Image.new("RGB", (S, S), (150, 30, 20)), (0, 0), s)
    return im


def m_companions():
    im = glyph()
    paw, d = mask()
    d.polygon(curve([(C, 500), (612, 566), (660, 676), (590, 740), (C, 712), (434, 740), (364, 676), (412, 566)], True), fill=255)
    for x, y, rx, ry in ((336, 500, 56, 76), (444, 386, 60, 86), (580, 386, 60, 86), (688, 500, 56, 76)):
        d.ellipse((x - rx, y - ry, x + rx, y + ry), fill=255)
    paw = paw.resize((S, S)).transform((S, S), Image.AFFINE, (.8, 0, 102, 0, .8, 30))
    stamp(im, paw, *MENU_INK, MENU_OUT)
    return im


def m_settings():
    """Engrenagem."""
    im = glyph()
    m, d = mask()
    teeth = []
    for i in range(16):
        r = 390 if i % 2 == 0 else 300
        for t in (-7, 7):
            a = math.radians(i * 22.5 + t)
            teeth.append((C + math.cos(a) * r, C + math.sin(a) * r))
    d.polygon(teeth, fill=255)
    stamp(im, m, *MENU_INK, MENU_OUT)
    h, d = mask()
    d.ellipse((C - 130, C - 130, C + 130, C + 130), fill=255)
    im.paste(Image.new("RGB", (S, S), (30, 20, 10)), (0, 0), h)
    return im


def m_edit_hud():
    """Setas de mover (quatro pontas)."""
    im = glyph()
    m, d = mask()
    brush(d, [(C, 220), (C, 804)], 70)
    brush(d, [(220, C), (804, C)], 70)
    for a in (0, 90, 180, 270):
        d.polygon(rotate([(C + 290, C - 130), (C + 290, C + 130), (C + 430, C)], a), fill=255)
    stamp(im, m, *MENU_INK, MENU_OUT)
    return im


# chave do MenuIcons (nome do botão) -> (nome do asset, função)
MENU = {
    "BTN_Skillbook": ("T_Menu_Skillbook", m_book),
    "BTN_QuestJournal": ("T_Menu_Quests", m_quest),
    "BTN_PlayerStore": ("T_Menu_Store", m_store),
    "BTN_Auction": ("T_Menu_Auction", m_auction),
    "BTN_StoragePanel": ("T_Menu_Storage", m_storage),
    "BTN_RefinementPanel": ("T_Menu_Refine", m_refine),
    "BTN_OpenEnchant": ("T_Menu_Enchant", m_enchant),
    "BTN_Craft": ("T_Menu_Craft", m_craft),
    "BTN_FriendList": ("T_Menu_Friends", m_friends),
    "BTN_BlockedPlayerList": ("T_Menu_Blocked", m_blocked),
    "BTN_Mailbox": ("T_Menu_Mail", m_mail),
    "BTN_GuildPanel": ("T_Menu_Guild", m_guild),
    "BTN_Companions": ("T_Menu_Companions", m_companions),
    "BTN_Settings": ("T_Menu_Settings", m_settings),
    "BTN_EditHud": ("T_Menu_EditHud", m_edit_hud),
}


def main():
    out = sys.argv[1]
    only = set(sys.argv[2:])
    n = 0
    for key, (folder, name, fn) in SKILLS.items():
        if only and key not in only and name not in only:
            continue
        os.makedirs(os.path.join(out, folder), exist_ok=True)
        fn().resize((OUT_SKILL, OUT_SKILL), Image.LANCZOS).save(os.path.join(out, folder, name + ".png"))
        n += 1
    os.makedirs(os.path.join(out, "Menu"), exist_ok=True)
    for key, (name, fn) in MENU.items():
        if only and key not in only and name not in only:
            continue
        fn().resize((OUT_MENU, OUT_MENU), Image.LANCZOS).save(os.path.join(out, "Menu", name + ".png"))
        n += 1
    print("ok", n)


if __name__ == "__main__":
    main()
