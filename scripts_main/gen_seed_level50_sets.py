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
    peça para o +12 do conjunto inteiro continuar razoável (ex.: CC resist 32 -> 51% no +12).
"""
import json
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "www", "umbra_api", "scripts", "seed_level50_class_sets.sql")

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

# Totais do conjunto inteiro (5 peças) em +0. "ATK" = physical_attack ou magic_attack pela classe;
# "PRI"/"SEC" = atributo principal/secundário da classe.
ARMOR_TOTALS = {
    "offense": {"ATK": 600, "PRI": 120, "SEC": 50, "critical": 160, "double_attack_rate": 120,
                "accuracy": 120, "physical_defense": 900, "magic_defense": 700,
                "health_bonus": 1500, "mana_bonus": 600, "movement": 3},
    "defense": {"ATK": 150, "PRI": 60, "vitality": 120, "physical_defense": 2400, "magic_defense": 2000,
                "health_bonus": 4500, "mana_bonus": 600, "damage_reduction": 100, "resistance": 150,
                "double_attack_resistance": 120, "all_resistance": 15},
    "pvp": {"ATK": 400, "PRI": 90, "SEC": 40, "physical_defense": 1500, "magic_defense": 1300,
            "health_bonus": 3000, "mana_bonus": 600, "resistance": 200, "double_attack_resistance": 150,
            "dodge": 120, "ignore_dodge": 10, "stun_resist": 20, "silence_resist": 20, "root_resist": 20,
            "slow_resist": 20, "movement": 6},
    "pve": {"ATK": 500, "PRI": 100, "SEC": 40, "physical_defense": 1300, "magic_defense": 1000,
            "health_bonus": 3200, "mana_bonus": 1000, "accuracy": 160, "critical": 100, "lifesteal": 6,
            "healing_bonus": 10, "buff_duration": 15, "all_resistance": 10, "movement": 4},
}
ACC_TOTALS = {
    "offense": {"ATK": 350, "PRI": 70, "critical": 120, "double_attack_rate": 80, "accuracy": 80,
                "health_bonus": 600},
    "defense": {"PRI": 30, "vitality": 70, "physical_defense": 500, "magic_defense": 500,
                "health_bonus": 2000, "damage_reduction": 60, "resistance": 100,
                "double_attack_resistance": 80, "all_resistance": 10},
    "pvp": {"ATK": 250, "PRI": 50, "health_bonus": 1200, "resistance": 120, "double_attack_resistance": 100,
            "stun_resist": 12, "silence_resist": 12, "root_resist": 12, "slow_resist": 12,
            "ignore_dodge": 8, "lifesteal": 2},
    "pve": {"ATK": 300, "PRI": 60, "health_bonus": 1200, "mana_bonus": 600, "accuracy": 100,
            "lifesteal": 4, "healing_bonus": 10, "buff_duration": 10, "all_resistance": 10},
}

# Ajustes por classe (multiplica o total do atributo, depois de trocar ATK/PRI/SEC).
CLASS_TWEAKS = {
    "Barbarian": {"health_bonus": 1.15, "double_attack_rate": 1.1},
    "Templar": {"physical_defense": 1.1, "magic_defense": 1.1, "health_bonus": 1.1, "critical": 0.8},
    "DarkMage": {"mana_bonus": 1.6, "magic_defense": 1.1, "health_bonus": 0.9, "double_attack_rate": 0.6,
                 "critical": 1.2},
    "Alchemist": {"mana_bonus": 1.5, "healing_bonus": 2.0, "buff_duration": 1.5, "double_attack_rate": 0.6},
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
    "physical_attack": "offense", "magic_attack": "offense", "critical": "offense",
    "double_attack_rate": "offense", "accuracy": "offense", "ignore_dodge": "offense",
    "physical_defense": "body", "magic_defense": "body", "health_bonus": "body", "mana_bonus": "body",
    "damage_reduction": "body", "resistance": "body", "double_attack_resistance": "body",
    "all_resistance": "body",
    "strength": "attr", "dexterity": "attr", "intelligence": "attr", "vitality": "attr", "luck": "attr",
    "dodge": "dodge",
    "stun_resist": "cc", "silence_resist": "cc", "root_resist": "cc", "slow_resist": "cc",
    "movement": "feet",
    "lifesteal": "pct", "healing_bonus": "pct", "buff_duration": "pct",
}

ARMOR_PRICE = 50000
ACC_PRICE = 40000


def resolve_totals(totals, cls):
    _, cname, _, dmg, pri, sec = cls
    out = {}
    for key, val in totals.items():
        real = {"ATK": "physical_attack" if dmg == "PHYSICAL" else "magic_attack", "PRI": pri, "SEC": sec}.get(key, key)
        out[real] = out.get(real, 0) + val
    for key, mult in CLASS_TWEAKS.get(cname, {}).items():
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


def main():
    out = []
    out.append("""-- seed_level50_class_sets.sql — equipamentos nível 50 por classe, em conjuntos, e um vendedor por classe.
-- GERADO por scripts_main/gen_seed_level50_sets.py: não editar à mão; mudar o gerador e gerar de novo.
--
-- Por classe (Barbarian, Templar, DarkMage, Alchemist, Assassin, Martial), 4 conjuntos lendários nível 50:
--   da Fúria (Ofensivo), do Bastião (Defensivo), do Gladiador (PvP), do Caçador (PvE);
--   armadura: Elmo, Peitoral, Luvas, Calça, Botas;  acessórios: Colar, Brinco, Anel, Bracelete, Cinto.
--   Total: 6 x 4 x 10 = 240 itens. Todos refináveis (can_be_refined = 1) e negociáveis.
-- Conjunto (sistema futuro): a descrição traz a marca [conjunto:<set>_<classe>_<armadura|acessorios>]
--   e o nome segue "<Peça> <conjunto> (<Classe>)": dá para montar a tabela de conjuntos a partir deles.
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

    # Resumo do conjunto completo por classe (para conferir o balanceamento).
    for cls in CLASSES:
        for set_key, set_name, _ in SETS:
            a = resolve_totals(ARMOR_TOTALS[set_key], cls)
            b = resolve_totals(ACC_TOTALS[set_key], cls)
            tot = {k: int(round(a.get(k, 0) + b.get(k, 0))) for k in set(a) | set(b)}
            print(f"{cls[1]:9s} {set_name:14s} " + ", ".join(f"{k}={v}" for k, v in sorted(tot.items())))


if __name__ == "__main__":
    main()
