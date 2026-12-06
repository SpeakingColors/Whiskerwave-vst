#!/usr/bin/env python3
# Builds the piano roll library (patterns the ARP piano roll can load) for the mockup and the plugin.
# Usage: python3 tools/make_roll_library.py <studio87musicstuff dir> <out json> <out js>
# Sources: SupurrSaw demo patterns (own AI-written patterns, no drums) and the generic melody grids. Grids named after an artist or a real song are left out.
import json, re, sys, os
root, outj, outjs = sys.argv[1:4]
NOTE = {'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}
def pitch(t):
    m = re.fullmatch(r'([A-G])([#b]?)(-?\d)', t)
    if not m: return None
    return 12*(int(m.group(3))+1) + NOTE[m.group(1)] + (1 if m.group(2)=='#' else -1 if m.group(2)=='b' else 0)
def pretty(i): return ' '.join(w if w.isupper() and len(w)<=3 else w.capitalize() for w in i.split('-'))
groups = {}
def add(group, name, bpm, ev):
    if not ev: return
    end = max(e[0]+e[1] for e in ev); bars = max(1, min(8, -(-int(end*1000)//4000)))
    beats = bars*4; ev = [e for e in ev if e[0] < beats]
    flat = []
    for s, l, n, v in sorted(ev, key=lambda e: (e[0], e[2])):
        flat += [round(s*24), max(1, round(min(l, beats-s)*24)), int(n), int(v)]
    groups.setdefault(group, []).append([name, int(bpm), bars, flat])
d = json.load(open(os.path.join(root, 'music/data/supurrsaw-demos.json')))['demos']
for x in d:
    if 'kit' in x or 'Drum' in (x.get('group') or ''): continue
    ev = [[e[0], e[1], e[2], round((e[3] if len(e) > 3 else .8)*127)] for e in x['ev'] if isinstance(e[2], (int, float))]
    add('Patterns: ' + x['group'], x['name'], x['bpm'], ev)
g = json.load(open(os.path.join(root, 'music/data/melody-grids.json')))['grids']
for x in g:
    if re.match(r'(artist|song|makina)-', x['id']): continue
    ev = []; bi = 0
    for bar in x['bars']:
        toks = bar.split(); 
        for i, t in enumerate(toks):
            p = pitch(t)
            if p is not None: ev.append([bi*4 + i*.25, .25, p, 100])
            elif t == '-' and ev: ev[-1][1] += .25
        bi += 1
    add('Melody grids', pretty(x['id']) + ' (' + x['key'] + ' ' + x['scale'] + ')', x['bpm'], ev)
# Rave vault: 100 original melodies the user supplied (music/data/melody-grids-rave-vault.json). Only the neutral names go out; the private inspiration field stays in the repo.
rv = os.path.join(root, 'music/data/melody-grids-rave-vault.json')
if os.path.exists(rv):
    FAM = [('Rave vault: trance and progressive', r'^(Trance|Prog|Acid|GoaPsytrance|HiTechPsy|Psytrance|90sEuroTrance|MelodicHouse)'),
           ('Rave vault: hardcore and makina', r'^(Makina|UKHC|HappyHC|Gabber|Frenchcore|MillenniumHC)'),
           ('Rave vault: eurodance, hands up and hardstyle', r'^(Eurodance|90sEurodance|HandsUp|Hardstyle|EarlyHardstyle|Neorave|BigRoom)'),
           ('Rave vault: donk, house and bass', r'^(Donk|Hardbass|SpeedHouse|BassHouse|TechHouse|UKG|UKBounce|ColorBass|ModernHouse|ModernUKG|ModernTechHouse|ModernAfroHouse|ModernStutterHouse)'),
           ('Rave vault: phonk, synthwave, DnB and more', r'.')]
    def spaced(g): return re.sub(r'(?<=[a-z0-9])(?=[A-Z])', ' ', g).replace('U K', 'UK')
    for x in json.load(open(rv))['grids']:
        ev = []; held = False
        for bi, bar in enumerate(x['bars']):
            for i, t in enumerate(bar.split()):
                p = pitch(t)
                if p is not None: ev.append([bi*4 + i*.25, .25, p, 100]); held = True
                elif t == '-' and ev and held: ev[-1][1] += .25
                else: held = False
        grp = next(n for n, rx in FAM if re.match(rx, x['genre']))
        add(grp, spaced(x['genre']) + ' ' + x['name'] + ' (' + x['key'] + ' ' + x['scale'] + ')', x['bpm'], ev)
order = sorted(groups, key=lambda k: (not k.startswith('Melody'), k))
lib = {'groups': [{'name': k, 'items': groups[k]} for k in order]}
json.dump(lib, open(outj, 'w'), separators=(',', ':'))
open(outjs, 'w').write('/* piano roll library: [name, bpm, bars, flat events start,len,note,vel in 1/24 beats] built by tools/make_roll_library.py */\nconst ROLLLIB=' + json.dumps(lib, separators=(',', ':')) + ';\n')
print(sum(len(v) for v in groups.values()), 'patterns in', len(groups), 'groups;', os.path.getsize(outj)//1024, 'KB')
