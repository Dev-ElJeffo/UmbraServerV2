# dungeon_layout.py — planta em grade (JSON) -> geometria de blocagem + SQL dos spawns.
#
# Python puro (sem unreal): o tools/ue/build_dungeon_blockout.py importa este módulo dentro do
# editor, e o mesmo arquivo gera o SQL fora dele. Uma planta só alimenta o level e o banco.
#
# Convenções (UE, cm): linha 0 da grade = norte = +X; coluna cresce para leste = +Y.
# origin_cell [col, row] = (0, 0) local do level. Yaw em graus (0 = +X / norte, 90 = +Y / leste).
#
# Uso:
#   python tools/dungeon/dungeon_layout.py tools/dungeon/vael_thorn_layout.json --check
#   python tools/dungeon/dungeon_layout.py tools/dungeon/vael_thorn_layout.json --sql \
#       www/umbra_api/scripts/seed_dungeon_vael_thorn_spawns.sql
# Guia: docs_main/GUIA_DUNGEON_VAEL_THORN_UE561.md
import json
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))


def load(path):
    with open(path, encoding='utf-8') as f:
        return json.load(f)


class Layout:
    def __init__(self, data):
        self.d = data
        self.cell = float(data['cell_cm'])
        self.grid = [list(r) for r in data['grid']]
        self.h = len(self.grid)
        self.w = len(self.grid[0])
        for i, r in enumerate(self.grid):
            if len(r) != self.w:
                raise ValueError('linha %d da grade com %d colunas (esperado %d)' % (i, len(r), self.w))
            for ch in r:
                if ch not in data['legend']:
                    raise ValueError('caractere %r fora da legenda (linha %d)' % (ch, i))
        self.ox, self.oy = data['origin_cell']
        self.t = float(data.get('wall_thickness', 40))
        self.wall_top = float(data.get('wall_top_z', 600))
        zs = [v['z'] for v in data['legend'].values() if 'z' in v]
        self.bottom = min(zs) - float(data.get('floor_slab', 50))

    # --- grade ---------------------------------------------------------
    def ch(self, c, r):
        if 0 <= r < self.h and 0 <= c < self.w:
            return self.grid[r][c]
        return '#'

    def info(self, c, r):
        return self.d['legend'][self.ch(c, r)]

    def solid(self, c, r):
        return bool(self.info(c, r).get('solid'))

    def stairs(self, c, r):
        return bool(self.info(c, r).get('stairs'))

    def center(self, c, r):
        return ((self.oy - r) * self.cell, (c - self.ox) * self.cell)

    def floor_z(self, c, r):
        """Altura do piso da célula. Escada: altura média dos degraus."""
        i = self.info(c, r)
        if 'z' in i:
            return float(i['z'])
        if i.get('stairs'):
            for run in self.stair_runs():
                if run['c0'] <= c <= run['c1'] and run['r0'] <= r <= run['r1']:
                    return (run['zn'] + run['zs']) / 2.0
        return 0.0

    # --- piso: retângulos gulosos por altura ---------------------------
    def floor_boxes(self):
        used = [[False] * self.w for _ in range(self.h)]
        boxes = []
        colors = self.d.get('colors', {})
        for r in range(self.h):
            for c in range(self.w):
                if used[r][c]:
                    continue
                i = self.info(c, r)
                if i.get('solid') or i.get('stairs'):
                    continue
                z = i['z']
                same = lambda cc, rr: (not used[rr][cc]) and self.info(cc, rr).get('z') == z \
                    and not self.info(cc, rr).get('solid') and not self.info(cc, rr).get('stairs')
                c1 = c
                while c1 + 1 < self.w and same(c1 + 1, r):
                    c1 += 1
                r1 = r
                while r1 + 1 < self.h and all(same(cc, r1 + 1) for cc in range(c, c1 + 1)):
                    r1 += 1
                for rr in range(r, r1 + 1):
                    for cc in range(c, c1 + 1):
                        used[rr][cc] = True
                xn = (self.oy - r) * self.cell + self.cell / 2
                xs = (self.oy - r1) * self.cell - self.cell / 2
                yw = (c - self.ox) * self.cell - self.cell / 2
                ye = (c1 - self.ox) * self.cell + self.cell / 2
                kind = 'entry' if z >= 0 else ('dais' if z > -300 else 'floor')
                boxes.append(dict(kind='Floor', color=colors.get(kind), shape='cube', collision=True,
                                  center=((xn + xs) / 2, (yw + ye) / 2, (self.bottom + z) / 2),
                                  size=(xn - xs, ye - yw, z - self.bottom), yaw=0))
        return boxes

    # --- escadas: corridas verticais de '/' entre dois pisos -----------
    def stair_runs(self):
        if hasattr(self, '_runs'):
            return self._runs
        cols = {}
        for c in range(self.w):
            r = 0
            while r < self.h:
                if self.stairs(c, r):
                    r0 = r
                    while r + 1 < self.h and self.stairs(c, r + 1):
                        r += 1
                    n, s = self.info(c, r0 - 1), self.info(c, r + 1)
                    if 'z' not in n or 'z' not in s:
                        raise ValueError('escada na coluna %d sem piso ao norte e ao sul' % c)
                    cols[c] = cols.get(c, []) + [(r0, r, float(n['z']), float(s['z']))]
                r += 1
        runs = []
        for c in sorted(cols):
            for (r0, r1, zn, zs) in cols[c]:
                prev = next((x for x in runs if x['c1'] == c - 1
                             and (x['r0'], x['r1'], x['zn'], x['zs']) == (r0, r1, zn, zs)), None)
                if prev:
                    prev['c1'] = c
                else:
                    runs.append(dict(c0=c, c1=c, r0=r0, r1=r1, zn=zn, zs=zs))
        self._runs = runs
        return runs

    def stair_boxes(self):
        boxes = []
        step_max = float(self.d.get('max_step_cm', 37.5))
        color = self.d.get('colors', {}).get('stairs')
        for run in self.stair_runs():
            xn = (self.oy - run['r0']) * self.cell + self.cell / 2
            xs = (self.oy - run['r1']) * self.cell - self.cell / 2
            yw = (run['c0'] - self.ox) * self.cell - self.cell / 2
            ye = (run['c1'] - self.ox) * self.cell + self.cell / 2
            dz = run['zn'] - run['zs']
            n = max(1, int(math.ceil(abs(dz) / step_max - 1e-6)))
            depth = (xn - xs) / n
            for i in range(n):
                top = run['zs'] + (i + 1) * dz / n if dz > 0 else run['zs'] + i * dz / n
                if dz < 0 and i == n - 1:
                    top = max(top, run['zn'])
                x0 = xs + i * depth
                boxes.append(dict(kind='Stairs', color=color, shape='cube', collision=True,
                                  center=(x0 + depth / 2, (yw + ye) / 2, (self.bottom + top) / 2),
                                  size=(depth, ye - yw, top - self.bottom), yaw=0))
        return boxes

    # --- paredes: bordas piso|sólido, emendadas -------------------------
    def wall_boxes(self):
        t, cs = self.t, self.cell
        color = self.d.get('colors', {}).get('wall')
        # Cantos sem faces no mesmo plano (z-fighting):
        # - externo: a N/S fecha o quadrado do canto (+2 cm além da L/O); a L/O entra meia espessura na N/S;
        # - interno (corredor saindo de salão): a N/S passa 2 cm; a L/O recua meia espessura para dentro da N/S;
        # - a L/O tem topo 2 cm mais baixo e base 2 cm mais funda que a N/S.
        ns_ext = {True: t + 2.0, False: 2.0}
        ew_ext = {True: t / 2.0, False: -t / 2.0}
        ns_bot, ew_bot = self.bottom - 10.0, self.bottom - 12.0
        ns_top, ew_top = self.wall_top, self.wall_top - 2.0
        floor = lambda c, r: not self.solid(c, r)
        boxes = []
        # Norte/Sul: linha em X constante, corre em colunas.
        for r in range(self.h):
            for dr, sign in ((-1, 1), (1, -1)):
                c = 0
                while c < self.w:
                    if floor(c, r) and self.solid(c, r + dr):
                        c0 = c
                        while c + 1 < self.w and floor(c + 1, r) and self.solid(c + 1, r + dr):
                            c += 1
                        ext0 = ns_ext[self.solid(c0 - 1, r)]
                        ext1 = ns_ext[self.solid(c + 1, r)]
                        y0 = (c0 - self.ox) * cs - cs / 2 - ext0
                        y1 = (c - self.ox) * cs + cs / 2 + ext1
                        xe = (self.oy - r) * cs + sign * cs / 2
                        boxes.append(dict(kind='Wall', color=color, shape='cube', collision=True,
                                          center=(xe + sign * t / 2, (y0 + y1) / 2, (ns_bot + ns_top) / 2),
                                          size=(t, y1 - y0, ns_top - ns_bot), yaw=0))
                    c += 1
        # Leste/Oeste: linha em Y constante, corre em linhas.
        for c in range(self.w):
            for dc, sign in ((1, 1), (-1, -1)):
                r = 0
                while r < self.h:
                    if floor(c, r) and self.solid(c + dc, r):
                        r0 = r
                        while r + 1 < self.h and floor(c, r + 1) and self.solid(c + dc, r + 1):
                            r += 1
                        ext0 = ew_ext[self.solid(c, r0 - 1)]
                        ext1 = ew_ext[self.solid(c, r + 1)]
                        x0 = (self.oy - r) * cs - cs / 2 - ext1
                        x1 = (self.oy - r0) * cs + cs / 2 + ext0
                        ye = (c - self.ox) * cs + sign * cs / 2
                        boxes.append(dict(kind='Wall', color=color, shape='cube', collision=True,
                                          center=((x0 + x1) / 2, ye + sign * t / 2, (ew_bot + ew_top) / 2),
                                          size=(x1 - x0, t, ew_top - ew_bot), yaw=0))
                    r += 1
        return boxes

    # --- adereços ------------------------------------------------------
    def prop_boxes(self):
        boxes = []
        props = self.d.get('props', {})
        for r in range(self.h):
            for c in range(self.w):
                name = self.info(c, r).get('prop')
                if not name:
                    continue
                p = props[name]
                z = self.floor_z(c, r)
                sx, sy, sz = p['size']
                if p.get('to_wall_top'):
                    sz = self.wall_top - z
                x, y = self.center(c, r)
                boxes.append(dict(kind=name.title().replace('_', ''), color=p.get('color'),
                                  shape=p.get('shape', 'cube'), collision=p.get('collision', True),
                                  center=(x, y, z + sz / 2), size=(sx, sy, sz), yaw=0))
        return boxes

    def all_boxes(self):
        return self.floor_boxes() + self.stair_boxes() + self.wall_boxes() + self.prop_boxes()

    # --- pontos --------------------------------------------------------
    def entry(self):
        e = self.d['entry']
        c, r = e['cell']
        x, y = self.center(c, r)
        return dict(x=x, y=y, z=self.floor_z(c, r) + float(e.get('z_above_floor', 150)), yaw=float(e.get('yaw', 0)))

    def spawns(self):
        out = []
        for i, s in enumerate(self.d.get('spawns', [])):
            c, r = s['cell']
            if self.solid(c, r):
                raise ValueError('spawn %d (%s) em célula sólida %s' % (i, s['key'], s['cell']))
            x, y = self.center(c, r)
            out.append(dict(index=i, key=s['key'], role=s.get('role', 'trash'), group=s.get('group', ''),
                            x=x, y=y, z=self.floor_z(c, r) + 50.0, yaw=float(s.get('yaw', 0))))
        return out

    def lights(self):
        out = []
        for l in self.d.get('lights', []):
            c, r = l['cell']
            x, y = self.center(c, r)
            out.append(dict(x=x, y=y, z=float(l['z']), intensity=float(l.get('intensity', 5000)),
                            radius=float(l.get('radius', 2000)), color=l.get('color', [1, 1, 1])))
        return out

    def bounds(self, pad=400.0):
        xs = [(self.oy - r) * self.cell for r in (0, self.h - 1)]
        ys = [(c - self.ox) * self.cell for c in (0, self.w - 1)]
        return dict(min=(min(xs) - pad, min(ys) - pad, self.bottom - 200.0),
                    max=(max(xs) + pad, max(ys) + pad, self.wall_top + 400.0))


# --- SQL dos spawns ------------------------------------------------------
def template_ids():
    """Mesma ordem/IDs do vael_thorn_roster.py (npc_templates 501..511)."""
    sys.path.insert(0, HERE)
    import vael_thorn_roster as R
    return {c['key']: R.ID_TPL + i for i, c in enumerate(R.CREATURES)}


def generate_sql(lay):
    ids = template_ids()
    code = lay.d['code']
    e = lay.entry()
    L = []
    w = L.append
    w('-- seed_dungeon_vael_thorn_spawns.sql — spawns do molde %s e entrada da instância.' % code)
    w('-- GERADO por tools/dungeon/dungeon_layout.py a partir de tools/dungeon/vael_thorn_layout.json.')
    w('-- Não editar à mão: mude a planta e gere de novo. Idempotente: apaga e recria os NPCs do molde.')
    w('-- Pré-requisito: seed_dungeon_vael_thorn.sql (templates 501..511 e o instance_template) e')
    w('-- add_npc_instances_pack_group.sql (E5: o group da planta vira o pack_group, que puxa o grupo junto).')
    w('-- Coordenadas LOCAIS do level (a zone soma a origem da cópia). Depois: reload_npcs/reload_instances.')
    w('SET NAMES utf8mb4;')
    w("SET @tpl := (SELECT instance_template_id FROM instance_templates WHERE code = '%s');" % code)
    w('UPDATE instance_templates SET entry_x = %.1f, entry_y = %.1f, entry_z = %.1f, entry_yaw = %.1f WHERE instance_template_id = @tpl;'
      % (e['x'], e['y'], e['z'], e['yaw']))
    w('DELETE FROM npc_instances WHERE instance_template_id = @tpl AND @tpl IS NOT NULL;')
    for s in lay.spawns():
        if s['key'] not in ids:
            raise ValueError('spawn com chave desconhecida: %s' % s['key'])
        tid = ids[s['key']]
        w('-- %s (%s, grupo %s)' % (s['key'], s['role'], s['group']))
        group = s['group'][:32]
        if group and not all(ch.isalnum() or ch == '_' for ch in group):
            raise ValueError('grupo inválido (use letras, números e _): %s' % group)
        pack = "'%s'" % group if group else 'NULL'
        w('INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, '
          'current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) '
          "SELECT %d, 0, %.1f, %.1f, %.1f, %.1f, %.1f, %.1f, %.1f, nt.max_health, nt.max_mana, 0, @tpl, '%s', %s "
          'FROM npc_templates nt WHERE nt.npc_template_id = %d AND @tpl IS NOT NULL;'
          % (tid, s['x'], s['y'], s['z'], s['yaw'], s['x'], s['y'], s['z'], s['role'], pack, tid))
    return '\n'.join(L) + '\n'


def main(argv):
    if len(argv) < 2:
        print(__doc__ or 'uso: dungeon_layout.py <layout.json> [--check] [--sql saida.sql]')
        return 1
    lay = Layout(load(argv[1]))
    if '--sql' in argv:
        out = argv[argv.index('--sql') + 1]
        with open(out, 'w', encoding='utf-8', newline='\n') as f:
            f.write(generate_sql(lay))
        print('SQL gravado em', out)
    boxes = lay.all_boxes()
    kinds = {}
    for b in boxes:
        kinds[b['kind']] = kinds.get(b['kind'], 0) + 1
    print('grade %dx%d, célula %.0f cm; caixas: %s' % (lay.w, lay.h, lay.cell, kinds))
    print('escadas:', [(r['c0'], r['c1'], r['r0'], r['r1'], r['zs'], r['zn']) for r in lay.stair_runs()])
    print('entrada:', lay.entry())
    print('spawns: %d; luzes: %d; bounds: %s' % (len(lay.spawns()), len(lay.lights()), lay.bounds()))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
