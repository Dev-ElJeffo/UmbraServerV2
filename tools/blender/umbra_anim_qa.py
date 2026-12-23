# umbra_anim_qa.py — auditoria das animações (F0 do docs_main/PLANO_FLUIDEZ_COMBATE_UE561.md). Só leitura.
#
# Uso: blender.exe -b <cena_anim.blend> --python tools/blender/umbra_anim_qa.py -- <saida.json> [prefixo]
#   prefixo: só as actions que começam com ele (ex.: A_Barb_F_). Vazio = todas as A_*.
#
# Mede por clipe, quadro a quadro, no esqueleto do Manequim (objeto armature com upperarm_l/lowerarm_l/hand_l):
#   cotovelo   ângulo ombro-cotovelo-pulso (180 = reto); mínimo e média, por lado
#   joelho     ângulo quadril-joelho-tornozelo (mínimo)
#   clavícula  desvio máximo da rest (graus)
#   mão        velocidade máxima do pulso (cm/s, 30 fps)
#   loop       diferença de pose entre o 1º e o último quadro (graus, maior osso) — só clipes em loop
#   guarda     distância da pose inicial/final até o 1º quadro do Idle_Combat (graus, média dos ossos do tronco/braços)
# Marca: cotovelo médio < 140° no relaxado (Idle_Relaxed/Walk_), loop > 3°, guarda > 25° em golpe/skill.
import json
import math
import sys

import bpy
from mathutils import Vector

ARM_BONES = ("clavicle", "upperarm", "lowerarm", "hand")
CHAIN_BONES = ("pelvis", "spine_01", "spine_02", "spine_03", "neck_01", "head",
               "clavicle_l", "upperarm_l", "lowerarm_l", "hand_l",
               "clavicle_r", "upperarm_r", "lowerarm_r", "hand_r")
LOOP_HINTS = ("Idle", "Walk", "Run", "Loop", "Stun", "Rooted")
# Relaxado (sem arma em guarda): braço deve pender quase reto. Em combate o cotovelo dobra de propósito.
CALM_HINTS = ("Idle_Relaxed", "Walk_")
LOCO_HINTS = ("Idle", "Walk", "Run")
FPS = 30.0


def find_armature():
  for o in bpy.data.objects:
    if o.type == "ARMATURE" and "upperarm_l" in o.pose.bones and "lowerarm_l" in o.pose.bones:
      return o
  raise SystemExit("QA: armature com upperarm_l/lowerarm_l não encontrada")


def angle(a, b, c):
  u, v = a - b, c - b
  if u.length < 1e-6 or v.length < 1e-6:
    return 180.0
  return math.degrees(u.angle(v))


def pose_snapshot(arm, names):
  out = {}
  for n in names:
    pb = arm.pose.bones.get(n)
    if pb:
      out[n] = pb.matrix.to_quaternion()
  return out


def pose_delta(a, b):
  """Maior e média da diferença angular (graus) entre duas poses."""
  diffs = []
  for n, q in a.items():
    if n in b:
      d = q.rotation_difference(b[n]).angle
      diffs.append(math.degrees(min(d, 2 * math.pi - d)))
  if not diffs:
    return 0.0, 0.0
  return max(diffs), sum(diffs) / len(diffs)


def measure(arm, action, guard):
  sc = bpy.context.scene
  arm.animation_data.action = action
  f0, f1 = (int(round(x)) for x in action.frame_range)
  mw = arm.matrix_world
  P = lambda n: mw @ arm.pose.bones[n].head
  rest_clav = {s: arm.data.bones["clavicle_" + s].matrix_local.to_quaternion() for s in "lr"
               if "clavicle_" + s in arm.data.bones}
  elbows = {"l": [], "r": []}
  knees = []
  clav = 0.0
  hand_speed = 0.0
  prev_hand = {}
  first = last = None
  for f in range(f0, f1 + 1):
    sc.frame_set(f)
    for s in "lr":
      elbows[s].append(angle(P("upperarm_" + s), P("lowerarm_" + s), P("hand_" + s)))
      if "calf_" + s in arm.pose.bones:
        knees.append(angle(P("thigh_" + s), P("calf_" + s), P("foot_" + s)))
      if s in rest_clav:
        q = (arm.matrix_world.to_quaternion() @ arm.pose.bones["clavicle_" + s].matrix.to_quaternion())
        q_rest = arm.matrix_world.to_quaternion() @ rest_clav[s]
        d = q_rest.rotation_difference(q).angle
        clav = max(clav, math.degrees(min(d, 2 * math.pi - d)))
      h = P("hand_" + s)
      if s in prev_hand:
        hand_speed = max(hand_speed, (h - prev_hand[s]).length * 100.0 * FPS)  # m → cm
      prev_hand[s] = h
    snap = pose_snapshot(arm, CHAIN_BONES)
    if f == f0:
      first = snap
    last = snap
  loop_max, _ = pose_delta(first, last)
  row = {
    "frames": f1 - f0 + 1,
    "seconds": round((f1 - f0 + 1) / FPS, 2),
    "elbow_min": {s: round(min(v), 1) for s, v in elbows.items()},
    "elbow_mean": {s: round(sum(v) / len(v), 1) for s, v in elbows.items()},
    "knee_min": round(min(knees), 1) if knees else None,
    "clavicle_max": round(clav, 1),
    "hand_speed_max": round(hand_speed),
    "loop_delta_max": round(loop_max, 1),
  }
  if guard:
    row["guard_start"] = round(pose_delta(first, guard)[1], 1)
    row["guard_end"] = round(pose_delta(last, guard)[1], 1)
  return row


def flags(name, row):
  out = []
  short = name.split("_", 3)[-1] if name.count("_") >= 3 else name
  calm = any(short.startswith(h) and not short.startswith("Combat") for h in CALM_HINTS)
  loco = any(h in short for h in LOCO_HINTS)
  if calm and min(row["elbow_mean"].values()) < 140.0:
    out.append("cotovelo_curvado")
  if any(h in short for h in LOOP_HINTS) and row["loop_delta_max"] > 3.0:
    out.append("salto_no_loop")
  if not loco and row.get("guard_end", 0) > 25.0:
    out.append("fim_longe_da_guarda")
  if not loco and row.get("guard_start", 0) > 25.0:
    out.append("inicio_longe_da_guarda")
  if short.startswith(("BasicAttack", "Skill")) and row["hand_speed_max"] < 900:
    out.append("golpe_lento")
  return out


def main():
  args = sys.argv[sys.argv.index("--") + 1:]
  out_path = args[0]
  prefix = args[1] if len(args) > 1 else "A_"
  arm = find_armature()
  if not arm.animation_data:
    arm.animation_data_create()
  arm.data.pose_position = "POSE"
  actions = sorted((a for a in bpy.data.actions if a.name.startswith(prefix)), key=lambda a: a.name)
  guard = None
  guard_action = next((a for a in actions if a.name.endswith("Idle_Combat")), None)
  if guard_action:
    arm.animation_data.action = guard_action
    bpy.context.scene.frame_set(int(guard_action.frame_range[0]))
    guard = pose_snapshot(arm, CHAIN_BONES)
  result = {"blend": bpy.data.filepath, "prefix": prefix, "clips": {}}
  for a in actions:
    try:
      row = measure(arm, a, guard)
    except Exception as e:  # osso faltando num clipe antigo: registra e segue
      result["clips"][a.name] = {"error": str(e)}
      continue
    row["flags"] = flags(a.name, row)
    result["clips"][a.name] = row
    print("QA", a.name, row["elbow_mean"], row["loop_delta_max"], row["flags"])
  with open(out_path, "w", encoding="utf-8") as fh:
    json.dump(result, fh, ensure_ascii=False, indent=1)
  print("QA_OK", out_path, len(result["clips"]))


main()
