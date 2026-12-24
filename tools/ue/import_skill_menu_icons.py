# import_skill_menu_icons.py — importa os ícones de tools/textures/make_skill_menu_icons.py e liga cada um:
#   - skills: textura em /Game/Widgets/UI/Skills/<Classe>/T_<Nome> + linha no DT_Skills_Client (chave = skill_key);
#   - menu: textura em /Game/Widgets/HUD/MenuIcons/T_Menu_<Nome> + MenuIcons do WBP_PlayerHUD (chave = nome do botão).
#
# Antes: python tools/textures/make_skill_menu_icons.py UmbraEternumUE/Content/Widgets/UI/Skills/Source
# Uso (editor aberto, fora do PIE): exec(open(r"D:/UmbraServerV2/tools/ue/import_skill_menu_icons.py", encoding="utf-8").read())
import json
import os

import unreal

SRC = r"D:/UmbraServerV2/UmbraEternumUE/Content/Widgets/UI/Skills/Source/"
SKILL_DST = "/Game/Widgets/UI/Skills"
MENU_DST = "/Game/Widgets/HUD/MenuIcons"
DT_PATH = "/Game/Widgets/UI/Skills/DataTables/DT_Skills_Client"
HUD_PATH = "/Game/Widgets/HUD/WBP_PlayerHUD"

# skill_key -> (pasta, asset, skill_id, nome, class_id, nome da classe). IDs e nomes do banco (tabela skills).
SKILLS = {
    "BARB_BASIC_ATTACK": ("Barbarian", "T_Barbarian_Base_Attack", 91, "Ataque Básico", 1, "Barbarian"),  # textura já existente
    "TEMP_BASIC_ATTACK": ("Templar", "T_Basic_Attack", 92, "Ataque Básico", 2, "Templar"),
    "DMAGE_BASIC_ATTACK": ("DarkMage", "T_Basic_Attack", 93, "Ataque Básico", 3, "DarkMage"),
    "CLERIC_BASIC_ATTACK": ("Alchemist", "T_Basic_Attack", 94, "Ataque Básico", 4, "Alchemist"),
    "ASSN_BASIC_ATTACK": ("Assassin", "T_Basic_Attack", 95, "Ataque Básico", 5, "Assassin"),
    "MONK_BASIC_ATTACK": ("Monk", "T_Basic_Attack", 96, "Ataque Básico", 6, "Monk"),
    "BARB_STOMP": ("Barbarian", "T_Stomp", 6, "Pisotear", 1, "Barbarian"),
    "BARB_CHAIN_THROW": ("Barbarian", "T_Chain_Throw", 8, "Arremesso de Corrente", 1, "Barbarian"),
    "DMAGE_SHADOW_CHAINS": ("DarkMage", "T_Shadow_Chains", 18, "Correntes Sombrias", 3, "DarkMage"),
    "DMAGE_VOID_WAVE": ("DarkMage", "T_Void_Wave", 29, "Onda do Vazio", 3, "DarkMage"),
    "MONK_SPINNING_KICK": ("Monk", "T_Spinning_Kick", 40, "Chute Giratório", 6, "Monk"),
    "MONK_SWEEP": ("Monk", "T_Sweep", 41, "Varredura", 6, "Monk"),
    "TEMP_CHALLENGE": ("Templar", "T_Challenge", 48, "Desafio", 2, "Templar"),
    "ALCH_ACID_FLASK": ("Alchemist", "T_Acid_Flask", 61, "Frasco Ácido", 4, "Alchemist"),
    "ALCH_OFFENSIVE_ELIXIR": ("Alchemist", "T_Offensive_Elixir", 62, "Elixir Ofensivo", 4, "Alchemist"),
    "ALCH_DEFENSIVE_ELIXIR": ("Alchemist", "T_Defensive_Elixir", 64, "Elixir Defensivo", 4, "Alchemist"),
    "ALCH_PARALYZING_GAS": ("Alchemist", "T_Paralyzing_Gas", 65, "Gás Paralisante", 4, "Alchemist"),
    "ALCH_INCENDIARY_BOMB": ("Alchemist", "T_Incendiary_Bomb", 66, "Bomba Incendiária", 4, "Alchemist"),
    "ASSN_SMOKE_BOMB": ("Assassin", "T_Smoke_Bomb", 85, "Bomba de Fumaça", 5, "Assassin"),
}

MENU = {
    "BTN_Skillbook": "T_Menu_Skillbook", "BTN_QuestJournal": "T_Menu_Quests", "BTN_PlayerStore": "T_Menu_Store",
    "BTN_Auction": "T_Menu_Auction", "BTN_StoragePanel": "T_Menu_Storage", "BTN_RefinementPanel": "T_Menu_Refine",
    "BTN_OpenEnchant": "T_Menu_Enchant", "BTN_Craft": "T_Menu_Craft", "BTN_FriendList": "T_Menu_Friends",
    "BTN_BlockedPlayerList": "T_Menu_Blocked", "BTN_Mailbox": "T_Menu_Mail", "BTN_GuildPanel": "T_Menu_Guild",
    "BTN_Companions": "T_Menu_Companions", "BTN_Settings": "T_Menu_Settings", "BTN_EditHud": "T_Menu_EditHud",
}


def import_png(png, dst, name):
    task = unreal.AssetImportTask()
    for key, value in dict(filename=png, destination_path=dst, destination_name=name,
                           automated=True, replace_existing=True, save=False).items():
        task.set_editor_property(key, value)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = unreal.load_asset(dst + "/" + name)
    # UI sem compressão em bloco e com mips (aparece com 24 a 48 px), como os T_CC_*.
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SHARPEN2)
    tex.set_editor_property("filter", unreal.TextureFilter.TF_TRILINEAR)
    tex.set_editor_property("never_stream", True)
    tex.set_editor_property("srgb", True)
    unreal.EditorAssetLibrary.save_loaded_asset(tex, False)
    return tex


# ---- skills: texturas
for key, (folder, name, *_rest) in SKILLS.items():
    png = SRC + folder + "/" + name + ".png"
    if os.path.exists(png):
        import_png(png, SKILL_DST + "/" + folder, name)
        print("[skill]", key, "->", folder + "/" + name)

# ---- skills: linhas do DT (copia uma linha da mesma classe para herdar os demais campos)
dt = unreal.load_asset(DT_PATH)
rows = json.loads(dt.export_to_json_string())
by_class = {}
for r in rows:
    by_class.setdefault(r.get("ClassName") or "", r)
fallback = rows[0]
existing = {r["Name"]: r for r in rows}
added = 0
for key, (folder, name, sid, sname, cid, cname) in SKILLS.items():
    icon = "{0}/{1}/{2}.{2}".format(SKILL_DST, folder, name)
    row = existing.get(key)
    if row is None:
        row = dict(by_class.get(cname, fallback))
        row["Name"] = key
        rows.append(row)
        added += 1
    row.update({"SkillID": sid, "SkillKey": key, "SkillName": sname, "ClassID": cid, "ClassName": cname, "IconPath": icon})
dt.fill_from_json_string(json.dumps(rows, ensure_ascii=False))
print("[dt] linhas novas:", added, "total:", len(rows), "salvo:", unreal.EditorAssetLibrary.save_loaded_asset(dt, False))

# ---- menu: texturas + MenuIcons no CDO do WBP_PlayerHUD
icons = {}
for btn, name in MENU.items():
    png = SRC + "Menu/" + name + ".png"
    if os.path.exists(png):
        icons[btn] = import_png(png, MENU_DST, name)
hud_bp = unreal.load_asset(HUD_PATH)
cdo = unreal.get_default_object(unreal.load_object(None, HUD_PATH + ".WBP_PlayerHUD_C"))
current = dict(cdo.get_editor_property("menu_icons") or {})
for btn, tex in icons.items():
    current[btn] = tex
cdo.set_editor_property("menu_icons", current)
unreal.BlueprintEditorLibrary.compile_blueprint(hud_bp)
print("[menu] ícones:", len(icons), "salvo:", unreal.EditorAssetLibrary.save_asset(HUD_PATH, only_if_is_dirty=False))
