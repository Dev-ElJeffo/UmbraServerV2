# world_guides.py — marcadores-guia do mundo de Arraxis no level aberto (roda DENTRO do UE, via MCP execute_python).
#
# Lê o guias.json que o tools/world/gen_world.py escreve (modo base) e coloca, na pasta "Arraxis_Guias" do
# World Outliner:
#   Guia_Cidade_<nome>  TextRender grande (dourado) acima de cada cidade
#   Guia_Ponto_<nome>   TextRender menor (rosa) em cada dungeon/ponto da lore
# Tudo some no jogo (Hidden in Game); só serve para se localizar enquanto esculpe.
# As estradas viram splines-guia (Guia_Estrada_*) criadas pelo MCP build_environment.create_spline; este script
# só as move para a mesma pasta. Rodar de novo apaga e recria os marcadores (idempotente).
#
#   UMBRA_GUIDES_ARGS = {"guias": "D:/UmbraArt/terrain/world/out/guias.json"}
#   exec(open("D:/UmbraServerV2/tools/ue/world_guides.py", encoding="utf-8").read())
import json

import unreal

ARGS = globals().get("UMBRA_GUIDES_ARGS", {})
GUIAS = ARGS.get("guias", "D:/UmbraArt/terrain/world/out/guias.json")
FOLDER = "Arraxis_Guias"
EAS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

with open(GUIAS, encoding="utf-8") as f:
    G = json.load(f)

removed = 0
for a in EAS.get_all_level_actors():
    lbl = a.get_actor_label()
    if lbl.startswith("Guia_Cidade_") or lbl.startswith("Guia_Ponto_"):
        EAS.destroy_actor(a)
        removed += 1


def marker(label, text, pos, size, color, lift):
    loc = unreal.Vector(pos[0], pos[1], pos[2] + lift)
    a = EAS.spawn_actor_from_class(unreal.TextRenderActor, loc, unreal.Rotator(roll=0, pitch=0, yaw=90))  # legível de quem olha para o norte
    a.set_actor_label(label)
    tr = a.text_render
    tr.set_text(text)
    tr.set_world_size(size)
    tr.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
    tr.set_text_render_color(color)
    a.set_actor_hidden_in_game(True)
    a.set_folder_path(FOLDER)
    return a


made = 0
for c in G["cidades"]:
    marker("Guia_Cidade_" + c["nome"].split(" ")[0], c["nome"], c["pos_cm"], 2500, unreal.Color(255, 210, 90, 255), 6000)
    made += 1
for p in G["pontos"]:
    marker("Guia_Ponto_" + p["nome"].replace(" ", "_")[:40], f'{p["nome"]} ({p["tipo"]})', p["pos_cm"], 1200,
           unreal.Color(255, 90, 210, 255), 3000)
    made += 1

# Zonas (opcional): out/zonas/zonas.json do tools/world/sculpt_zones.py → texto grande e branco no centro.
ZONAS = ARGS.get("zonas")
if ZONAS:
    for a in EAS.get_all_level_actors():
        if a.get_actor_label().startswith("Guia_Zona_"):
            EAS.destroy_actor(a)
    with open(ZONAS, encoding="utf-8") as f:
        for z in json.load(f):
            marker("Guia_Zona_" + z["id"], f'{z["id"]} {z["nome"]} (nível {z["nivel"]})', z["centro_cm"], 5000,
                   unreal.Color(255, 255, 255, 255), 8000)
            made += 1

# Spots e spawns (opcional): out/zonas/spots.json e spawns.json do sculpt_zones.py esculpir.
for key, prefix, size, color, lift in (("spots", "Guia_Spot_", 900, unreal.Color(120, 230, 255, 255), 2500),
                                       ("spawns", "Guia_Spawn_", 450, unreal.Color(255, 70, 70, 255), 250)):
    path = ARGS.get(key)
    if not path:
        continue
    for a in EAS.get_all_level_actors():
        if a.get_actor_label().startswith(prefix):
            EAS.destroy_actor(a)
    with open(path, encoding="utf-8") as f:
        for s in json.load(f):
            if key == "spots":
                txt = f'{s["tipo"]} ({s["zona"]})'
            else:
                txt = f'x {s["sugestao"]} nv {s["nivel"]}'
            m = marker(prefix + s["id"], txt, s["pos_cm"], size, color, lift)
            m.set_folder_path(FOLDER + ("/Spots" if key == "spots" else "/Spawns"))
            made += 1

moved = 0
for a in EAS.get_all_level_actors():
    if a.get_actor_label().startswith("Guia_Estrada_"):
        a.set_folder_path(FOLDER)
        moved += 1

print(f"[world_guides] removidos {removed}, criados {made} marcadores, {moved} estradas na pasta {FOLDER}")
