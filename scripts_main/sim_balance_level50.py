# -*- coding: utf-8 -*-
"""
sim_balance_level50.py — confere o balanceamento dos conjuntos nível 50 sem subir o jogo.

Usa os MESMOS dados dos geradores (totais das peças, armas e bônus de conjunto) e as fórmulas de
CombatFormulas/CombatCalculator com os valores padrão. Cada conjunto completo (armadura + arma +
acessórios do mesmo tema) luta só com ataque básico contra o Gladiador das 6 classes.

  índice = tempo que aguenta ÷ tempo que leva para matar (1,00 = empata com o Gladiador médio).

Os efeitos ativados entram pelo valor médio (chance, cooldown e duração). É uma régua para comparar
conjuntos, não uma previsão de luta: skills, esquiva no dash, controle e posicionamento ficam de fora.

Uso: python scripts_main/sim_balance_level50.py
"""
import sys

sys.dont_write_bytecode = True
import gen_seed_level50_sets as G  # noqa: E402
import gen_seed_level50_weapons as W  # noqa: E402

# classes (banco): str, dex, int, vit, hp, atk fís, atk mág, def fís, def mág, crítico
BASE = {1: (20, 12, 8, 18, 150, 15, 2, 12, 5, 10), 2: (15, 10, 12, 20, 180, 10, 8, 15, 10, 8),
        3: (8, 10, 22, 10, 80, 3, 20, 5, 15, 15), 4: (10, 10, 18, 15, 120, 5, 15, 8, 12, 8),
        5: (12, 22, 10, 10, 100, 12, 5, 6, 4, 25), 6: (14, 18, 12, 16, 130, 10, 8, 10, 8, 12)}
BASIC = {1: (85, 800), 2: (82, 850), 3: (78, 900), 4: (80, 900), 5: (88, 700), 6: (84, 750)}
POINTS = (350, 140)  # 490 pontos do nível 50: 350 no principal, 140 no secundário
TARGET = (0.8, 1.5)
ITEMS = 11  # 5 armaduras + arma + 5 acessórios
REFINE_HP = {12: 2.5}  # % de HP por item (refinement_config.hp_bonus_pct)


def curve(x, k):
    x = max(0.0, x)
    return x / (x + k)


def build(cls, theme, refine, hp_pct=0.0):
    cid, _, _, dmg, pri, sec = cls
    keys = ("strength", "dexterity", "intelligence", "vitality", "health", "attack", "magic_attack",
            "defense", "magic_defense", "critical")
    s = {k: float(v) for k, v in zip(keys, BASE[cid])}
    s["health"] += 1000
    s["attack"] += 250
    s["magic_attack"] += 250
    s["defense"] += 150
    s["magic_defense"] += 150
    s[pri] += POINTS[0]
    s[sec] = s.get(sec, 0) + POINTS[1]

    def add(stats, mult=1.0):
        for k, v in stats.items():
            k = "health" if k == "health_bonus" else k
            s[k] = s.get(k, 0) + v * mult

    add(G.resolve_totals(G.ARMOR_TOTALS[theme], cls), refine)
    add(G.resolve_totals(G.ACC_TOTALS[theme], cls), refine)
    add(W.weapon_stats(cls, theme), refine)
    bonuses = (G.set_bonuses(cls, theme, "armor") + G.set_bonuses(cls, theme, "accessory")
               + [W.weapon_effect(cls, theme)])
    for b in bonuses:
        add(b.get("stats", {}))
    g = s.get
    s["attack"] += g("strength") // 5 * 2 + g("dexterity") // 10
    s["magic_attack"] += g("intelligence") // 5 * 2
    s["accuracy"] = g("accuracy", 0) + g("dexterity") // 5
    s["dodge"] = g("dodge", 0) + g("dexterity") // 10
    s["critical"] += g("strength") // 10 + g("intelligence") // 10
    s["resistance"] = g("resistance", 0) + g("vitality") // 5
    s["double_attack_rate"] = g("double_attack_rate", 0) + g("strength") // 10
    s["double_attack_resistance"] = g("double_attack_resistance", 0) + g("vitality") // 10
    s["health"] += g("vitality") // 10 * 30
    s["health"] *= 1 + hp_pct / 100
    for b in bonuses:
        for k, pct in b.get("percent", {}).items():
            k = "health" if k == "health_bonus" else k
            s[k] = s.get(k, 0) * (1 + pct / 100)
    s["mag"] = dmg == "MAGIC"
    s["atk"] = s["magic_attack" if s["mag"] else "attack"]
    s["cid"] = cid
    s["procs"] = [b for b in bonuses if b.get("trigger")]
    return s


def mitigation(a, d, pvp):
    g = d.get
    out = 1 - min(.75, curve(g("magic_defense" if a["mag"] else "defense", 0), 3000))
    out *= 1 - min(75, g("all_resistance", 0)) / 100
    out *= 1 - min(90, g("damage_reduction_percent", 0)) / 100
    if pvp:
        out *= .7 * (1 + a.get("pvp_damage", 0) / 100) * (1 - min(60, g("pvp_defense", 0)) / 100)
    else:
        out *= 1 + a.get("pve_damage", 0) / 100
    return out


def dps(a, d, pvp=True):
    """(dano por segundo, cura por segundo) do atacante, com os efeitos no valor médio."""
    g = d.get
    coef, cd = BASIC[a["cid"]]
    per_s = 1000 / cd
    dodge = g("dodge", 0) * (1 - min(100, a.get("ignore_dodge", 0)) / 100)
    hit = min(.95, max(.05, .8 + .15 * curve(a["accuracy"], 300) - .4 * curve(dodge, 300)))
    crit = min(.75, (.05 + .7 * curve(a["critical"], 400)) * (1 - curve(g("resistance", 0), 400)))
    dbl = .6 * curve(a["double_attack_rate"], 400) * (1 - curve(g("double_attack_resistance", 0), 400))
    mit = mitigation(a, d, pvp)
    atk, boost, proc, heal = a["atk"], 1.0, 0.0, 0.0
    for p in a["procs"]:
        if p.get("only_vs") == ("NPC" if pvp else "PLAYER"):
            continue
        rate = {"ON_HIT": per_s * hit, "ON_CRIT": per_s * hit * crit, "ON_HIT_TAKEN": 1.1}.get(p["trigger"], 0)
        chance = rate * p["chance"] / 100
        every = p["cooldown"] / 1000 + (1 / chance if chance > 0 else 1e9)
        sec = p.get("duration", 0) / 1000
        value = p.get("percent_value", 0) / 100
        if p["effect"] == "DAMAGE":
            proc += atk * value * mit * hit / every
        elif p["effect"] == "DOT":  # DOT não passa pela defesa
            proc += atk * value * max(1, p["duration"] // p.get("tick", 1000)) / every
        elif p["effect"] in ("HEAL", "RESTORE", "SHIELD"):
            heal += a["health"] * value / every
        elif p["effect"] == "BUFF_STAT" and p.get("stat") in ("attack", "magic_attack"):
            boost += value * min(1, sec / every)
    base = atk * boost * coef / 100 * (1 + .5 * crit) * mit * (1 + .8 * dbl) * hit * per_s
    total = base + proc
    return total, heal + total * a.get("lifesteal", 0) / 100


def index(me, foes):
    out = 0
    for f in foes:
        mine, my_heal = dps(me, f)
        his, his_heal = dps(f, me)
        kill = f["health"] / max(1, mine - his_heal)
        live = me["health"] / max(1, his - my_heal)
        out += live / kill
    return out / len(foes)


def main():
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    golem = {"defense": 3500, "magic_defense": 3500}
    bad = 0
    for level, refine in ((0, 1.0), (6, 1.3), (12, 1.6)):
        hp_pct = REFINE_HP.get(level, 0) * ITEMS
        print(f"\n== refino +{level} (HP +{hp_pct:g}%) ==")
        foes = [build(c, "pvp", refine, hp_pct) for c in G.CLASSES]
        for c in G.CLASSES:
            for theme, name, _ in G.SETS:
                s = build(c, theme, refine, hp_pct)
                idx = index(s, foes)
                kill = sum(f["health"] / dps(s, f)[0] for f in foes) / len(foes)
                flag = "" if TARGET[0] <= idx <= TARGET[1] else "  <<<"
                bad += bool(flag)
                print(f"{c[1]:9s} {name:13s} hp {s['health']:6.0f} atk {s['atk']:5.0f} def {s['defense']:5.0f}/"
                      f"{s['magic_defense']:5.0f} mata {kill:4.0f}s índice {idx:4.2f} "
                      f"monstro {dps(s, golem, False)[0]:5.0f}/s{flag}")
    print(f"\nfora da faixa {TARGET[0]}-{TARGET[1]}: {bad}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
