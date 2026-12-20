# -*- coding: utf-8 -*-
"""
gen_seed_level50_sets.py — gera www/umbra_api/scripts/seed_level50_class_sets.sql.

Equipamentos nível 50 (lendários) por classe, em 4 conjuntos (Ofensivo, Defensivo, PvP, PvE):
  - armadura: elmo, peitoral, luvas, calça, botas;
  - acessórios: colar, brinco, anel, bracelete, cinto.
Mais um NPC vendedor por classe com todas as peças daquela classe.

Uso: python scripts_main/gen_seed_level50_sets.py   (reescreve o .sql; o .sql é idempotente e
também atualiza stats/descrição se o item já existir: dá para rebalancear e rodar de novo).

Balanceamento (ver combat_formula_settings):
  - crítico/duplo usam pontos com retorno decrescente (K=400), acerto/esquiva K=300, defesa K=3000
    contra atacante nível 50 -> os totais abaixo ficam em ~20-35% de efeito com o conjunto inteiro;
  - o refino soma round(valor x mult - valor) em TODOS os atributos (até x1,6 no +12). Os atributos
    que já são % (roubo de vida, resistência a CC, cura, duração de buff, movimento) ficam baixos por
    peça para o +12 do conjunto inteiro continuar razoável (ex.: CC resist 32 -> 51% no +12);
  - redução de dano só existe como % nos BÔNUS de conjunto (não cresce no refino). A redução fixa por
    golpe que o Bastião tinha quase zerava golpes fracos no +12;
  - conferir com: python scripts_main/sim_balance_level50.py (índice alvo 0,8-1,5 contra o Gladiador).

As chaves de atributo são as canônicas (attack, defense...): o cliente, o PHP e o Manager só leem
estas. Com physical_attack/physical_defense a defesa física sumia do tooltip.

Também gera www/umbra_api/scripts/seed_item_sets_level50.sql (conjuntos, peças e bônus; requer
add_item_sets.sql). As armas ficam em gen_seed_level50_weapons.py.
"""
import json
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "www", "umbra_api", "scripts", "seed_level50_class_sets.sql")
OUT_SETS = os.path.join(ROOT, "www", "umbra_api", "scripts", "seed_item_sets_level50.sql")

LEVEL = 50

# class_id, nome no banco, rótulo pt-BR, tipo de dano, atributo principal, secundário
CLASSES = [
    (1, "Barbarian", "Bárbaro", "PHYSICAL", "strength", "vitality"),
    (2, "Templar", "Templário", "PHYSICAL", "vitality", "strength"),
    (3, "DarkMage", "Mago Sombrio", "MAGIC", "intelligence", "luck"),
    (4, "Alchemist", "Alquimista", "MAGIC", "intelligence", "vitality"),
    (5, "Assassin", "Assassino", "PHYSICAL", "dexterity", "luck"),
    (6, "Martial", "Marcial", "PHYSICAL", "dexterity", "strength"),
]

# Conjuntos: chave, nome pt-BR (vai no item), perfil
SETS = [
    ("offense", "da Fúria", "Ofensivo"),
    ("defense", "do Bastião", "Defensivo"),
    ("pvp", "do Gladiador", "PvP"),
    ("pve", "do Caçador", "PvE"),
]

ARMOR_SLOTS = [  # equipment_slot, subtype, nome, peso
    ("head", "helmet", "Elmo", 3.0),
    ("chest", "chest", "Peitoral", 6.0),
    ("hands", "gloves", "Luvas", 2.0),
    ("legs", "pants", "Calça", 4.0),
    ("feet", "boots", "Botas", 2.5),
]
ACC_SLOTS = [
    ("necklace", "necklace", "Colar", 0.2),
    ("earring", "earring", "Brinco", 0.1),
    ("ring", "ring", "Anel", 0.1),
    ("bracelet", "bracelet", "Bracelete", 0.2),
    ("belt", "belt", "Cinto", 0.5),
]

# Totais do conjunto inteiro (5 peças) em +0. "ATK" = attack ou magic_attack pela classe;
# "PRI"/"SEC" = atributo principal/secundário da classe.
ARMOR_TOTALS = {
    "offense": {"ATK": 540, "PRI": 110, "SEC": 50, "critical": 150, "double_attack_rate": 110,
                "accuracy": 120, "defense": 1400, "magic_defense": 1200,
                "health_bonus": 2600, "mana_bonus": 600, "movement": 3},
    "defense": {"ATK": 260, "PRI": 70, "vitality": 100, "defense": 1900, "magic_defense": 1700,
                "health_bonus": 3700, "mana_bonus": 600, "resistance": 130,
                "double_attack_resistance": 110, "all_resistance": 8},
    "pvp": {"ATK": 440, "PRI": 90, "SEC": 40, "defense": 1500, "magic_defense": 1300,
            "health_bonus": 3000, "mana_bonus": 600, "resistance": 170, "double_attack_resistance": 130,
            "dodge": 80, "ignore_dodge": 10, "stun_resist": 20, "silence_resist": 20, "root_resist": 20,
            "slow_resist": 20, "movement": 6, "pvp_damage": 6},
    "pve": {"ATK": 530, "PRI": 100, "SEC": 40, "defense": 1450, "magic_defense": 1200,
            "health_bonus": 2900, "mana_bonus": 1000, "accuracy": 160, "critical": 110, "lifesteal": 3, "pve_damage": 14,
            "healing_bonus": 10, "buff_duration": 15, "movement": 4},
}
ACC_TOTALS = {
    "offense": {"ATK": 330, "PRI": 70, "critical": 110, "double_attack_rate": 80, "accuracy": 80,
                "health_bonus": 900, "defense": 200, "magic_defense": 200},
    "defense": {"ATK": 120, "PRI": 30, "vitality": 60, "defense": 420, "magic_defense": 420,
                "health_bonus": 1500, "resistance": 90, "double_attack_resistance": 70},
    "pvp": {"ATK": 260, "PRI": 50, "health_bonus": 1200, "defense": 250, "magic_defense": 250,
            "resistance": 100, "double_attack_resistance": 80,
            "stun_resist": 12, "silence_resist": 12, "root_resist": 12, "slow_resist": 12,
            "ignore_dodge": 8, "lifesteal": 2},
    "pve": {"ATK": 290, "PRI": 60, "health_bonus": 1100, "mana_bonus": 600, "accuracy": 100,
            "defense": 200, "magic_defense": 200, "healing_bonus": 10, "buff_duration": 10},
}

CC_RESIST = ("stun_resist", "silence_resist", "root_resist", "slow_resist")
CC_CHANCE = ("stun_chance", "silence_chance", "root_chance", "slow_chance")

VFX_FREE = "/Game/Free_Spells/VFX_Niagara/"
VFX_MEGA = "/Game/sA_Megapack_v1/"


def vfx(folder, name):
    return f"{folder}{name}.{name}"


def set_bonuses(cls, theme, kind):
    """
    Bônus do conjunto. Campos: pieces, stats (flat), percent (% no valor final) e, nos ativados:
    trigger, chance (%), cooldown (ms), effect, target, percent_value/flat_value, stat, radius (uu),
    duration (ms), tick (ms), only_vs, threshold (% de vida), element, vfx, vfx_scale, text.
    """
    magic = cls[3] == "MAGIC"
    atk = "magic_attack" if magic else "attack"
    label = "ataque mágico" if magic else "ataque físico"
    if kind == "armor":
        return {
            "offense": [
                {"pieces": 2, "stats": {"critical": 60}, "text": "+60 de crítico"},
                {"pieces": 4, "percent": {atk: 6}, "text": f"+6% de {label}"},
                {"pieces": 6, "trigger": "ON_HIT", "chance": 12, "cooldown": 6000, "effect": "DAMAGE",
                 "target": "AREA", "percent_value": 120, "radius": 350,
                 "vfx": vfx(VFX_FREE, "NS_Free_Spells_Explosion"),
                 "text": f"Ao acertar, 12% de chance de explodir e causar 120% do {label} em área (recarga 6 s)"},
            ],
            "defense": [
                {"pieces": 2, "percent": {"health_bonus": 6}, "text": "+6% de vida máxima"},
                {"pieces": 4, "stats": {**{k: 15 for k in CC_RESIST}, "damage_reduction_percent": 5},
                 "text": "+15% de resistência a todo controle e 5% menos dano recebido"},
                {"pieces": 6, "trigger": "ON_HIT_TAKEN", "chance": 10, "cooldown": 20000, "effect": "STUN",
                 "target": "TARGET", "duration": 1000, "vfx": vfx(VFX_FREE, "NS_Free_Spells_Shockwave"),
                 "text": "Ao ser atingido, 10% de chance de atordoar o atacante por 1 s (recarga 20 s)"},
            ],
            "pvp": [
                {"pieces": 2, "stats": {k: 10 for k in CC_RESIST}, "text": "+10% de resistência a todo controle"},
                {"pieces": 4, "stats": {"pvp_defense": 8}, "text": "8% menos dano recebido de jogadores"},
                # Magos silenciam; as classes físicas atordoam.
                {"pieces": 6, "trigger": "ON_HIT", "chance": 8, "cooldown": 20000,
                 "effect": "SILENCE" if magic else "STUN", "target": "TARGET",
                 "duration": 1800 if magic else 1200,
                 "vfx": vfx(VFX_FREE, "NS_Free_Spells_Aura_Soul" if magic else "NS_Free_Spells_Aura_Lightning"),
                 "text": "Ao acertar, 8% de chance de " + ("silenciar o alvo por 1,8 s" if magic
                                                          else "atordoar o alvo por 1,2 s") + " (recarga 20 s)"},
            ],
            "pve": [
                {"pieces": 2, "stats": {"accuracy": 60}, "text": "+60 de precisão"},
                {"pieces": 4, "stats": {"pve_damage": 15}, "text": "+15% de dano contra monstros"},
                {"pieces": 6, "trigger": "ON_HIT", "chance": 12, "cooldown": 10000, "effect": "DOT",
                 "target": "AREA", "percent_value": 30, "radius": 350, "duration": 4000, "tick": 1000,
                 "only_vs": "NPC", "element": 5, "vfx": vfx("/Game/Niagara_Effects/", "NS_Poison"),
                 "text": f"Ao acertar, 12% de chance de envenenar os monstros em volta: 30% do {label} "
                         "por segundo durante 4 s (recarga 10 s)"},
            ],
        }[theme]
    return {
        "offense": [
            {"pieces": 2, "stats": {"double_attack_rate": 50}, "text": "+50 de ataque duplo"},
            {"pieces": 4, "percent": {atk: 4}, "text": f"+4% de {label}"},
            {"pieces": 5, "trigger": "ON_CRIT", "chance": 20, "cooldown": 15000, "effect": "BUFF_STAT",
             "target": "SELF", "stat": atk, "percent_value": 15, "duration": 5000,
             "vfx": vfx(VFX_FREE, "NS_Free_Spells_Buff_Fire"),
             "text": f"Ao causar crítico, 20% de chance de ganhar +15% de {label} por 5 s (recarga 15 s)"},
        ],
        "defense": [
            {"pieces": 2, "percent": {"defense": 8, "magic_defense": 8}, "text": "+8% das duas defesas"},
            {"pieces": 4, "stats": {"healing_bonus": 10}, "text": "+10% nas curas"},
            {"pieces": 5, "trigger": "ON_LOW_HEALTH", "chance": 100, "cooldown": 60000, "threshold": 35,
             "effect": "SHIELD", "target": "SELF", "percent_value": 15, "duration": 8000,
             "vfx": vfx(VFX_MEGA + "sA_PickupSet_1/Fx/NiagaraSystems/", "NS_Shield"),
             "text": "Com menos de 35% de vida, ganha um escudo de 15% da vida máxima por 8 s (recarga 60 s)"},
        ],
        "pvp": [
            {"pieces": 2, "stats": {k: 5 for k in CC_CHANCE}, "text": "+5% de chance de causar controle"},
            {"pieces": 4, "stats": {"ignore_dodge": 10}, "text": "Ignora 10% da esquiva do alvo"},
            {"pieces": 5, "trigger": "ON_CC_TAKEN", "chance": 35, "cooldown": 30000, "effect": "CLEANSE",
             "target": "SELF", "vfx": vfx(VFX_FREE, "NS_Free_Spells_Buff_Air"),
             "text": "Ao sofrer controle, 35% de chance de se livrar dele na hora (recarga 30 s)"},
        ],
        "pve": [
            {"pieces": 2, "stats": {"lifesteal": 3}, "text": "+3% de roubo de vida"},
            {"pieces": 4, "stats": {"all_resistance": 5}, "text": "+5% de resistência a todos os elementos"},
            {"pieces": 5, "trigger": "ON_HIT", "chance": 10, "cooldown": 12000, "effect": "RESTORE",
             "target": "SELF", "percent_value": 4, "vfx": vfx(VFX_FREE, "NS_Free_Spells_Buff_Healing"),
             "text": "Ao acertar, 10% de chance de recuperar 4% da vida e da mana (recarga 12 s)"},
        ],
    }[theme]


# Ajustes por classe (multiplica o total do atributo, depois de trocar ATK/PRI/SEC).
CLASS_TWEAKS = {
    "Barbarian": {"health_bonus": 1.15, "double_attack_rate": 1.1},
    "Templar": {"defense": 1.1, "magic_defense": 1.1, "health_bonus": 1.1, "critical": 0.8},
    "DarkMage": {"mana_bonus": 1.6, "magic_defense": 1.15, "defense": 1.15, "health_bonus": 1.2, "double_attack_rate": 0.8,
                 "critical": 1.2},
    "Alchemist": {"mana_bonus": 1.5, "defense": 1.1, "health_bonus": 1.05, "healing_bonus": 2.0, "buff_duration": 1.5, "double_attack_rate": 0.6},
    "Assassin": {"critical": 1.4, "double_attack_rate": 0.6, "dodge": 1.4, "health_bonus": 0.9},
    "Martial": {"double_attack_rate": 1.4, "critical": 0.8, "dodge": 1.2},
}

# Distribuição por peça: grupos de atributo -> pesos por slot (somam 1).
ARMOR_WEIGHTS = {
    "offense": {"head": .20, "chest": .15, "hands": .35, "legs": .15, "feet": .15},
    "body": {"head": .18, "chest": .30, "hands": .12, "legs": .25, "feet": .15},
    "attr": {"head": .18, "chest": .28, "hands": .16, "legs": .22, "feet": .16},
    "dodge": {"head": .10, "chest": .15, "hands": .15, "legs": .25, "feet": .35},
    "cc": {"head": .30, "chest": .20, "hands": .15, "legs": .20, "feet": .15},
    "feet": {"feet": 1.0},
    "pct": {"chest": .40, "hands": .30, "head": .30},
}
ACC_WEIGHTS = {
    "offense": {"ring": .30, "earring": .25, "necklace": .20, "bracelet": .15, "belt": .10},
    "body": {"belt": .30, "necklace": .25, "bracelet": .20, "ring": .10, "earring": .15},
    "attr": {"necklace": .25, "ring": .20, "earring": .18, "bracelet": .17, "belt": .20},
    "dodge": {"belt": .5, "bracelet": .5},
    "cc": {"necklace": .30, "earring": .25, "bracelet": .20, "ring": .10, "belt": .15},
    "feet": {"belt": 1.0},
    "pct": {"ring": .40, "necklace": .30, "bracelet": .30},
}
STAT_GROUP = {
    "attack": "offense", "magic_attack": "offense", "critical": "offense",
    "double_attack_rate": "offense", "accuracy": "offense", "ignore_dodge": "offense",
    "defense": "body", "magic_defense": "body", "health_bonus": "body", "mana_bonus": "body",
    "damage_reduction": "body", "resistance": "body", "double_attack_resistance": "body",
    "all_resistance": "body",
    "strength": "attr", "dexterity": "attr", "intelligence": "attr", "vitality": "attr", "luck": "attr",
    "dodge": "dodge",
    "stun_resist": "cc", "silence_resist": "cc", "root_resist": "cc", "slow_resist": "cc",
    "movement": "feet",
    "pvp_damage": "pct", "pve_damage": "pct", "lifesteal": "pct", "healing_bonus": "pct", "buff_duration": "pct",
}

ARMOR_PRICE = 50000
ACC_PRICE = 40000


def resolve_totals(totals, cls, tweaks=True):
    _, cname, _, dmg, pri, sec = cls
    out = {}
    for key, val in totals.items():
        real = {"ATK": "attack" if dmg == "PHYSICAL" else "magic_attack", "PRI": pri, "SEC": sec}.get(key, key)
        out[real] = out.get(real, 0) + val
    for key, mult in (CLASS_TWEAKS.get(cname, {}) if tweaks else {}).items():
        if key in out:
            out[key] = out[key] * mult
    return out


def split(totals, slots, weights):
    """Divide cada total pelas peças; arredonda e joga a sobra na peça de maior peso (soma exata)."""
    per = {s[0]: {} for s in slots}
    for stat, total in totals.items():
        w = weights[STAT_GROUP[stat]]
        total = int(round(total))
        if total <= 0:
            continue
        parts = {slot: int(total * w.get(slot, 0)) for slot, *_ in slots}
        rest = total - sum(parts.values())
        best = max(w, key=w.get)
        parts[best] += rest
        for slot, v in parts.items():
            if v > 0:
                per[slot][stat] = v
    return per


def sql_str(s):
    return "'" + s.replace("\\", "\\\\").replace("'", "''") + "'"


def item_sql(name, desc, subtype, class_id, slot, stats, weight, value):
    stats_json = json.dumps(stats, ensure_ascii=False, sort_keys=True)
    cols = ("item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, "
            "equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, "
            "item_category")
    return (
        f"INSERT INTO item_templates ({cols})\n"
        f"SELECT {sql_str(name)}, {sql_str(desc)}, 'armor', {sql_str(subtype)}, CAST('[{class_id}]' AS JSON), 1,\n"
        f"       {sql_str(slot)}, {LEVEL}, CAST({sql_str(stats_json)} AS JSON), 'legendary', {value}, {weight}, 1, 1, 'equipment'\n"
        f"FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = {sql_str(name)});\n"
        f"UPDATE item_templates SET item_description = {sql_str(desc)}, stats_json = CAST({sql_str(stats_json)} AS JSON),\n"
        f"       allowed_class_ids = CAST('[{class_id}]' AS JSON), required_level = {LEVEL}, rarity = 'legendary',\n"
        f"       equipment_slot = {sql_str(slot)}, can_be_refined = 1\n"
        f"WHERE item_name = {sql_str(name)};\n"
    )


def bonus_sql(bonus):
    """INSERT de item_set_bonuses para o conjunto em @set."""
    def js(d):
        return f"CAST({sql_str(json.dumps(d, sort_keys=True))} AS JSON)" if d else "NULL"

    def st(v):
        return sql_str(v) if v else "NULL"

    g = bonus.get
    values = [
        "@set", str(bonus["pieces"]), js(g("stats")), js(g("percent")), sql_str(bonus["text"]),
        sql_str(g("trigger", "NONE")), str(g("chance", 0)), str(g("cooldown", 0)), str(g("threshold", 35)),
        sql_str(g("effect", "NONE")), sql_str(g("target", "TARGET")), sql_str(g("only_vs", "ANY")), st(g("stat")),
        str(g("flat_value", 0)), str(g("percent_value", 0)), str(g("radius", 0)), str(g("duration", 0)),
        str(g("tick", 1000)), str(g("element", 1)), st(g("vfx")), str(g("vfx_scale", 100)),
    ]
    return (
        "INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,\n"
        "  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,\n"
        "  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,\n"
        "  vfx_scale_percent)\n"
        f"SELECT {', '.join(values)} FROM DUAL WHERE @is_new = 1;\n")


def set_sql(key, name, class_id, kind, tags, bonuses):
    """Conjunto + peças (pela marca da descrição) + bônus. Bônus só entram quando o conjunto é novo."""
    likes = " OR ".join(f"item_description LIKE {sql_str('%[conjunto:' + t + ']%')}" for t in tags)
    return (
        f"\nSET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = {sql_str(key)});\n"
        f"INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ({sql_str(key)}, {sql_str(name)}, "
        f"{class_id}, {sql_str(kind)})\nON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);\n"
        f"SET @set := (SELECT set_id FROM item_sets WHERE set_key = {sql_str(key)});\n"
        "INSERT IGNORE INTO item_set_items (set_id, item_template_id)\n"
        f"SELECT @set, item_id FROM item_templates WHERE {likes};\n"
        + "".join(bonus_sql(b) for b in bonuses))


def write_sets_sql():
    import gen_seed_level50_weapons as weapons  # tardio: o módulo das armas importa este
    out = ["""-- seed_item_sets_level50.sql — conjuntos nível 50: peças e bônus (2/4/6 na armadura, 2/4/5 nos acessórios).
-- GERADO por scripts_main/gen_seed_level50_sets.py: não editar à mão; mudar o gerador e gerar de novo.
--
-- Por classe: 4 conjuntos de armadura (5 peças + a arma do tema), 4 de acessórios (5 peças) e 4 de arma
-- (1 peça: o efeito próprio de cada arma). Total: 6 x 12 = 72 conjuntos.
-- Idempotente: os BÔNUS só são criados junto com o conjunto. Rodar de novo completa peças que faltem e
-- NÃO desfaz o que foi mudado no Manager. Para voltar ao padrão, apague o conjunto em item_sets e rode.
-- Requer: add_item_sets.sql, seed_level50_class_sets.sql e seed_level50_class_weapons.sql.
SET NAMES utf8mb4;
START TRANSACTION;
"""]
    count = 0
    for cls in CLASSES:
        cid, cname, clabel = cls[0], cls[1], cls[2]
        low = cname.lower()
        out.append(f"\n-- ============================== {cname} ({clabel}) ==============================\n")
        for theme, set_name, _ in SETS:
            short = set_name.split(" ", 1)[1]
            out.append(set_sql(f"{theme}_{low}_armor", f"{short} ({clabel})", cid, "armor",
                               [f"{theme}_{low}_armadura", f"{theme}_{low}_arma"], set_bonuses(cls, theme, "armor")))
            out.append(set_sql(f"{theme}_{low}_accessory", f"Joias: {short} ({clabel})", cid, "accessory",
                               [f"{theme}_{low}_acessorios"], set_bonuses(cls, theme, "accessory")))
            weapon_label = weapons.weapon_name(cls, theme).rsplit(" (", 1)[0]
            out.append(set_sql(f"{theme}_{low}_weapon", weapon_label, cid, "weapon",
                               [f"{theme}_{low}_arma"], [weapons.weapon_effect(cls, theme)]))
            count += 3
    out.append("\nCOMMIT;\n")
    with open(OUT_SETS, "w", encoding="utf-8", newline="\n") as f:
        f.write("".join(out))
    print(f"gerado: {OUT_SETS} ({count} conjuntos)")


def main():
    out = []
    out.append("""-- seed_level50_class_sets.sql — equipamentos nível 50 por classe, em conjuntos, e um vendedor por classe.
-- GERADO por scripts_main/gen_seed_level50_sets.py: não editar à mão; mudar o gerador e gerar de novo.
--
-- Por classe (Barbarian, Templar, DarkMage, Alchemist, Assassin, Martial), 4 conjuntos lendários nível 50:
--   da Fúria (Ofensivo), do Bastião (Defensivo), do Gladiador (PvP), do Caçador (PvE);
--   armadura: Elmo, Peitoral, Luvas, Calça, Botas;  acessórios: Colar, Brinco, Anel, Bracelete, Cinto.
--   Total: 6 x 4 x 10 = 240 itens. Todos refináveis (can_be_refined = 1) e negociáveis.
-- Conjunto: a descrição traz a marca [conjunto:<set>_<classe>_<armadura|acessorios>]; é por ela que o
--   seed_item_sets_level50.sql liga cada peça ao conjunto (item_set_items).
-- Vendedores: 6 npc_templates "Arsenal Nv 50 (<Classe>)" com has_vendor = 1 (sem mesh: definir no
--   Manager), npc_vendors e npc_vendor_stock com as 40 peças da classe. Posicionar/spawnar pelo Manager.
--
-- Idempotente: insere o que falta e ATUALIZA stats/descrição/estoque do que já existe (pelo nome).
-- Requer: add_item_allowed_class_ids.sql, add_equipment_slot_belt.sql, tabelas npc_vendors/npc_vendor_stock.
SET NAMES utf8mb4;
START TRANSACTION;
""")
    for cls in CLASSES:
        class_id, cname, clabel = cls[0], cls[1], cls[2]
        stock = []
        out.append(f"\n-- ============================== {cname} ({clabel}) ==============================\n")
        for set_key, set_name, set_label in SETS:
            for kind, slots, totals, weights, price in (
                ("armadura", ARMOR_SLOTS, ARMOR_TOTALS, ARMOR_WEIGHTS, ARMOR_PRICE),
                ("acessorios", ACC_SLOTS, ACC_TOTALS, ACC_WEIGHTS, ACC_PRICE),
            ):
                per = split(resolve_totals(totals[set_key], cls), slots, weights)
                out.append(f"\n-- {cname}: conjunto {set_name} ({set_label}), {kind}\n")
                for idx, (slot, subtype, piece, weight) in enumerate(slots, start=1):
                    name = f"{piece} {set_name} ({cname})"
                    desc = (f"Conjunto {set_name.split(' ', 1)[1]} ({set_label}) de {clabel}, nível {LEVEL}. "
                            f"Peça {idx}/5 de {kind}. [conjunto:{set_key}_{cname.lower()}_{kind}]")
                    out.append(item_sql(name, desc, subtype, class_id, slot, per[slot], weight, price // 2))
                    stock.append((name, price))

        npc_name = f"Arsenal Nv 50 ({cname})"
        out.append(f"""
-- Vendedor de {cname}
INSERT INTO npc_templates (npc_name, level, max_health, max_mana, is_attackable, is_hostile, has_vendor,
                           has_quest_dialog, dialog_title, dialog_text, anim_states_json, interaction_radius)
SELECT {sql_str(npc_name)}, {LEVEL}, 1000, 100, 0, 0, 1, 1, {sql_str('Arsenal de ' + clabel)},
       {sql_str('Os conjuntos mais fortes para ' + clabel + ' de nível ' + str(LEVEL) + ': Fúria, Bastião, Gladiador e Caçador.')},
       CAST('{{"idle": "/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle", "walk": "/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd", "death_ms": 1500}}' AS JSON),
       300
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM npc_templates WHERE npc_name = {sql_str(npc_name)});
SET @tpl := (SELECT npc_template_id FROM npc_templates WHERE npc_name = {sql_str(npc_name)} ORDER BY npc_template_id LIMIT 1);
INSERT INTO npc_vendors (npc_template_id, vendor_display_name, sell_rate_percent)
SELECT @tpl, {sql_str(npc_name)}, 50 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM npc_vendors WHERE npc_template_id = @tpl);
SET @vendor := (SELECT vendor_id FROM npc_vendors WHERE npc_template_id = @tpl);
""")
        for order, (name, price) in enumerate(stock):
            out.append(
                "INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)\n"
                f"SELECT @vendor, item_id, {price}, -1, 1, {order}, 1 FROM item_templates WHERE item_name = {sql_str(name)}\n"
                f"ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;\n"
            )
    out.append("\nCOMMIT;\n")
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("".join(out))
    print(f"gerado: {OUT}")
    write_sets_sql()

    # Resumo do conjunto completo por classe (para conferir o balanceamento).
    for cls in CLASSES:
        for set_key, set_name, _ in SETS:
            a = resolve_totals(ARMOR_TOTALS[set_key], cls)
            b = resolve_totals(ACC_TOTALS[set_key], cls)
            tot = {k: int(round(a.get(k, 0) + b.get(k, 0))) for k in set(a) | set(b)}
            print(f"{cls[1]:9s} {set_name:14s} " + ", ".join(f"{k}={v}" for k, v in sorted(tot.items())))


if __name__ == "__main__":
    main()
