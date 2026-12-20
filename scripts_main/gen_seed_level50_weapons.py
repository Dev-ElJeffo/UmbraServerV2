# -*- coding: utf-8 -*-
"""
gen_seed_level50_weapons.py — gera www/umbra_api/scripts/seed_level50_class_weapons.sql.

24 armas lendárias nível 50: 4 por classe, uma para cada tema dos conjuntos (Fúria, Bastião, Gladiador,
Caçador). Cada arma:
  - é a 6ª peça do conjunto de armadura do mesmo tema;
  - tem um efeito próprio (um conjunto de 1 peça, kind = 'weapon'), ativo só com ela equipada;
  - é refinável e vendida no "Arsenal Nv 50 (<Classe>)".

Uso: python scripts_main/gen_seed_level50_weapons.py (reescreve o .sql; ele é idempotente).
Ordem no banco: add_item_sets.sql -> seed_level50_class_sets.sql -> este -> seed_item_sets_level50.sql.
"""
import json
import os

import gen_seed_level50_sets as G

OUT = os.path.join(G.ROOT, "www", "umbra_api", "scripts", "seed_level50_class_weapons.sql")
PRICE = 80000

# Subtipo exigido pela classe (item_weapon_class_helper.php) e peso.
SUBTYPE = {"Barbarian": ("axe", 8.0), "Templar": ("sword", 6.0), "DarkMage": ("scythe", 5.0),
           "Alchemist": ("staff", 4.0), "Assassin": ("dagger", 2.0), "Martial": ("cestus", 3.0)}

AXES = "/Game/Weapons/Axes/"
MODELS = "/Game/Models/weapons/"
TEMPLAR = "/Game/Characters/Item_Meshes/Templar_Itens/Weapons/"


def mesh(path, slot="main_hand"):
    return {"path": f"{path}.{path.rsplit('/', 1)[1]}", "slot": slot}


# Só o Barbarian tem 4 modelos hoje; nas outras classes as 4 armas usam a mesma malha (trocar no Manager).
MESHES = {
    "Barbarian": {"offense": [mesh(AXES + "SM_Axe_Executioner")], "defense": [mesh(AXES + "SM_Axe_Double")],
                  "pvp": [mesh(AXES + "SM_Axe_WarSpike")], "pve": [mesh(AXES + "SM_Axe_Bearded")]},
    "Templar": [mesh(TEMPLAR + "sword_001/StaticMeshes/sword_001"),
                mesh(TEMPLAR + "shield/StaticMeshes/shield", "off_hand")],
    "DarkMage": [mesh(MODELS + "DarkMage/SM_DarkMage_Scythe_Test")],
    "Alchemist": [mesh(MODELS + "Alchemist/SM_Alchemist_Mace_Base")],
    "Assassin": [mesh(MODELS + "Assassin/SM_Assassin_Dagger_Base"),
                 mesh(MODELS + "Assassin/SM_Assassin_Dagger_Base", "off_hand")],
    "Martial": [mesh(MODELS + "Martial/SM_Martial_Cestus_R_Base"),
                mesh(MODELS + "Martial/SM_Martial_Cestus_L_Base", "off_hand")],
}

NAMES = {  # na ordem de G.SETS: Fúria, Bastião, Gladiador, Caçador
    "Barbarian": ("Machado Carrasco", "Machado da Muralha", "Machado do Duelista", "Machado Rachador"),
    "Templar": ("Espada do Juízo", "Espada do Guardião", "Espada do Campeão", "Espada do Exorcista"),
    "DarkMage": ("Foice da Ruína", "Foice Sanguessuga", "Foice do Silêncio", "Foice da Praga"),
    "Alchemist": ("Cajado Corrosivo", "Cajado da Panaceia", "Cajado das Raízes", "Cajado Miasmático"),
    "Assassin": ("Adagas da Víbora", "Adagas da Névoa", "Adagas do Sussurro", "Adagas do Esfolador"),
    "Martial": ("Cestus do Tufão", "Cestus da Montanha", "Cestus do Trovão", "Cestus do Terremoto"),
}

# Atributos por tema (ATK/PRI resolvidos pela classe, sem os ajustes de CLASS_TWEAKS).
STATS = {
    "offense": {"ATK": 440, "PRI": 35, "critical": 50},
    "defense": {"ATK": 340, "vitality": 35, "health_bonus": 700, "defense": 150, "magic_defense": 150},
    "pvp": {"ATK": 400, "PRI": 30, "health_bonus": 400, "pvp_damage": 4},
    "pve": {"ATK": 410, "PRI": 30, "accuracy": 50, "pve_damage": 8},
}

PHYSICAL, SHADOW, FIRE, HOLY, POISON, ICE, LIGHTNING, ARCANE = range(1, 9)
SPELLS = G.VFX_FREE
MAGIC = "/Game/Free_Magic/VFX_Niagara/"
BARB = "/Game/VFX/Barbarian/"
VENOM = G.vfx("/Game/Niagara_Effects/", "NS_Poison")


def fx(effect, target, chance, cooldown, text, vfx, **extra):
    """Efeito próprio da arma: gatilho ON_HIT, 1 peça. O texto ganha o "Ao acertar" e a recarga."""
    full = f"Ao acertar, {chance}% de chance de {text} (recarga {cooldown // 1000} s)"
    return {"pieces": 1, "trigger": "ON_HIT", "effect": effect, "target": target, "chance": chance,
            "cooldown": cooldown, "text": full, "vfx": vfx, **extra}


EFFECTS = {
    "Barbarian": {
        "offense": fx("DOT", "TARGET", 15, 8000, "abrir um sangramento: 18% do ataque por segundo durante 5 s",
                      G.vfx(BARB, "NS_Barb_BleedSlash"), percent_value=18, duration=5000),
        "defense": fx("SHIELD", "SELF", 12, 20000, "ganhar um escudo de 8% da vida máxima por 6 s",
                      G.vfx(BARB, "NS_Barb_SelfHeal"), percent_value=8, duration=6000),
        "pvp": fx("SLOW", "TARGET", 15, 10000, "deixar o alvo 30% mais lento por 3 s",
                  G.vfx(BARB, "NS_Barb_HeavyImpact_Ground"), percent_value=30, duration=3000),
        "pve": fx("DAMAGE", "AREA", 15, 7000, "dar um golpe em área de 80% do ataque",
                  G.vfx(BARB, "NS_Barb_GroundSlam_Ground"), percent_value=80, radius=350),
    },
    "Templar": {
        "offense": fx("DAMAGE", "TARGET", 15, 6000, "dar um golpe sagrado de 90% do ataque",
                      G.vfx(SPELLS, "NS_Free_Spells_Aura_Lightning"), percent_value=90, element=HOLY),
        "defense": fx("HEAL", "SELF", 12, 12000, "curar 5% da vida máxima",
                      G.vfx(SPELLS, "NS_Free_Spells_Buff_Healing"), percent_value=5),
        "pvp": fx("STUN", "TARGET", 8, 18000, "atordoar o alvo por 1 s",
                  G.vfx(SPELLS, "NS_Free_Spells_Shockwave"), duration=1000),
        "pve": fx("DAMAGE", "AREA", 15, 7000, "causar uma explosão sagrada de 80% do ataque em área",
                  G.vfx(SPELLS, "NS_Free_Spells_Circle"), percent_value=80, radius=350, element=HOLY),
    },
    "DarkMage": {
        "offense": fx("DAMAGE", "AREA", 15, 7000, "causar uma explosão sombria de 80% do ataque mágico em área",
                      G.vfx(MAGIC, "NS_Free_Magic_Area2"), percent_value=80, radius=300, element=SHADOW),
        "defense": fx("HEAL", "SELF", 12, 12000, "sugar vida e curar 5% da vida máxima",
                      G.vfx(SPELLS, "NS_Free_Spells_Buff_Soul"), percent_value=5),
        "pvp": fx("SILENCE", "TARGET", 8, 18000, "silenciar o alvo por 1,5 s",
                  G.vfx(SPELLS, "NS_Free_Spells_Aura_Soul"), duration=1500),
        "pve": fx("DEBUFF_STAT", "AREA", 15, 12000, "amaldiçoar em área: -15% de defesa mágica por 6 s",
                  G.vfx(MAGIC, "NS_Free_Magic_Circle2"), percent_value=15, stat="magic_defense", radius=350,
                  duration=6000, element=SHADOW),
    },
    "Alchemist": {
        "offense": fx("DOT", "TARGET", 15, 8000, "corroer com ácido: 18% do ataque mágico por segundo durante 5 s",
                      G.vfx(MAGIC, "NS_Free_Magic_Hit2"), percent_value=18, duration=5000, element=POISON),
        "defense": fx("HEAL", "PARTY", 12, 14000, "curar o grupo próximo em 4% da vida máxima",
                      G.vfx(SPELLS, "NS_Free_Spells_Aura_Healing"), percent_value=4, radius=1000),
        "pvp": fx("ROOT", "TARGET", 8, 18000, "prender o alvo no chão por 1,5 s",
                  G.vfx(G.VFX_MEGA + "sA_SkillSet_1/Fx/NiagaraSystems/", "NS_Thorns_1"), duration=1500),
        "pve": fx("DOT", "AREA", 15, 10000,
                  "criar uma nuvem tóxica: 14% do ataque mágico por segundo em área durante 5 s",
                  VENOM, percent_value=14, duration=5000, radius=350, element=POISON),
    },
    "Assassin": {
        "offense": fx("DOT", "TARGET", 15, 8000, "envenenar: 18% do ataque por segundo durante 5 s",
                      VENOM, percent_value=18, duration=5000, element=POISON),
        "defense": fx("BUFF_STAT", "SELF", 12, 14000, "ganhar +40 de esquiva por 5 s",
                      G.vfx(SPELLS, "NS_Free_Spells_Buff_Air"), flat_value=40, stat="dodge", duration=5000),
        "pvp": fx("SILENCE", "TARGET", 8, 18000, "silenciar o alvo por 1,5 s",
                  G.vfx(SPELLS, "NS_Free_Spells_Aura_Soul"), duration=1500),
        "pve": fx("DOT", "AREA", 15, 10000, "abrir sangramento em área: 14% do ataque por segundo durante 5 s",
                  G.vfx(BARB, "NS_Barb_BleedSlash1"), percent_value=14, duration=5000, radius=300),
    },
    "Martial": {
        "offense": fx("DAMAGE", "TARGET", 15, 6000, "dar um golpe extra de 90% do ataque",
                      G.vfx(BARB, "NS_Barb_HitSpark_Big"), percent_value=90),
        "defense": fx("BUFF_STAT", "SELF", 12, 16000, "receber 8% menos dano por 5 s",
                      G.vfx(SPELLS, "NS_Free_Spells_Buff_Mana"), percent_value=8,
                      stat="damage_reduction_percent", duration=5000),
        "pvp": fx("STUN", "TARGET", 8, 18000, "atordoar o alvo por 1 s",
                  G.vfx(SPELLS, "NS_Free_Spells_Aura_Lightning"), duration=1000),
        "pve": fx("DAMAGE", "AREA", 15, 7000, "criar uma onda de choque de 80% do ataque em área",
                  G.vfx(SPELLS, "NS_Free_Spells_Shockwave"), percent_value=80, radius=350),
    },
}


def weapon_stats(cls, theme):
    return {k: int(round(v)) for k, v in G.resolve_totals(STATS[theme], cls, tweaks=False).items()}


def weapon_effect(cls, theme):
    return EFFECTS[cls[1]][theme]


def weapon_name(cls, theme):
    idx = [s[0] for s in G.SETS].index(theme)
    return f"{NAMES[cls[1]][idx]} ({cls[1]})"


def weapon_sql(cls, theme, set_name, set_label):
    cname, clabel = cls[1], cls[2]
    subtype, weight = SUBTYPE[cname]
    meshes = MESHES[cname]
    entries = meshes[theme] if isinstance(meshes, dict) else meshes
    q = G.sql_str
    name = weapon_name(cls, theme)
    desc = (f"Arma lendária de {clabel}, nível {G.LEVEL}. Conta como peça do conjunto "
            f"{set_name.split(' ', 1)[1]} ({set_label}). [conjunto:{theme}_{cname.lower()}_arma]")
    stats = json.dumps(weapon_stats(cls, theme), ensure_ascii=False, sort_keys=True)
    visual = json.dumps({"default": entries, "by_class": {}}, ensure_ascii=False)
    # Malha só no INSERT: rodar de novo não desfaz o que foi trocado no Manager.
    return (
        "INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, "
        "max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, "
        "can_be_refined, tradeable, item_category)\n"
        f"SELECT {q(name)}, {q(desc)}, 'weapon', {q(subtype)}, CAST('[{cls[0]}]' AS JSON), 1, 'main_hand', "
        f"{G.LEVEL},\n"
        f"       CAST({q(stats)} AS JSON), CAST({q(visual)} AS JSON), 'legendary', {PRICE // 2}, {weight}, 1, 1, "
        "'equipment'\n"
        f"FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = {q(name)});\n"
        f"UPDATE item_templates SET item_description = {q(desc)}, stats_json = CAST({q(stats)} AS JSON),\n"
        f"       allowed_class_ids = CAST('[{cls[0]}]' AS JSON), required_level = {G.LEVEL}, "
        "rarity = 'legendary',\n"
        f"       can_be_refined = 1 WHERE item_name = {q(name)};\n")


def main():
    q = G.sql_str
    out = ["""-- seed_level50_class_weapons.sql — 24 armas lendárias nível 50 (4 por classe, uma por conjunto).
-- GERADO por scripts_main/gen_seed_level50_weapons.py: não editar à mão; mudar o gerador e gerar de novo.
--
-- Cada arma é a 6ª peça do conjunto de armadura do mesmo tema e tem um efeito próprio (os dois ligados
-- por seed_item_sets_level50.sql). Entram no vendedor "Arsenal Nv 50 (<Classe>)".
-- Idempotente: insere o que falta e atualiza atributos/descrição/estoque. Malha só no primeiro insert.
-- Requer: seed_level50_class_sets.sql (vendedores).
SET NAMES utf8mb4;
START TRANSACTION;
"""]
    for cls in G.CLASSES:
        npc = f"Arsenal Nv 50 ({cls[1]})"
        out.append(f"\n-- ============================== {cls[1]} ({cls[2]}) ==============================\n")
        out.append("SET @vendor := (SELECT v.vendor_id FROM npc_vendors v JOIN npc_templates t USING "
                   f"(npc_template_id)\n                WHERE t.npc_name = {q(npc)} ORDER BY v.vendor_id LIMIT 1);\n")
        for order, (theme, set_name, set_label) in enumerate(G.SETS):
            out.append(weapon_sql(cls, theme, set_name, set_label))
            out.append(
                "INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, "
                "max_buy_per_tx, sort_order, is_active)\n"
                f"SELECT @vendor, item_id, {PRICE}, -1, 1, {40 + order}, 1 FROM item_templates\n"
                f"WHERE item_name = {q(weapon_name(cls, theme))} AND @vendor IS NOT NULL\n"
                "ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), "
                "sort_order = VALUES(sort_order), is_active = 1;\n")
    out.append("\nCOMMIT;\n")
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("".join(out))
    print(f"gerado: {OUT}")


if __name__ == "__main__":
    main()
