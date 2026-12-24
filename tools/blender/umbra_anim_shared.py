# umbra_anim_shared.py — clipes compartilhados do combate action (corpo F, mãos livres)
#
# Uso: blender.exe -b D:/UmbraArt/anim/shared_f/shared_f_anim.blend \
#        --python tools/blender/umbra_anim_shared.py -- bake+floor+sheet+export [clipes]
# Servem para players e mobs humanoides (esqueleto UE5) até cada classe ganhar os próprios.
# Chaves do anim_set_json e tempos do jogo: docs_main/ANIMACOES_COMPARTILHADAS_F_PROMPTS.md §"Combate action".
# A arma (se houver) fica presa no hand_r e acompanha a mão; a esquerda solta do cabo.
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import umbra_anim_kit as K  # noqa: E402
import umbra_anim_solver as S  # noqa: E402
from umbra_anim_kit import add, si  # noqa: E402

# Guarda sem arma: esquerda à frente, antebraços erguidos diante do rosto, punhos meio fechados, queixo baixo.
G = {
  "hip": (0, 0, -7), "hipR": (3, 0, -24), "chest": (8, 0, 6), "look": (4, 0, 0),
  "R": (12, 26, 150), "Rup": (-.45, -.45, .75), "Rpole": (-6, 0, -10), "Rb": (0,),
  "L": (-8, 34, 150), "Lup": (.45, -.45, .75), "Lpole": (6, 0, -10), "Lb": (0,), "Led": (0, 1, 0), "Lew": (0,),
  "fistR": (.85,), "fistL": (.85,), "idxL": (0,),
  "fl": (1, 16, 0, 4, 4), "fr": (2, -17, 0, 16, -28), "knL": (0, 0, 0), "knR": (0, 0, 0),
}
KIT = K.Kit(G)
# antebraços diante do queixo (a partir da base do pescoço): guarda normal
CR, CL = ("c", 13, 30, -9), ("c", -10, 40, -7)
UR, UL = (-.45, -.5, .74), (.5, -.45, .74)
_g = KIT.world(KIT.clip(1), R=[(0, CR)], L=[(0, CL)], Rup=[(0, UR)], Lup=[(0, UL)])
for _k in ("R", "L", "Rup", "Lup"):
  G[_k] = _g[_k][0][1]
clip, func, world = KIT.clip, KIT.func, KIT.world
FL, FR = G["fl"], G["fr"]

# Postura neutra (entrada e saída das reações que não partem da guarda), igual à dos Shared antigos.
R0 = dict(G)
R0.update({
  "hip": (2, 0, .4), "hipR": (1, 2, -4), "chest": (4, -2.5, 1), "look": (1, 0, 0),
  "R": (26, 2, 89), "Rup": (-.1, .97, .2), "fistR": (.4,), "Rb": (.4,), "Rpole": (3, -8, 0),
  "L": (-26, 2, 89), "Lup": (.1, .97, .2), "fistL": (.4,), "Lb": (.4,), "Lpole": (-3, -8, 0),
  "fl": (3, 5, 0, 0, 2), "fr": (-2.5, -3, 0, 0, -8), "knL": (0, 0, 0), "knR": (0, 0, 0),
})
N0F, N0R = R0["fl"], R0["fr"]


def _bump(f, c, w):
  return math.exp(-((f - c) / w) ** 2)


# ---------------------------------------------------------------- guarda parada (loop)
def guard_idle(f, n=60):
  """2 s: quica no peso duas vezes, respira e os punhos acompanham com atraso."""
  s1, s2 = si(f, n), si(f, n, 2)
  b = .5 - .5 * math.cos(2 * math.pi * 2 * f / n)
  return {
    "hip": add(G["hip"], (.8 * s1, 0, -1.4 * b)),
    "hipR": add(G["hipR"], (0, .6 * s1, 1.5 * s1)),
    "chest": add(G["chest"], (1.2 * s2, -.8 * s1, -1.2 * s1)),
    "look": (4 + .8 * s2, 0, 2.5 * si(f, n, 1, .8)),
    "R": add(G["R"], (.4 * s1, .5 * s2, -1.2 * b)), "L": add(G["L"], (.4 * s1, -.5 * s2, -1.0 * b)),
    "fl": add(FL, (0, 0, 0, 2 * b, 0)), "fr": add(FR, (0, 0, 0, 4 * b, 0)),
  }


# ---------------------------------------------------------------- andar na guarda e corrida
def carry_guard(c1, s1, w, run, k, combat):
  """Andando com a guarda erguida: os punhos quase não saem do rosto."""
  o = {"Rpole": G["Rpole"], "Lpole": G["Lpole"], "fistR": (.85,), "fistL": (.85,), "Rup": G["Rup"], "Lup": G["Lup"]}
  o.update(R=add(G["R"], (0, 2.5 * k * c1, 1.5 * math.cos(2 * w))), L=add(G["L"], (0, -2.5 * k * c1, 1.5 * math.cos(2 * w + .7))))
  return o


def carry_sprint(c1, s1, w, run, k, combat):
  """Corrida forte: braços bombeando amplos, mãos meio fechadas, cotovelo a ~90 graus."""
  fr, fl = k * c1, -k * c1
  return dict(
    R=(25 - 9 * fr, 12 + 34 * fr, 112 + (26 if fr > 0 else 9) * fr), L=(-25 + 9 * fl, 12 + 34 * fl, 112 + (26 if fl > 0 else 9) * fl),
    Rup=(-.15, .5 - .42 * fr, .7 + .3 * fr), Lup=(.15, .5 - .42 * fl, .7 + .3 * fl),
    Rb=(.15,), Lb=(.15,), Rpole=(0, -6, 0), Lpole=(0, -6, 0), fistR=(.75,), fistL=(.75,))


def loco_set(prefix, n, run, combat, carry, style):
  out = {}
  for d in "FBLR":
    out[prefix + d] = (n, True, func(n, lambda f, d=d: K.loco(f, n, run, d, combat, carry, style)), 0,
                       tuple(round(i * n / 8) for i in range(8)))
  return out


# ---------------------------------------------------------------- reações da guarda (partem da guarda e voltam a ela)
BLOCK = world(clip(       # golpe bate nos antebraços: o tranco empurra o tronco e o peso vai para o pé de trás (f2)
  12, gain=1.1,
  hip=[(2, (0, -9, -9)), (4, (0, -7, -11)), (8, (0, -2, -8))],
  hipR=[(2, (0, 0, -26)), (8, (2, 0, -24))],
  chest=[(2, (-12, 0, 8)), (4, (14, 0, 4)), (8, (9, 0, 6))], look=[(2, (-8, 0, 0)), (5, (10, 0, 0))],
  fl=[(2, add(FL, (0, 0, 0, 10, 0))), (6, FL)], fr=[(2, add(FR, (0, 0, 0, 4, 0))), (6, FR)]),
  R=[(2, ("c", 12, 18, -3)), (4, ("c", 13, 26, -11)), (8, CR)],
  L=[(2, ("c", -9, 24, -2)), (4, ("c", -10, 35, -9)), (8, CL)])

PARRY = world(clip(       # antebraço direito cruza o peito e varre o golpe para fora e para cima, o quadril gira junto (f4)
  14, gain=1.2,
  hip=[(2, (2, -1, -10)), (4, (-3, 4, -11)), (7, (-2, 3, -10))],
  hipR=[(2, (3, 0, -6)), (4, (5, 0, -56)), (7, (5, 0, -48))],
  chest=[(2, (10, 0, 26)), (4, (6, -6, -26)), (7, (8, -4, -18))], look=[(2, (6, 0, -6)), (4, (0, 0, 10))],
  fl=[(4, add(FL, (0, 0, 0, 6, -8))), (9, FL)], fr=[(4, add(FR, (0, 0, 0, 28, -10))), (9, FR)]),
  R=[(2, ("c", -14, 34, -10)), (4, ("c", 46, 42, 8)), (7, ("c", 40, 36, 0)), (10, CR)],
  Rup=[(2, (.85, -.1, .5)), (4, (.6, .2, .78)), (7, (.4, -.1, .9)), (10, UR)],
  L=[(2, ("c", -12, 32, -14)), (4, ("c", -16, 30, -18)), (10, CL)])

BREAK = world(clip(       # a guarda é arrombada: os braços abrem, recua dois passos e fica curvado, sem guarda (f2)
  30, stop=R0, gain=1.0,
  hip=[(2, (0, -6, -8)), (5, (0, -12, -10)), (9, (0, -20, -12)), (13, (0, -22, -14)), (20, (1, -22, -12)), (25, (0, -10, -4))],
  hipR=[(2, (-4, 0, -24)), (5, (-6, 0, -18)), (9, (6, 0, -10)), (14, (10, 2, -8)), (22, (8, -2, -6))],
  chest=[(2, (-18, 0, 4)), (5, (-12, 0, 2)), (9, (14, 4, 0)), (14, (24, 4, 0)), (22, (20, -3, 2))],
  look=[(2, (-12, 0, 0)), (9, (8, 0, 0)), (14, (18, 0, -4)), (22, (14, 0, 6))],
  fr=[(3, FR), (5, (2, -28, 6, 10, -24)), (7, (3, -36, 0, 4, -20)), (24, (3, -36, 0, 4, -20)), (27, (0, -20, 4, 4, -14))],
  fl=[(6, FL), (9, (2, 2, 7, 6, 2)), (11, (2, -8, 0, 2, 2)), (24, (2, -8, 0, 2, 2)), (28, add(N0F, (0, 0, 3, 0, 0)))],
  fistR=[(3, (.3,)), (20, (.35,))], fistL=[(3, (.3,)), (20, (.35,))]),
  R=[(2, ("c", 40, 14, -18)), (5, ("c", 44, 2, -34)), (10, (30, 12, 100)), (14, (26, 16, 92)), (22, (27, 12, 92))],
  L=[(2, ("c", -40, 20, -14)), (5, ("c", -44, 6, -32)), (10, (-30, 14, 102)), (14, (-25, 18, 92)), (22, (-27, 13, 92))],
  Rup=[(2, (.4, .1, .9)), (6, (-.1, .9, .4)), (14, (-.1, .97, .2))], Lup=[(2, (-.4, .1, .9)), (6, (.1, .9, .4)), (14, (.1, .97, .2))])

# ---------------------------------------------------------------- reações do equilíbrio e do parry (partem da postura neutra)
PARRIED = world(clip(     # quem teve o golpe aparado: braços jogados para cima e para trás, arqueia, recua e se recompõe (f3)
  24, start=R0, stop=R0, gain=1.0,
  hip=[(3, (0, -6, -2)), (6, (0, -14, -6)), (10, (0, -18, -9)), (15, (0, -16, -8)), (20, (0, -6, -2))],
  hipR=[(3, (-8, 0, -6)), (6, (-6, 0, -8)), (10, (6, 0, -8)), (16, (4, 0, -6))],
  chest=[(3, (-20, 0, 4)), (6, (-14, 2, 6)), (10, (10, 0, 2)), (16, (8, -2, 2))],
  look=[(3, (-16, 0, 0)), (6, (-8, 0, 4)), (10, (6, 0, 0))],
  fr=[(3, N0R), (6, (-2, -14, 7, 6, -10)), (8, (-2, -22, 0, 2, -10)), (17, (-2, -22, 0, 2, -10)), (21, (-2.5, -10, 4, 0, -9))],
  fl=[(8, N0F), (11, (3, -2, 6, 4, 2)), (13, (3, -8, 0, 0, 2)), (18, (3, -8, 0, 0, 2)), (22, add(N0F, (0, 0, 3, 0, 0)))],
  fistR=[(3, (.2,)), (14, (.35,))], fistL=[(3, (.2,)), (14, (.35,))]),
  R=[(3, ("c", 26, -4, 16)), (6, ("c", 30, -2, 6)), (11, (30, 10, 104)), (17, (27, 6, 92))],
  L=[(3, ("c", -26, -2, 14)), (6, ("c", -30, 0, 4)), (11, (-30, 10, 104)), (17, (-27, 6, 92))],
  Rup=[(3, (.1, -.3, .95)), (7, (.2, .3, .9)), (13, (-.1, .97, .2))], Lup=[(3, (-.1, -.3, .95)), (7, (-.2, .3, .9)), (13, (.1, .97, .2))])

STAGGER = world(clip(     # equilíbrio quebrado: os joelhos cedem, o tronco dobra de lado, meio passo para trás (f3)
  15, start=R0, stop=R0, gain=1.0,
  hip=[(3, (-3, -4, -13)), (6, (-2, -7, -11)), (10, (0, -4, -6))],
  hipR=[(3, (8, -6, -10)), (6, (6, -4, -8)), (10, (3, 0, -6))],
  chest=[(3, (24, 10, -6)), (6, (20, 6, -4)), (10, (10, 0, 0))], look=[(3, (14, 6, 0)), (7, (8, 0, 0))],
  fr=[(2, N0R), (4, (-3, -10, 6, 6, -10)), (6, (-3, -14, 0, 2, -10)), (11, (-3, -14, 0, 2, -10)), (13, (-2.5, -6, 3, 0, -8))],
  knL=[(3, (0, 6, 0)), (8, (0, 0, 0))], fistR=[(3, (.25,))], fistL=[(3, (.25,))]),
  R=[(3, (36, 12, 108)), (6, (32, 14, 100)), (10, (28, 6, 92))],
  L=[(3, (-24, 24, 104)), (6, (-26, 18, 98)), (10, (-26, 6, 91))],
  Rup=[(3, (.3, .7, .6)), (9, (-.1, .97, .2))], Lup=[(3, (-.2, .9, .4)), (9, (.1, .97, .2))])

# Deitada de costas (fim da derrubada e início do levantar). Pelve no repouso a 105 cm do chão.
LIE = {"hip": (0, -62, -91), "hipR": (-84, 0, 0), "chest": (6, 0, 0), "look": (-44, 0, 4),
       "fl": (-2, 18, 2, -62, 10), "fr": (4, 30, 4, -58, -6), "knL": (0, 0, 10), "knR": (0, 0, 0)}
LIE_R, LIE_L = (44, -96, 9), (-40, -88, 9)          # mãos no chão, abertas ao lado dos ombros (espaço do personagem)
LIE_UR, LIE_UL = (.3, -.95, 0), (-.3, -.95, 0)

KNOCK = world(clip(       # derrubada: o golpe arqueia, os joelhos cedem, senta de costas e cai deitada (chão no f13)
  45, start=R0, stop=dict(R0, **LIE), gain=.45,
  hip=[(3, (0, -6, -6)), (7, (0, -18, -34)), (10, (0, -36, -66)), (13, (0, -58, -88)), (16, (0, -61, -86)), (20, LIE["hip"]),
       (32, add(LIE["hip"], (0, 0, .6))), (44, LIE["hip"])],
  hipR=[(3, (-6, 0, -4)), (7, (-14, 0, -4)), (10, (-42, 0, -2)), (13, (-82, 0, 0)), (16, (-78, 0, 0)), (20, LIE["hipR"])],
  chest=[(3, (-22, 0, 2)), (7, (10, 0, 0)), (10, (22, 0, 0)), (13, (6, 0, 0)), (16, (10, 0, 0)), (20, LIE["chest"]),
         (32, add(LIE["chest"], (1.5, 0, 0))), (44, LIE["chest"])],
  look=[(3, (-14, 0, 0)), (7, (8, 0, 0)), (10, (-6, 0, 0)), (13, (-40, 0, 0)), (16, (-30, 0, 2)), (20, LIE["look"])],
  fl=[(3, N0F), (7, (3, 10, 0, 18, 2)), (10, (2, 20, 0, -20, 6)), (13, (-2, 20, 6, -60, 10)), (16, (-2, 18, 2, -62, 10))],
  fr=[(5, N0R), (8, (0, 18, 6, 10, -6)), (11, (3, 28, 10, -40, -6)), (13, (4, 30, 8, -58, -6)), (16, (4, 30, 4, -58, -6))],
  knL=[(8, (0, 0, 0)), (14, LIE["knL"])], fistR=[(3, (.15,)), (14, (.3,))], fistL=[(3, (.15,)), (14, (.3,))]),
  R=[(3, ("c", 28, 0, 12)), (8, ("c", 34, 6, -10)), (11, (40, -40, 60)), (13, (46, -86, 18)), (16, LIE_R)],
  L=[(3, ("c", -28, 2, 10)), (8, ("c", -34, 8, -10)), (11, (-40, -36, 60)), (13, (-42, -80, 18)), (16, LIE_L)],
  Rup=[(3, (.2, -.2, .95)), (11, (.3, -.8, .4)), (16, LIE_UR)], Lup=[(3, (-.2, -.2, .95)), (11, (-.3, -.8, .4)), (16, LIE_UL)])

GETUP = world(clip(       # levanta: senta apoiando as mãos atrás, puxa os pés, joga o peso para a frente e sobe (de pé no f17)
  21, start=dict(R0, **LIE), stop=R0, gain=1.0,
  hip=[(4, (0, -56, -86)), (7, (0, -40, -74)), (10, (0, -20, -60)), (13, (0, -6, -42)), (17, (0, -2, -10))],
  hipR=[(4, (-58, 0, 0)), (7, (-30, 0, 0)), (10, (6, 0, -4)), (13, (14, 0, -4)), (17, (6, 0, -4))],
  chest=[(4, (34, 0, 0)), (7, (40, 0, 0)), (10, (34, 0, 0)), (13, (26, 0, 0)), (17, (10, -2, 1))],
  look=[(4, (-20, 0, 0)), (7, (-14, 0, 0)), (10, (-6, 0, 0)), (13, (0, 0, 0))],
  fl=[(4, (-2, 0, 2, -20, 8)), (7, (0, -6, 0, 30, 4)), (10, (2, -2, 0, 20, 2)), (14, add(N0F, (0, 0, 0, 6, 0)))],
  fr=[(4, (4, 8, 4, -10, -6)), (7, (2, -2, 0, 34, -6)), (10, (0, -6, 0, 24, -8)), (14, add(N0R, (0, 0, 0, 6, 0)))],
  knL=[(4, (0, 0, 0))], fistR=[(4, (.2,)), (12, (.3,))], fistL=[(4, (.2,)), (12, (.3,))]),
  R=[(4, (36, -90, 3)), (7, (34, -76, 3)), (10, (30, -10, 40)), (13, (30, 18, 70)), (17, (28, 6, 90))],
  L=[(4, (-34, -84, 3)), (7, (-32, -70, 3)), (10, (-30, -6, 42)), (13, (-30, 18, 72)), (17, (-27, 6, 90))],
  Rup=[(4, (.1, -.99, 0)), (7, (.1, -.99, 0)), (11, (-.1, .9, .4)), (17, (-.1, .97, .2))],
  Lup=[(4, (-.1, -.99, 0)), (7, (-.1, -.99, 0)), (11, (.1, .9, .4)), (17, (.1, .97, .2))])

CLIPS = {
  "GuardIdle": (60, True, func(60, guard_idle), 0, (0, 8, 15, 23, 30, 38, 45, 53)),
  "GuardBlock": (12, False, BLOCK, 2, (0, 1, 2, 3, 4, 6, 8, 11)),
  "Parry": (14, False, PARRY, 4, (0, 1, 2, 3, 4, 6, 8, 11)),
  "GuardBreak": (30, False, BREAK, 2, (0, 2, 5, 9, 13, 18, 24, 29)),
  "Parried": (24, False, PARRIED, 3, (0, 2, 3, 6, 9, 13, 17, 22)),
  "Stagger": (15, False, STAGGER, 3, (0, 2, 3, 5, 7, 9, 11, 14)),
  "Knockdown": (45, False, KNOCK, 13, (0, 3, 7, 10, 13, 16, 24, 44)),
  "Getup": (21, False, GETUP, 17, (0, 4, 7, 10, 13, 15, 17, 20)),
}
CLIPS.update(loco_set("GuardWalk_", 28, 0, 1, carry_guard, dict(track_w=9, width_c=3, drop_c=3, lean_w=3, bob=.8, lift=.9)))
CLIPS.update(loco_set("Sprint_", 16, 1, 0, carry_sprint, dict(track_r=5, lean_r=20, bob=1.25, lift=1.25, tw_r=18, sway=2.4)))
# chaves de impacto que o QA acelera (reações sem golpe: o tranco é o próprio contato)
HITS = {"GuardBlock": (2,), "Parry": (4,), "GuardBreak": (2,), "Parried": (3,), "Stagger": (3,), "Knockdown": (13,), "Getup": ()}


class SharedRig(K.Rig):
  """Rig sem arma: a malha da Barbarian só serve de corpo F; WPN_* ficam escondidas."""

  def floor(self, names):
    """QA extra das reações no chão: altura mínima (cm) de pelve, peito, cabeça e mãos, lida da action gravada."""
    import bpy
    sc = bpy.context.scene
    for n in names:
      end = self.clips[n][0]
      S.ARM.animation_data.action = bpy.data.actions[self.pre + n]
      low = {}
      for f in range(end + 1):
        sc.frame_set(f)
        for b, r in (("pelvis", 12), ("spine_03", 11), ("spine_05", 9), ("head", 9), ("hand_r", 2), ("hand_l", 2)):
          z = S.ARM.pose.bones[b].head.z - r       # espaço do armature (cm); r = raio aproximado do corpo
          if b not in low or z < low[b][0]:
            low[b] = (round(z, 1), f)
      bad = [f"{b}={v[0]}@{v[1]}" for b, v in low.items() if v[0] < -1.5]
      print("FLOOR", n, " ".join(f"{b}={v[0]}@{v[1]}" for b, v in low.items()), "OK" if not bad else "!! " + " ".join(bad))

  def sheet(self, names, cell=300):
    import bpy
    for o in bpy.data.objects:
      if o.name.startswith("WPN_"):
        o.hide_render = True
    super().sheet(names, cell)


RIG = SharedRig("D:/UmbraArt/anim/shared_f/", "A_Shared_F_", ["Barbarian_Body", "Barbarian_Chest", "Barbarian_Pants", "Barbarian_Head"],
                CLIPS, [], [], lambda n, f: (False, False), hits=HITS)

if __name__ == "__main__":
  RIG.main()
