# vael_thorn_roster.py — bestiário do Ossuário de Vael Thorn (dungeon nível 50) e gerador do SQL de seed.
#
# Uso:
#   python tools/dungeon/vael_thorn_roster.py            -> grava www/umbra_api/scripts/seed_dungeon_vael_thorn.sql
#   python tools/dungeon/vael_thorn_roster.py --table    -> só imprime a tabela de calibragem
#
# Plano: docs_main/PLANO_DUNGEON_VAEL_THORN_UE561.md. Fichas de aparência: docs_main/DUNGEON_VAEL_THORN_CRIATURAS.md.
#
# Calibragem: os números absolutos (HP, ATK, DEF...) NÃO são digitados. Cada criatura declara METAS:
#   ttk_s      tempo para UM jogador médio nível 50 equipado matá-la (s);
#   hit_pct    quanto do HP desse jogador o ataque básico tira por golpe (%);
#   skills     cada skill declara o % do HP que tira por acerto (a power_coef sai disso).
# O script converte com as mesmas fórmulas da zone (combat_formula_settings, GUIA_FORMULAS_COMBATE_UE561.md):
#   defesa   = DEF / (DEF + 500 + 50 × nível do atacante), teto 75%;
#   acerto   = 80% + 15% × A/(A+300) − 40% × E/(E+300), entre 5% e 95%;
#   crítico  = (5% + 70% × C/(C+400)) × (1 − R/(R+400)), dano crítico 1,5x.
# REF = média dos 60 bots nível 50 equipados (helper PHP get_character_info_data, medido em 2026-12-22).
# PLAYER_DPS_COEF = dano bruto por segundo do jogador ÷ ATK (básico + skills + escala de atributo).
# Ajuste depois do QA: se os mobs morrem rápido demais, suba PLAYER_DPS_COEF e rode de novo.
import json
import math
import os
import sys

REF = {
    'hp': 9669, 'atk': 1870, 'pdef': 2981, 'mdef': 2599,
    'acc': 155, 'dodge': 76, 'crit': 237, 'crit_res': 318, 'level': 50,
}
PLAYER_DPS_COEF = 1.8
# Vida dos inimigos da instância pelo tamanho do grupo (1, 2, 3, 4, 5 jogadores). As metas ttk_s são para 1
# jogador; com mais gente a vida sobe por esta curva (editável no Manager, aba Instâncias).
PARTY_HP_SCALE = '1.0,1.7,2.3,2.8,3.2'
F = {
    'def_k_base': 500, 'def_k_lvl': 50, 'def_cap': 0.75,
    'hit_base': 0.80, 'hit_acc': 0.15, 'hit_acc_k': 300, 'hit_dodge': 0.40, 'hit_dodge_k': 300,
    'crit_base': 0.05, 'crit_bonus': 0.70, 'crit_k': 400, 'crit_res_k': 400, 'crit_dmg': 1.5,
}

ID_TPL = 501    # npc_templates 501..511
ID_SKILL = 501  # npc_skills 501..
INSTANCE_CODE = 'VAEL_THORN'
MAP_PATH = '/Game/Maps/Instances/Lvl_Dng_VaelThorn.Lvl_Dng_VaelThorn'

# Malhas provisórias até os modelos novos chegarem (E7 troca pelo Manager ou rodando este script de novo).
PLACEHOLDER = {
    'humanoid': {
        'mesh': '/Game/Models/GoldPlateTemplar/GoldenPlateTemplarRIGGED.GoldenPlateTemplarRIGGED',
        'abp': '/Game/Characters/Mannequins/Anims/ABP_PlayerHumanoid.ABP_PlayerHumanoid_C',
        'anim': {
            'hits': ['/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_05.MM_Death_Front_05'],
            'walk': {'fwd': '/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd'},
            'death': '/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_01.MM_Death_Front_01',
            'attacks': ['/Game/Characters/Anims_/WukongManny/Attack_PrimaryA.Attack_PrimaryA'],
            'death_ms': 1500,
        },
    },
    'quadruped': {
        'mesh': '/Game/QuadrapedCreatures/Griffon/Meshes/SK_Griffon.SK_Griffon',
        'abp': '',  # vazio = modo de sequências do AUmbraNpcCharacter (quadrúpede não usa ABP)
        'anim': {
            'hits': ['/Game/QuadrapedCreatures/Griffon/Animations/ANIM_Griffon_FlyGetHitStationary.ANIM_Griffon_FlyGetHitStationary'],
            'idle': '/Game/QuadrapedCreatures/Griffon/Animations/ANIM_Griffon_Idle.ANIM_Griffon_Idle',
            'walk': {'fwd': '/Game/QuadrapedCreatures/Griffon/Animations/ANIM_Griffon_FlyNormal.ANIM_Griffon_FlyNormal'},
            'death': '/Game/QuadrapedCreatures/Griffon/Animations/ANIM_Griffon_Death.ANIM_Griffon_Death',
            'attacks': ['/Game/QuadrapedCreatures/Griffon/Animations/ANIM_Griffon_BiteAttack.ANIM_Griffon_BiteAttack'],
            'death_ms': 3000,
        },
    },
}

# Modelos definitivos (E7): umbra_enemy_rig.py + tools/ue/import_enemies.py. Chave -> (Nome do asset, peças por mão).
# Já saem no tamanho da cena do usuário, então mesh_scale = 1.0. Humanoides seguem com o ABP_PlayerHumanoid e as
# animações do Manequim; quadrúpedes ficam sem ABP e sem animação até o kit A_Quad_* (GUIA_RIG_INIMIGOS §3.2).
# Chave -> (Nome do asset, escala do Manequim no rig, peças por mão). A escala vem do relatório do umbra_enemy_rig
# (método scale estica os ossos; fit = 1.0) e entra no ajuste da arma para ela manter o tamanho da cena.
# Mão: (peça, pegada). Pegadas em HAND_FRAMES.
MODELS = {
    'sentinel': ('Sentinel', 1.0855, {'R': ('Weapon', 'blade'), 'L': ('Shield', 'shield')}),
    'archer': ('BoneArcher', 1.0357, {'L': ('Bow', 'bow')}),
    'acolyte': ('Acolyte', 1.0, {'R': ('Censer', 'blade')}),
    'ghoul': ('Ghoul', 1.0, {}),
    'bone_hound': ('BoneHound', 1.0, {}),
    'fallen_knight': ('FallenKnight', 1.1464, {'R': ('Greatsword', 'blade')}),
    'bone_weaver': ('BoneWeaver', 1.0, {'R': ('Staff', 'staff')}),
    'stitched_carcass': ('StitchedCarcass', 1.0, {}),
    'mordrek': ('Mordrek', 1.2904, {'R': ('Axe', 'blade')}),
    'grimfang': ('Grimfang', 1.0, {}),
    'vael_thorn': ('VaelThorn', 1.6338, {'R': ('Staff', 'staff')}),
}
# O cliente prende a arma nos sockets genéricos HandGrip_R/L do SK_Mannequin, que estão calibrados para as armas
# antigas dos guardas (HandGrip_R fica a ~1 m da mão, escala 1.125; HandGrip_L tem escala 0.25). Estes ajustes
# (*_hand_rel_*) levam a arma ao referencial dos sockets das classes (HandGrip_R_Templar / HandGrip_L_Templar /
# HandGrip_L_Assassin), onde a convenção das armas vale: pivô na pegada, +X do cabo para a cabeça.
# Calculados no editor: rel = [extra] * socket_classe * inverso(socket_genérico). staff/bow: +90° de pitch (em pé).
# (x, y, z, pitch, yaw, roll, escala base = 1 / escala do socket genérico)
HAND_FRAMES = {
    'blade': (-49.192, -2.259, 100.884, 74.566, -90.368, -8.569, 0.8889),
    'staff': (-49.192, -2.259, 100.884, 15.258, 98.517, -177.644, 0.8889),
    'shield': (-49.053, -2.122, 36.153, 62.575, 34.551, -51.019, 4.0),
    'bow': (-48.914, 5.481, 32.331, -20.562, 76.322, -21.002, 4.0),
}
# Kit quadrúpede (tools/blender/umbra_anim_quad.py + tools/ue/import_quad_anims.py): um conjunto por modelo em
# /Game/Enemies/<Nome>/Anims/A_<Nome>_<Clipe>. walk_speed/run_speed = cm/s em que a pata não escorrega (quad_kit.json
# de cada modelo); o cliente ajusta o play rate pela velocidade real. Ataques básicos em rodízio.
QUAD_KIT = {
    'BoneHound': (140, 366, ('Bite', 'Claw')),
    'StitchedCarcass': (169, 446, ('Bite', 'Maul')),
    'Grimfang': (232, 591, ('Bite', 'Claw', 'Maul')),
}
# Skill de quadrúpede -> clipe (cast_anim_path da npc_skills, no modelo do dono da skill).
QUAD_SKILL_CLIP = {
    'vt_hound_pounce': 'Pounce', 'vt_carcass_ram': 'Ram', 'vt_carcass_stomp': 'Stomp',
    'vt_savage_pounce': 'Pounce', 'vt_ossuary_howl': 'Howl', 'vt_bone_breath': 'Breath',
    'vt_pounce_chain': 'Pounce', 'vt_breath_sweep': 'Breath', 'vt_howl_wave': 'Howl',
}


def quad_clip(name, clip):
    return f'/Game/Enemies/{name}/Anims/A_{name}_{clip}.A_{name}_{clip}'


def quad_anim(name):
    walk, run, attacks = QUAD_KIT[name]
    return {'idle': quad_clip(name, 'Idle'), 'walk': {'fwd': quad_clip(name, 'Walk')},
            'run': {'fwd': quad_clip(name, 'Trot')}, 'attacks': [quad_clip(name, a) for a in attacks],
            'hits': [quad_clip(name, 'Hit')], 'death': quad_clip(name, 'Death'), 'death_ms': 1500,
            'spawn': quad_clip(name, 'Spawn'), 'walk_speed': walk, 'run_speed': run}


def visual(c):
    """Caminhos de malha, ABP, animação e armas do template (modelo definitivo se houver, senão provisório)."""
    ph = PLACEHOLDER[c['kind']]
    if c['key'] not in MODELS:
        return dict(skeletal_mesh_path=ph['mesh'], anim_blueprint_path=ph['abp'],
                    anim_states_json=json.dumps(ph['anim'], ensure_ascii=False),
                    mesh_scale=c.get('mesh_scale', 1.0), right_hand_mesh_path='', left_hand_mesh_path='')
    name, bone_k, hands = MODELS[c['key']]
    base = f'/Game/Enemies/{name}'
    anim = ph['anim'] if c['kind'] == 'humanoid' else quad_anim(name)
    row = dict(skeletal_mesh_path=f'{base}/SK_{name}.SK_{name}', anim_blueprint_path=ph['abp'],
               anim_states_json=json.dumps(anim, ensure_ascii=False), mesh_scale=1.0)
    for side, col in (('R', 'right'), ('L', 'left')):
        part, frame = hands.get(side, (None, None))
        x, y, z, pitch, yaw, roll, sc = HAND_FRAMES[frame] if frame else (0, 0, 0, 0, 0, 0, 1.0)
        row[f'{col}_hand_mesh_path'] = f'{base}/SM_{name}_{part}.SM_{name}_{part}' if part else ''
        row.update({f'{col}_hand_rel_x': x, f'{col}_hand_rel_y': y, f'{col}_hand_rel_z': z,
                    f'{col}_hand_rel_pitch': pitch, f'{col}_hand_rel_yaw': yaw, f'{col}_hand_rel_roll': roll,
                    f'{col}_hand_rel_scale': round(sc / bone_k, 4) if frame else 1.0})
    return row


# ---------------------------------------------------------------- skills
# aim: 0 alvo, 1 círculo no chão (no alvo), 2 círculo em volta do mob, 3 linha, 5 cone;
#      E6a: 4 investida (o mob avança pela linha), 6 projétil (para na parede), 7 salto (círculo no pouso).
# speed = uu/s da investida/salto/projétil (0 = padrão da zone); pierce = projétil atravessa;
# proj_vfx = Niagara do projétil (provisórios das classes até os VFX próprios da dungeon).
# pct = % do HP do jogador de referência por acerto (antes da defesa ser aplicada pelo script).
# fx  = efeitos extras (DOT em % do HP total ao longo da duração; o resto vai como está no effects_json).
SKILLS = {
    'vt_shield_bash': dict(name='Golpe de Escudo', aim=0, range=250, cast=600, cd=9000, pct=7,
                           fx=[{'type': 'STUN', 'duration_ms': 1000, 'chance_percent': 60}],
                           desc='Pancada de escudo; atordoa 1 s com 60% de chance.'),
    'vt_piercing_volley': dict(name='Rajada Perfurante', aim=3, range=1100, length=1100, width=160, cast=1100,
                               cd=11000, pct=14, desc='Linha longa na direção do alvo. Saia da linha.'),
    'vt_fetid_arrow': dict(name='Flecha Fétida', aim=6, range=1100, length=1100, width=100, speed=2000, cast=500,
                           cd=9000, pct=4, dot=dict(total_pct=6, duration=6000, tick=2000, element=5),
                           proj_vfx='/Game/VFX/Alchemist/NS_Alch_Acid_Bolt.NS_Alch_Acid_Bolt',
                           desc='Flecha envenenada (projétil): veneno por 6 s. Dá para desviar.'),
    'vt_crimson_curse': dict(name='Maldição Carmesim', aim=0, range=900, cast=800, cd=10000, pct=5, magic=True,
                             element=2, dot=dict(total_pct=8, duration=6000, tick=2000, element=2),
                             fx=[{'type': 'DEBUFF_STAT', 'duration_ms': 6000, 'target_stat': 'accuracy',
                                  'value_percent': -20}],
                             desc='Sombra que corrói: dano por 6 s e -20% de precisão.'),
    'vt_blood_rite': dict(name='Rito de Sangue', aim=1, range=900, radius=300, cast=1400, cd=14000, pct=16,
                          magic=True, element=2,
                          fx=[{'type': 'SLOW', 'duration_ms': 3000, 'value_percent': -30}],
                          desc='Círculo de sangue sob o alvo; desacelera quem ficar.'),
    'vt_rend': dict(name='Dilacerar', aim=0, range=220, cast=0, cd=8000, pct=5,
                    dot=dict(total_pct=6, duration=6000, tick=2000, element=1),
                    desc='Garras: sangramento por 6 s.'),
    'vt_hound_pounce': dict(name='Bote', aim=4, range=450, length=450, width=140, speed=1500, cast=500, cd=10000,
                            pct=8, fx=[{'type': 'STUN', 'duration_ms': 500, 'chance_percent': 30}],
                            desc='Bote curto: o cão avança pela linha.'),
    'vt_whirl_cleave': dict(name='Golpe Giratório', aim=5, range=330, length=330, angle=120, cast=900, cd=9000,
                            pct=22, fx=[{'type': 'SLOW', 'duration_ms': 3000, 'value_percent': -30}],
                            desc='Cone largo à frente do cavaleiro.'),
    'vt_order_charge': dict(name='Investida da Ordem', aim=4, range=700, length=700, width=200, speed=1800,
                            cast=1200, cd=15000, pct=20, fx=[{'type': 'KNOCKBACK', 'value_flat': 400}],
                            desc='O cavaleiro investe pela linha e empurra 4 m.'),
    'vt_bone_spikes': dict(name='Espinhos de Osso', aim=1, range=1000, radius=350, cast=1500, cd=12000, pct=25,
                           magic=True, fx=[{'type': 'SLOW', 'duration_ms': 3000, 'value_percent': -40}],
                           desc='Espinhos brotam do chão sob o alvo.'),
    'vt_bone_chain': dict(name='Corrente de Ossos', aim=3, range=1000, length=1000, width=150, cast=1000,
                          cd=16000, pct=10, magic=True, fx=[{'type': 'KNOCKBACK', 'value_flat': -800}],
                          desc='Corrente em linha que puxa até a tecelã.'),
    'vt_carcass_ram': dict(name='Arremetida', aim=4, range=900, length=900, width=260, speed=1400, cast=1500,
                           cd=14000, pct=26, fx=[{'type': 'KNOCKBACK', 'value_flat': 500}],
                           desc='A carcaça arremete pela linha larga; empurra 5 m.'),
    'vt_carcass_stomp': dict(name='Pisotear', aim=2, range=380, radius=380, cast=1200, cd=11000, pct=18,
                             fx=[{'type': 'STUN', 'duration_ms': 1000}],
                             desc='Círculo em volta da carcaça; atordoa 1 s.'),
    'vt_jailer_chains': dict(name='Correntes do Carcereiro', aim=3, range=1100, length=1100, width=180,
                             cast=1100, cd=13000, pct=12, fx=[{'type': 'KNOCKBACK', 'value_flat': -900}],
                             desc='Puxa quem estiver na linha até Mordrek.'),
    'vt_iron_cage': dict(name='Jaula de Ferro', aim=1, range=1000, radius=250, cast=1600, cd=16000, pct=15,
                         fx=[{'type': 'STUN', 'duration_ms': 2000}],
                         desc='Jaula cai sobre o alvo: atordoa 2 s.'),
    'vt_jailer_leap': dict(name='Salto do Carcereiro', aim=7, late=True, range=900, radius=300, speed=1400, cast=1000,
                           cd=16000, pct=18, fx=[{'type': 'STUN', 'duration_ms': 1000}],
                           desc='Mordrek salta no alvo; o círculo do pouso atordoa 1 s.'),
    'vt_ground_pound': dict(name='Pancada no Chão', aim=2, range=450, radius=450, cast=1800, cd=18000, pct=33,
                            desc='Círculo grande em volta do chefe. Saia dele.'),
    'vt_savage_pounce': dict(name='Bote Selvagem', aim=4, range=700, length=700, width=220, speed=1800, cast=900,
                             cd=10000, pct=18, fx=[{'type': 'KNOCKBACK', 'value_flat': 300}],
                             desc='Grimfang avança pela linha.'),
    'vt_ossuary_howl': dict(name='Uivo do Ossuário', aim=2, range=700, radius=700, cast=1400, cd=20000, pct=8,
                            fx=[{'type': 'SLOW', 'duration_ms': 4000, 'value_percent': -40},
                                {'type': 'DEBUFF_STAT', 'duration_ms': 6000, 'target_stat': 'accuracy',
                                 'value_percent': -25}],
                            desc='Uivo em área grande: lentidão e -25% de precisão.'),
    'vt_bone_breath': dict(name='Sopro de Ossada', aim=5, range=600, length=600, angle=70, cast=1600, cd=15000,
                           pct=30, magic=True, dot=dict(total_pct=8, duration=6000, tick=2000, element=2),
                           desc='Cone de estilhaços e pó de ossos.'),
    'vt_bone_lance': dict(name='Lança de Osso', aim=6, range=1400, length=1400, width=180, speed=1600, pierce=True,
                          cast=1300, cd=9000, pct=25, magic=True, element=2,
                          proj_vfx='/Game/VFX/Assassin/NS_Assn_ShadowKnife_Proj.NS_Assn_ShadowKnife_Proj',
                          desc='Projétil que atravessa o salão; para na parede.'),
    'vt_blood_circle': dict(name='Círculo de Sangue', aim=1, range=1200, radius=400, cast=1700, cd=13000,
                            pct=30, magic=True, element=2,
                            dot=dict(total_pct=10, duration=6000, tick=2000, element=2),
                            desc='Círculo sob o alvo; sangra quem não sair.'),
    'vt_bone_storm': dict(name='Tempestade de Ossos', aim=1, range=1400, radius=300, cast=1200, cd=6000,
                          pct=20, magic=True, desc='Fase 2+: círculos frequentes (aleatórios na E6).'),
    'vt_bone_prison': dict(name='Prisão de Ossos', aim=0, range=900, cast=1000, cd=18000, pct=10, magic=True,
                           fx=[{'type': 'STUN', 'duration_ms': 2500}], desc='Fase 3: prende o alvo 2,5 s.'),
    'vt_harvest': dict(name='Colheita', aim=2, range=900, radius=900, cast=2500, cd=25000, pct=40, magic=True,
                       element=2, fx=[{'type': 'KNOCKBACK', 'value_flat': -600}],
                       desc='Fase 3: 2,5 s de aviso; explode e puxa todos. Saia do círculo.'),
    # E6b: skills só de mecânica (dano/efeitos de cada acerto; a forma vem de npc_boss_phase_mechanics).
    'vt_chain_cross': dict(name='Cruz de Correntes', aim=0, late=True, range=1400, cast=0, cd=24000, pct=18,
                           desc='Mecânica (Mordrek, fase 2): correntes em cruz que giram. Fique entre elas.'),
    'vt_pounce_chain': dict(name='Caçada em Sequência', aim=0, late=True, range=1400, cast=0, cd=24000, pct=16,
                            fx=[{'type': 'KNOCKBACK', 'value_flat': 300}],
                            desc='Mecânica (Grimfang): salta em três jogadores seguidos.'),
    'vt_breath_sweep': dict(name='Sopro Giratório', aim=0, late=True, range=900, cast=0, cd=28000, pct=10,
                            magic=True, desc='Mecânica (Grimfang): cone de sopro que gira em volta dele.'),
    'vt_howl_wave': dict(name='Uivo em Ondas', aim=0, late=True, range=1800, cast=0, cd=30000, pct=9,
                         fx=[{'type': 'SLOW', 'duration_ms': 3000, 'value_percent': -30}],
                         desc='Mecânica (Grimfang, fase 2): anéis de uivo que se espalham.'),
    'vt_blood_ring': dict(name='Anel de Sangue', aim=0, late=True, range=1300, cast=0, cd=22000, pct=22,
                          magic=True, element=2, dot=dict(total_pct=6, duration=6000, tick=2000, element=2),
                          desc='Mecânica (Vael Thorn): anel de sangue; seguro colado nele ou longe.'),
    'vt_harvest_room': dict(name='Colheita das Almas', aim=0, late=True, range=1800, cast=0, cd=32000, pct=32,
                            magic=True, element=2,
                            desc='Mecânica (Vael Thorn, fase 3): o salão inteiro, menos a zona de luz.'),
}

# ---------------------------------------------------------------- criaturas
# role: trash/elite/boss/final_boss. kind: humanoid/quadruped (malha provisória e rig).
# def = (física, mágica). magic=True: ataca com magic_attack (o jogador defende com a DEF mágica).
CREATURES = [
    dict(key='sentinel', name='Sentinela de Ossos', kind='humanoid', role='trash', level=48, ttk_s=9, hit_pct=4.5,
         cd=1600, defense=(2200, 1400), acc=220, dodge=60, crit=150, move=320, chase=1.5, attack_range=220,
         collision=45, aggro=1400, skills=[('vt_shield_bash', 60)], exp=1200, gold=(40, 90),
         drops=[(7, 0.10, 1, 2), (52, 0.12, 1, 2)]),
    dict(key='archer', name='Arqueiro do Ossuário', kind='humanoid', role='trash', level=48, ttk_s=7, hit_pct=4.0,
         cd=1800, defense=(1500, 1200), acc=260, dodge=90, crit=200, move=320, chase=1.3, attack_range=1100,
         stop_range=900, kite=1.1, collision=45, aggro=1600,
         skills=[('vt_piercing_volley', 70), ('vt_fetid_arrow', 50)], exp=1200, gold=(40, 90),
         drops=[(9, 0.10, 1, 2), (52, 0.12, 1, 2)]),
    dict(key='acolyte', name='Acólito Carmesim', kind='humanoid', role='trash', level=49, ttk_s=7, hit_pct=4.0,
         cd=1800, magic=True, defense=(1200, 2000), acc=240, dodge=70, crit=150, move=300, chase=1.3,
         attack_range=900, stop_range=800, kite=1.0, collision=45, aggro=1500,
         skills=[('vt_crimson_curse', 70), ('vt_blood_rite', 60)], exp=1400, gold=(50, 110),
         drops=[(9, 0.15, 1, 2), (59, 0.05, 1, 1)]),
    dict(key='ghoul', name='Carniçal Faminto', kind='humanoid', role='trash', level=48, ttk_s=6, hit_pct=3.5,
         cd=1300, defense=(1400, 1400), acc=240, dodge=180, crit=220, move=380, chase=1.6, attack_range=200,
         collision=40, aggro=1300, skills=[('vt_rend', 60)], exp=900, gold=(25, 60), drops=[(7, 0.08, 1, 1)]),
    dict(key='bone_hound', name='Cão de Ossos', kind='quadruped', role='trash', level=48, ttk_s=6, hit_pct=3.0,
         cd=1500, defense=(1300, 1100), acc=240, dodge=150, crit=200, move=420, chase=1.7, attack_range=200,
         collision=55, aggro=1600, mesh_scale=0.3, skills=[('vt_hound_pounce', 60)], exp=800, gold=(20, 50),
         drops=[(52, 0.08, 1, 1)]),
    dict(key='fallen_knight', name='Cavaleiro da Ordem Caída', kind='humanoid', role='elite', level=50, ttk_s=22,
         hit_pct=8.0, cd=1800, defense=(3200, 2000), acc=280, dodge=60, crit=250, move=300, chase=1.4,
         attack_range=250, collision=55, aggro=1500, resist=40, mesh_scale=1.15,
         skills=[('vt_whirl_cleave', 80), ('vt_order_charge', 60)], exp=4000, gold=(150, 300),
         drops=[(8, 0.25, 1, 2), (53, 0.10, 1, 1), (59, 0.20, 1, 2)]),
    dict(key='bone_weaver', name='Tecelã de Ossos', kind='humanoid', role='elite', level=50, ttk_s=18, hit_pct=7.0,
         cd=1800, magic=True, defense=(1800, 3000), acc=280, dodge=80, crit=220, move=300, chase=1.3,
         attack_range=1000, stop_range=850, kite=1.1, collision=45, aggro=1600, resist=40,
         skills=[('vt_bone_spikes', 80), ('vt_bone_chain', 60)], exp=4000, gold=(150, 300),
         drops=[(8, 0.25, 1, 2), (53, 0.10, 1, 1), (60, 0.05, 1, 1)]),
    dict(key='stitched_carcass', name='Carcaça Costurada', kind='quadruped', role='elite', level=50, ttk_s=22,
         hit_pct=9.0, cd=1800, defense=(3000, 2400), acc=260, dodge=30, crit=200, move=280, chase=1.4,
         attack_range=320, collision=110, aggro=1500, resist=60, mesh_scale=0.8,
         skills=[('vt_carcass_ram', 70), ('vt_carcass_stomp', 70)], exp=5000, gold=(180, 350),
         drops=[(8, 0.30, 1, 2), (53, 0.15, 1, 1)]),
    dict(key='mordrek', name='Mordrek, o Carcereiro', kind='humanoid', role='boss', level=50, ttk_s=60,
         hit_pct=11.0, cd=1700, defense=(3400, 2600), acc=320, dodge=60, crit=280, move=320, chase=1.3,
         attack_range=280, collision=70, aggro=1800, cc_immune=True, mesh_scale=1.35,
         skills=[('vt_jailer_chains', 70), ('vt_iron_cage', 60), ('vt_ground_pound', 50), ('vt_jailer_leap', 50)],
         exp=15000,
         gold=(800, 1400), drops=[(53, 0.60, 1, 2), (60, 0.25, 1, 1)], armor_drop_chance=0.003,
         boss=dict(enrage_s=360, enrage_mult=2.0, enrage_text='Mordrek tranca as portas: ninguém sai!',
                   phases=[
                       dict(name='Carcereiro', pct=100,
                            # E6b: jaula e pancada saem do sorteio e viram mecânicas.
                            skills=[('vt_jailer_chains', 70), ('vt_jailer_leap', 50)],
                            mech=[dict(name='Jaula de Ferro', skill='vt_iron_cage', pattern=1, interval=18000,
                                       first=8000, tele=1600, radius=250, announce='Mordrek ergue as jaulas!'),
                                  dict(name='Pancada no Chão', skill='vt_ground_pound', pattern=2, interval=22000,
                                       first=15000, tele=1800, inner=300, radius=1000, flags=1)]),
                       dict(name='Celas abertas', pct=50, dmg=1.15, cdm=0.9, invuln=2000,
                            announce='Mordrek abre as celas!', adds=[('ghoul', 2, 500)],
                            skills=[('vt_jailer_chains', 70), ('vt_jailer_leap', 60)],
                            mech=[dict(name='Cruz de Correntes', skill='vt_chain_cross', pattern=3, interval=24000,
                                       first=3000, tele=1400, waves=3, wint=1200, step=30, count=4, length=1400,
                                       width=200, flags=1, announce='Correntes cruzam o salão!'),
                                  dict(name='Jaula de Ferro', skill='vt_iron_cage', pattern=1, interval=20000,
                                       first=12000, tele=1500, radius=250)]),
                   ])),
    dict(key='grimfang', name='Grimfang, o Cão do Ossuário', kind='quadruped', role='boss', level=50, ttk_s=55,
         hit_pct=10.0, cd=1500, defense=(2800, 2400), acc=320, dodge=120, crit=280, move=380, chase=1.4,
         attack_range=300, collision=120, aggro=1800, cc_immune=True, mesh_scale=0.9,
         skills=[('vt_savage_pounce', 70), ('vt_ossuary_howl', 40), ('vt_bone_breath', 60)], exp=15000,
         gold=(800, 1400), drops=[(53, 0.60, 1, 2), (60, 0.25, 1, 1)], armor_drop_chance=0.003,
         boss=dict(enrage_s=360, enrage_mult=2.0, enrage_text='Grimfang entra em frenesi!',
                   phases=[
                       dict(name='Caçada', pct=100,
                            mech=[dict(name='Caçada em Sequência', skill='vt_pounce_chain', pattern=1, flags=3,
                                       waves=3, wint=1300, tele=1100, radius=260, interval=24000, first=10000,
                                       announce='Grimfang escolhe as presas!'),
                                  dict(name='Sopro Giratório', skill='vt_breath_sweep', pattern=4, count=1, angle=60,
                                       length=900, waves=5, wint=700, step=50, tele=900, flags=1, interval=28000,
                                       first=20000)]),
                       dict(name='Matilha', pct=40, dmg=1.1, spd=1.2, cdm=0.9, invuln=1500,
                            announce='Grimfang uiva e a matilha responde!', adds=[('bone_hound', 3, 600)],
                            mech=[dict(name='Uivo em Ondas', skill='vt_howl_wave', pattern=2, inner=0, radius=300,
                                       step=300, waves=5, wint=700, tele=900, flags=1, interval=30000, first=2500,
                                       announce='O uivo ecoa pelo ossuário!'),
                                  dict(name='Caçada em Sequência', skill='vt_pounce_chain', pattern=1, flags=3,
                                       waves=3, wint=1200, tele=1000, radius=260, interval=22000, first=14000)]),
                   ])),
    dict(key='vael_thorn', name='Vael Thorn, o Bispo das Ossadas', kind='humanoid', role='final_boss', level=50,
         ttk_s=100, hit_pct=12.0, cd=1800, magic=True, defense=(3000, 3600), acc=340, dodge=60, crit=300,
         move=300, chase=1.2, attack_range=900, stop_range=700, collision=80, aggro=2000, cc_immune=True,
         mesh_scale=1.4, skills=[('vt_bone_lance', 80), ('vt_blood_circle', 70)], exp=40000,
         gold=(2500, 4000), drops=[(53, 1.0, 2, 3), (60, 0.5, 1, 1)], armor_drop_chance=0.005,
         weapon_drop_chance=0.01,
         boss=dict(enrage_s=480, enrage_mult=2.0, enrage_text='Vael Thorn consome as almas do ossuário!',
                   phases=[
                       dict(name='O Bispo', pct=100,
                            mech=[dict(name='Anel de Sangue', skill='vt_blood_ring', pattern=2, inner=450, radius=1300,
                                       tele=1800, interval=22000, first=12000, announce='O sangue cerca o bispo!')]),
                       dict(name='Ergam-se', pct=60, invuln=3000, announce='Ergam-se, meus fiéis!',
                            adds=[('acolyte', 2, 700), ('bone_hound', 3, 700)],
                            # E6b: a tempestade sai do sorteio e vira chuva de círculos (mecânica).
                            skills=[('vt_bone_lance', 70), ('vt_blood_circle', 60)],
                            mech=[dict(name='Tempestade de Ossos', skill='vt_bone_storm', pattern=5, count=8, radius=300,
                                       area=1600, waves=3, wint=1000, tele=1300, interval=20000, first=6000,
                                       announce='Ossos chovem do teto!'),
                                  dict(name='Anel de Sangue', skill='vt_blood_ring', pattern=2, inner=450, radius=1300,
                                       tele=1700, interval=26000, first=16000)]),
                       dict(name='A Colheita', pct=25, dmg=1.3, spd=1.3, cdm=0.85, invuln=2000,
                            announce='A colheita começou!',
                            skills=[('vt_bone_lance', 60), ('vt_bone_storm', 70), ('vt_bone_prison', 50),
                                    ('vt_harvest', 60)],
                            mech=[dict(name='Colheita das Almas', skill='vt_harvest_room', pattern=6, count=1, radius=350,
                                       area=1800, waves=3, wint=2600, tele=2400, flags=1, interval=32000, first=4000,
                                       announce='Corram para a luz!'),
                                  dict(name='Tempestade de Ossos', skill='vt_bone_storm', pattern=5, count=8,
                                       radius=300, area=1600, waves=2, wint=1000, tele=1200, interval=18000,
                                       first=14000)]),
                   ])),
]


# ---------------------------------------------------------------- fórmulas (mesmas da zone)
def def_reduction(defense, attacker_level):
    k = F['def_k_base'] + F['def_k_lvl'] * attacker_level
    return min(F['def_cap'], defense / (defense + k))


def hit_chance(acc, dodge):
    h = (F['hit_base'] + F['hit_acc'] * acc / (acc + F['hit_acc_k'])
         - F['hit_dodge'] * dodge / (dodge + F['hit_dodge_k']))
    return max(0.05, min(0.95, h))


def crit_avg_mult(crit, crit_res):
    c = F['crit_base'] + F['crit_bonus'] * crit / (crit + F['crit_k'])
    c *= 1 - crit_res / (crit_res + F['crit_res_k'])
    return 1 + max(0.0, min(0.75, c)) * (F['crit_dmg'] - 1)


def calibrate(c):
    """Metas → atributos absolutos do template."""
    # HP: o jogador médio (metade físico, metade mágico) bate na DEF média dos dois tipos.
    red = (def_reduction(c['defense'][0], REF['level']) + def_reduction(c['defense'][1], REF['level'])) / 2
    p_hit = hit_chance(REF['acc'], c['dodge'])
    p_crit = crit_avg_mult(REF['crit'], c.get('crit_res', 250))
    dps = REF['atk'] * PLAYER_DPS_COEF * (1 - red) * p_hit * p_crit
    hp = int(round(c['ttk_s'] * dps, -2))
    # ATK: o golpe básico (coef 100) tira hit_pct% do HP de referência depois da DEF do jogador.
    pdef = REF['mdef'] if c.get('magic') else REF['pdef']
    pred = def_reduction(pdef, c['level'])
    mcrit = crit_avg_mult(c['crit'], REF['crit_res'])
    atk = int(round(REF['hp'] * c['hit_pct'] / 100 / (1 - pred) / mcrit, -1))
    return dict(hp=hp, atk=atk, player_dps=dps, mob_hit=hit_chance(c['acc'], REF['dodge']), pred=pred,
                mcrit=mcrit)


def skill_coef(skill, creature, cal):
    """power_coef (= value_percent do DAMAGE) que tira skill['pct']% do HP de referência."""
    return max(1, int(round(skill['pct'] / creature['hit_pct'] * 100)))


def dot_tick_pct(skill, cal):
    """DOT: tick = ATK × value_percent / 100 (sem DEF). Total da duração = total_pct% do HP."""
    d = skill['dot']
    ticks = max(1, d['duration'] // d['tick'])
    per_tick_hp = REF['hp'] * d['total_pct'] / 100 / ticks
    return max(1, int(round(per_tick_hp / cal['atk'] * 100)))


# ---------------------------------------------------------------- SQL
def q(v):
    if v is None:
        return 'NULL'
    if isinstance(v, bool):
        return '1' if v else '0'
    if isinstance(v, (int, float)):
        return repr(v) if isinstance(v, float) else str(v)
    return "'" + str(v).replace('\\', '\\\\').replace("'", "''") + "'"


def effect(t, **kw):
    e = {'type': t, 'value_flat': 0, 'duration_ms': 0, 'target_stat': '', 'value_percent': 0,
         'chance_percent': 100, 'tick_interval_ms': 1000, 'resist_penetration': 0}
    e.update(kw)
    return e


def build_skill_rows(creatures):
    """Uma linha de npc_skills por (skill, criatura dona). Mesma skill em dois mobs = mesmo id e coef do 1º dono."""
    rows, ids, owner = [], {}, {}
    next_id = ID_SKILL
    # Duas passadas: skills marcadas com late=True (criadas depois do 1º seed) ficam com os ids do fim, para
    # os ids das antigas não mudarem (o Manager edita VFX/anim por id).
    for late_pass in (False, True):
        for c in creatures:
            cal = c['_cal']
            keys = [k for k, _ in c['skills']]
            for ph in c.get('boss', {}).get('phases', []):
                keys += [k for k, _ in ph.get('skills', [])]
                keys += [m['skill'] for m in ph.get('mech', [])]  # E6b: skills das mecânicas
            for key in keys:
                if key in ids or bool(SKILLS[key].get('late')) != late_pass:
                    continue
                s = SKILLS[key]
                coef = skill_coef(s, c, cal)
                effects = [effect('DAMAGE', target_stat='health', value_percent=coef)]
                if 'dot' in s:
                    effects.append(effect('DOT', target_stat='health', value_percent=dot_tick_pct(s, cal),
                                          duration_ms=s['dot']['duration'], tick_interval_ms=s['dot']['tick']))
                for fx in s.get('fx', []):
                    fx = dict(fx)
                    effects.append(effect(fx.pop('type'), **fx))
                magic = s.get('magic', False)
                ids[key] = next_id
                owner[key] = c['key']
                rows.append(dict(
                    npc_skill_id=next_id, skill_key=key, skill_name=s['name'], type_id=1, target_id=2,
                    element_id=s.get('element', 1), scaling_stat_id=2 if magic else 1,
                    damage_type='MAGIC' if magic else 'PHYSICAL', power_coef=coef, resource_type='NONE',
                    cooldown_ms=s['cd'], cast_time_ms=s['cast'], range_min=0, range_max=s['range'],
                    area_radius=s.get('radius', 0), can_crit=1, ignores_defense=0, requires_target=1,
                    effects_json=json.dumps(effects, ensure_ascii=False), description=s['desc'], is_enabled=1,
                    aim_mode=s['aim'], shape_length=s.get('length', 0), shape_width=s.get('width', 0),
                    shape_angle_deg=s.get('angle', 0),
                    # E6a (add_npc_skills_projectile.sql): viagem da investida/salto/projétil.
                    travel_speed=s.get('speed', 0), aim_flags=1 if s.get('pierce') else 0,
                    projectile_vfx_path=s.get('proj_vfx', ''),
                    # kit quadrúpede: clipe da skill no modelo do dono (vazio = não mexe no que o Manager gravou)
                    cast_anim_path=quad_clip(MODELS[c['key']][0], QUAD_SKILL_CLIP[key])
                    if key in QUAD_SKILL_CLIP and c['key'] in MODELS else ''))
                next_id += 1
    return rows, ids, owner


def creature_row(c, tpl_id):
    cal = c['_cal']
    magic = c.get('magic', False)
    resist = c.get('resist', 0)
    return dict(
        npc_template_id=tpl_id, npc_name=c['name'], level=c['level'], max_health=cal['hp'], max_mana=10000,
        strength=200, dexterity=200, vitality=200, intelligence=200, luck=100,
        physical_attack=cal['atk'] if not magic else int(cal['atk'] * 0.4),
        magic_attack=cal['atk'] if magic else int(cal['atk'] * 0.4),
        damage_type='MAGIC' if magic else 'PHYSICAL', basic_power_coef=100,
        physical_defense=c['defense'][0], magic_defense=c['defense'][1], accuracy=c['acc'], dodge=c['dodge'],
        critical=c['crit'], critical_resistance=c.get('crit_res', 250), double_attack_rate=5,
        double_attack_resistance=50, **visual(c), is_editable=1, is_attackable=1, interaction_radius=300, collision_radius=c['collision'],
        nameplate_radius=2500, has_vendor=0, has_quest_dialog=0, dialog_title='', dialog_text='',
        respawn_seconds=600, kill_exp=c['exp'], aggro_radius=c['aggro'],
        leash_radius=3500 if c['role'] in ('boss', 'final_boss') else 2500, attack_range=c['attack_range'],
        combat_stop_range=c.get('stop_range', 0), attack_cooldown_ms=c['cd'], move_speed=c['move'],
        chase_speed_mult=c['chase'], kite_speed_mult=c.get('kite', 1.0), roam_radius=0, is_hostile=1,
        stun_resist=resist, silence_resist=resist, root_resist=resist, slow_resist=resist,
        cc_immune=1 if c.get('cc_immune') else 0,
        ai_brain=1,  # E5: ameaça, aggro com LOS, pack e skill por situação (GUIA_IA_MOBS_UE561.md)
        ai_profile_id=ai_profile_for(c))  # perfil de IA editável no Manager (npc_ai_profiles)


def ai_profile_for(c):
    """Perfis padrão de create_npc_ai_profiles.sql: 1 corpo a corpo, 2 à distância, 3 elite, 4 chefe."""
    if c['role'] in ('boss', 'final_boss'):
        return 4
    if c['role'] == 'elite':
        return 3
    return 2 if c.get('stop_range', 0) > 0 else 1


def insert(table, row, update=True, key_cols=(), keep_if_empty=()):
    """keep_if_empty: colunas que o seed só grava quando tem valor (não apaga o que foi posto pelo Manager)."""
    cols = list(row.keys())
    sql = f"INSERT INTO {table} ({', '.join(cols)})\nVALUES ({', '.join(q(row[c]) for c in cols)})"
    if update:
        upd = [f"{c} = IF(VALUES({c}) <> '', VALUES({c}), {c})" if c in keep_if_empty else f'{c} = VALUES({c})'
               for c in cols if c not in key_cols]
        sql += '\nON DUPLICATE KEY UPDATE ' + ', '.join(upd)
    return sql + ';'


# E6b: chave curta do roster -> (coluna de npc_boss_phase_mechanics, padrão). Mesmos padrões do SQL.
MECH_COLS = [
    ('pattern', 'pattern', 1), ('trig', 'trigger_mode', 0), ('interval', 'interval_ms', 20000),
    ('first', 'first_delay_ms', 5000), ('hp', 'trigger_hp_pct', 0), ('tele', 'telegraph_ms', 1500),
    ('waves', 'waves', 1), ('wint', 'wave_interval_ms', 1000), ('step', 'wave_step', 0), ('count', 'count', 0),
    ('radius', 'radius', 300), ('inner', 'inner_radius', 0), ('length', 'length', 1200), ('width', 'width', 200),
    ('angle', 'angle_deg', 60), ('area', 'area_radius', 1500), ('flags', 'flags', 0),
    ('announce', 'announce_text', ''), ('vfx', 'hit_vfx_path', ''),
]


def mechanic_insert(m, order, skill_id):
    cols = ['phase_id', 'mechanic_order', 'name', 'npc_skill_id', 'skill_rank'] + [c for _, c, _ in MECH_COLS]
    vals = ['@phase', str(order), q(m['name']), str(skill_id), '1'] + [q(m.get(k, d)) for k, _, d in MECH_COLS]
    return f"INSERT INTO npc_boss_phase_mechanics ({', '.join(cols)}) VALUES ({', '.join(vals)});"


def generate_sql():
    tpl_ids = {}
    for i, c in enumerate(CREATURES):
        c['_cal'] = calibrate(c)
        tpl_ids[c['key']] = ID_TPL + i
    skill_rows, skill_ids, _ = build_skill_rows(CREATURES)
    my_tpls = ', '.join(str(v) for v in tpl_ids.values())

    out = []
    w = out.append
    w('-- seed_dungeon_vael_thorn.sql — Ossuário de Vael Thorn (dungeon nível 50): inimigos, skills, chefes,')
    w('-- loot, molde da instância, dificuldades e recompensas.')
    w('-- GERADO por tools/dungeon/vael_thorn_roster.py: não editar à mão, mude o script e gere de novo.')
    w('-- Idempotente: IDs fixos (templates 501-511, skills 501+); tabelas filhas são apagadas e refeitas.')
    w('-- Pré-requisitos: add_npc_templates_ai_brain.sql (E5), create_npc_ai_profiles.sql (perfis de IA) e')
    w('-- add_instance_templates_party_hp_scale.sql (vida dos inimigos pelo tamanho do grupo) e')
    w('-- add_npc_skills_projectile.sql (E6a: investida, salto e projétil de mob) e')
    w('-- create_npc_boss_mechanics.sql (E6b: mecânicas de chefe por fase).')
    w('-- Plano: docs_main/PLANO_DUNGEON_VAEL_THORN_UE561.md')
    w('-- Depois: Manager -> recarregar NPCs/instâncias (reload_npcs, reload_instances) ou reiniciar a zone.')
    w('SET NAMES utf8mb4;')
    w('START TRANSACTION;')
    w('')
    w('-- ---- skills ----')
    for r in skill_rows:
        w(insert('npc_skills', r, key_cols=('npc_skill_id',), keep_if_empty=('cast_anim_path',)))
    w('')
    w('-- ---- templates ----')
    for c in CREATURES:
        w(f"-- {c['name']} ({c['role']}, {c['kind']}): {c['_cal']['hp']} HP, ATK {c['_cal']['atk']}")
        w(insert('npc_templates', creature_row(c, tpl_ids[c['key']]), key_cols=('npc_template_id',)))
    w('')
    w('-- ---- skills por template ----')
    w(f'DELETE FROM npc_template_skills WHERE npc_template_id IN ({my_tpls});')
    for c in CREATURES:
        for key, weight in c['skills']:
            w(insert('npc_template_skills', dict(npc_template_id=tpl_ids[c['key']], npc_skill_id=skill_ids[key],
                                                 skill_rank=1, weight=weight, cooldown_override_ms=0),
                     update=False))
    w('')
    w('-- ---- chefes: config, fases, skills e adds por fase ----')
    w(f'DELETE s FROM npc_boss_phase_skills s JOIN npc_boss_phases p ON p.phase_id = s.phase_id '
      f'WHERE p.npc_template_id IN ({my_tpls});')
    w(f'DELETE a FROM npc_boss_phase_adds a JOIN npc_boss_phases p ON p.phase_id = a.phase_id '
      f'WHERE p.npc_template_id IN ({my_tpls});')
    w(f'DELETE m FROM npc_boss_phase_mechanics m JOIN npc_boss_phases p ON p.phase_id = m.phase_id '
      f'WHERE p.npc_template_id IN ({my_tpls});')
    w(f'DELETE FROM npc_boss_phases WHERE npc_template_id IN ({my_tpls});')
    for c in CREATURES:
        b = c.get('boss')
        if not b:
            continue
        tid = tpl_ids[c['key']]
        w(insert('npc_boss_configs', dict(npc_template_id=tid, enrage_seconds=b['enrage_s'],
                                          enrage_damage_mult=b['enrage_mult'], enrage_text=b['enrage_text'],
                                          reset_on_leash=1, show_boss_bar=1), key_cols=('npc_template_id',)))
        for order, ph in enumerate(b['phases'], start=1):
            w(insert('npc_boss_phases', dict(
                npc_template_id=tid, phase_order=order, name=ph['name'], hp_threshold_pct=ph['pct'],
                damage_mult=ph.get('dmg', 1.0), speed_mult=ph.get('spd', 1.0),
                attack_cooldown_mult=ph.get('cdm', 1.0), invulnerable_ms=ph.get('invuln', 0),
                announce_text=ph.get('announce', ''), transition_anim_path='', transition_vfx_path=''),
                update=False))
            w('SET @phase := LAST_INSERT_ID();')
            for key, weight in ph.get('skills', []):
                w(f'INSERT INTO npc_boss_phase_skills (phase_id, npc_skill_id, skill_rank, weight, '
                  f'cooldown_override_ms) VALUES (@phase, {skill_ids[key]}, 1, {weight}, 0);')
            for add_key, count, radius in ph.get('adds', []):
                w(f'INSERT INTO npc_boss_phase_adds (phase_id, npc_template_id, count, radius) '
                  f'VALUES (@phase, {tpl_ids[add_key]}, {count}, {radius});')
            for m_order, m in enumerate(ph.get('mech', []), start=1):
                w(mechanic_insert(m, m_order, skill_ids[m['skill']]))
    w('')
    w('-- ---- loot ----')
    w(f'DELETE FROM npc_loot_entries WHERE npc_template_id IN ({my_tpls});')
    for c in CREATURES:
        tid = tpl_ids[c['key']]
        g0, g1 = c['gold']
        w(f'INSERT INTO npc_loot_entries (npc_template_id, entry_kind, item_template_id, drop_chance, min_qty, '
          f'max_qty, enabled, sort_order) VALUES ({tid}, 1, NULL, 1.0, {g0}, {g1}, 1, 0);')
        for n, (item, chance, mn, mx) in enumerate(c.get('drops', []), start=1):
            w(f'INSERT INTO npc_loot_entries (npc_template_id, entry_kind, item_template_id, drop_chance, '
              f'min_qty, max_qty, enabled, sort_order) VALUES ({tid}, 0, {item}, {chance}, {mn}, {mx}, 1, '
              f'{n * 10});')
        # Chefes: peças dos conjuntos nível 50 (lendárias), cada uma com chance pequena.
        if c.get('armor_drop_chance'):
            w(f"INSERT INTO npc_loot_entries (npc_template_id, entry_kind, item_template_id, drop_chance, "
              f"min_qty, max_qty, enabled, sort_order) SELECT {tid}, 0, item_id, {c['armor_drop_chance']}, 1, 1, "
              f"1, 100 FROM item_templates WHERE item_type = 'armor' AND rarity = 'legendary' "
              f"AND required_level >= 45;")
        if c.get('weapon_drop_chance'):
            w(f"INSERT INTO npc_loot_entries (npc_template_id, entry_kind, item_template_id, drop_chance, "
              f"min_qty, max_qty, enabled, sort_order) SELECT {tid}, 0, item_id, {c['weapon_drop_chance']}, 1, 1, "
              f"1, 200 FROM item_templates WHERE item_type = 'weapon' AND rarity = 'legendary' "
              f"AND required_level >= 45;")
    w('')
    w('-- ---- molde da instância (posição de entrada provisória: o layout da E4 grava a certa) ----')
    w(insert('instance_templates', dict(
        code=INSTANCE_CODE, name='Ossuário de Vael Thorn',
        description='O bispo caído Vael Thorn ergueu um exército com os ossos dos fiéis. Nível 50.',
        zone_id=0, map_path=MAP_PATH, origin_x=600000, origin_y=-900000, origin_z=0, slot_spacing=150000,
        entry_x=0, entry_y=0, entry_z=150, entry_yaw=90, min_level=45, max_players=5, party_required=0,
        time_limit_minutes=60, empty_close_seconds=180, max_copies=12, is_active=1, is_dungeon=1,
        completion_mode='final_boss', reward_exp=60000, reward_gold=3000, lockout_reset='daily',
        completion_close_seconds=300,
        party_hp_scale=PARTY_HP_SCALE), key_cols=('code', 'entry_x', 'entry_y', 'entry_z', 'entry_yaw')))
    w(f"SET @inst := (SELECT instance_template_id FROM instance_templates WHERE code = '{INSTANCE_CODE}');")
    w("INSERT INTO dungeon_difficulties (instance_template_id, difficulty_key, name, sort_order, min_level, "
      "hp_mult, damage_mult, reward_mult, is_active) VALUES (@inst, 'normal', 'Normal', 0, 45, 1, 1, 1, 1) "
      "ON DUPLICATE KEY UPDATE name = VALUES(name), min_level = VALUES(min_level), hp_mult = VALUES(hp_mult), "
      "damage_mult = VALUES(damage_mult), reward_mult = VALUES(reward_mult), is_active = 1;")
    w("INSERT INTO dungeon_difficulties (instance_template_id, difficulty_key, name, sort_order, min_level, "
      "hp_mult, damage_mult, reward_mult, is_active) VALUES (@inst, 'heroic', 'Heroica', 1, 50, 2.5, 1.8, 2, 1) "
      "ON DUPLICATE KEY UPDATE name = VALUES(name), min_level = VALUES(min_level), hp_mult = VALUES(hp_mult), "
      "damage_mult = VALUES(damage_mult), reward_mult = VALUES(reward_mult), is_active = 1;")
    w('DELETE FROM dungeon_reward_items WHERE instance_template_id = @inst;')
    w("INSERT INTO dungeon_reward_items (instance_template_id, difficulty_key, item_template_id, drop_chance, "
      "min_qty, max_qty, is_active) VALUES (@inst, '', 53, 1.0, 1, 2, 1), (@inst, '', 59, 0.5, 1, 2, 1), "
      "(@inst, 'heroic', 60, 0.5, 1, 1, 1);")
    w("INSERT INTO dungeon_reward_items (instance_template_id, difficulty_key, item_template_id, drop_chance, "
      "min_qty, max_qty, is_active) SELECT @inst, 'heroic', item_id, 0.04, 1, 1, 1 FROM item_templates "
      "WHERE item_type = 'weapon' AND rarity = 'legendary' AND required_level >= 45;")
    w('')
    w('COMMIT;')
    return '\n'.join(out) + '\n'


def print_table():
    print(f"Referência: HP {REF['hp']}, ATK {REF['atk']}, DEF {REF['pdef']}/{REF['mdef']}, "
          f"DPS coef {PLAYER_DPS_COEF}")
    print(f"{'criatura':34} {'papel':10} {'HP':>9} {'ATK':>6} {'DPS jog.':>8} {'TTK':>5} "
          f"{'golpe%':>7} {'acerto':>6}")
    for c in CREATURES:
        cal = c.setdefault('_cal', calibrate(c))
        print(f"{c['name']:34} {c['role']:10} {cal['hp']:>9} {cal['atk']:>6} {cal['player_dps']:>8.0f} "
              f"{c['ttk_s']:>5} {c['hit_pct']:>6.1f}% {cal['mob_hit'] * 100:>5.0f}%")


def main():
    if '--table' in sys.argv:
        print_table()
        return
    root = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
    path = os.path.join(root, 'www', 'umbra_api', 'scripts', 'seed_dungeon_vael_thorn.sql')
    sql = generate_sql()
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(sql)
    print_table()
    print(f'\nSQL gravado em {path}')


if __name__ == '__main__':
    main()
