# Turns data/layout_raw.json (read from the mockup by tools/extract_layout.py) into src/Layout.h for the native window.
import json, re
L = json.load(open('data/layout_raw.json'))
PAGES = ['sound', 'filter', 'mod', 'fx', 'mixer', 'arp', 'wave', 'presets']
ALGS = re.findall(r'"([^"]+)"', open('src/Alg.h').read().split('kAlgNames[')[1].split('{',1)[1].split('};')[0])
TABLES = re.findall(r'"([^"]+)"', open('src/TableNames.h').read().split('kTableNames[kNumTables] = {')[1].split('};')[0])
BUS = ['t0', 't1', 't2', 't4', 't5', 't6', 't3', 't7', 'x1', 'x2', 'fx', 'mst']  # mixer strips left to right, as on the page
ENGBUS = ['t0', 't1', 't2', 't3', 't4', 't5', 't6', 't7', 'x1', 'x2', 'fx', 'mst']  # engine order of channels, meters and mute flags
def ebus(k): return ENGBUS.index(BUS[k]) if k >= 0 else -1
SKIP_BTN_ID = {'audiobtn'}
SKIP_BTN_TXT = set()
BTN_ID_ACT = {'favbtn': 20, 'undobtn': 21, 'redobtn': 22, 'demobtn': 27}
BTN_TXT_ACT = {'Serial 4': 43, 'Serial 6': 44, 'Parallel 4': 45, 'Split': 46, 'History': 23, 'Theme': 24, 'Guide': 25, 'Settings': 26, 'Shapes': 30, 'Edit': 31, 'Env': 41, 'Zoom': 47, '\u2315': 48}
CURVAR = 0  # which variant of a panel the item belongs to (0 = always); see Ctl::var in Layout.h
boxes, texts, ctls, cells, keys = [], [], [], [], []
def esc(s): return json.dumps(s, ensure_ascii=False)
def col(c): return '0x' + (c if c else '00000000')
def inside(r, p): return p[0] <= r[0] + r[2] / 2 <= p[0] + p[2] and p[1] <= r[1] + r[3] / 2 <= p[1] + p[3]
def raw(f): # the page is read at Text size Large (k .5): back to the plain design size, the plugin applies the size setting itself
    return round(2 * f - 16, 1) if f < 16 else f
def ctl(page, typ, key, r, c=None, label='', tip='', grp=0, a=0, b=0, lfs=12.5, vfs=12.5):
    c = c or [0, 0, 0, 0]
    ctls.append('{%d, \'%s\', %s, %.1ff, %.1ff, %.1ff, %.1ff, %.1ff, %.1ff, %.1ff, %.1ff, %s, %s, %d, %d, %d, %.1ff, %.1ff, %d}' % (page, typ, esc(key), r[0], r[1], r[2], r[3], c[0], c[1], c[2], c[3], esc(label), esc(tip), grp, a, b, raw(lfs), raw(vfs), CURVAR))

def emit(page, items, glob):
    pidx = -1 if glob else PAGES.index(page)
    its = [i for i in items if (i.get('pg', 0) == 0) == glob]
    if not glob and page == 'fx': return
    pns = sorted([i['r'] for i in its if i['t'] == 'box' and i['cls'].split(' ')[0] == 'pn'], key=lambda r: (round(r[1] / 50), r[0]))
    oscp = pns[:3] if page == 'sound' and not glob else []
    modp = next((i['r'] for i in its if i['t'] == 'box' and i['cls'].startswith('pn') and any(t['t'] == 'text' and t['txt'] == 'MODULATORS' and inside(t['r'], i['r']) for t in its)), None) if page == 'sound' and not glob else None
    filtp = next((i['r'] for i in its if i['t'] == 'box' and i['cls'].startswith('pn') and any(t['t'] == 'text' and t['txt'] == 'FILTER' and inside(t['r'], i['r']) for t in its)), None) if page == 'sound' and not glob else None
    def grp(r):
        for k, p in enumerate(oscp):
            if inside(r, p): return k + 1
        if modp and inside(r, modp): return 4
        if filtp and inside(r, filtp): return 5
        return 0
    strips = sorted([i['r'] for i in its if i['t'] == 'box' and i['cls'].startswith('strip')], key=lambda r: r[0])
    def bus(r):
        for k, p in enumerate(strips):
            if inside(r, p): return k
        return -1
    tabboxes = sorted([i for i in its if glob and i['t'] == 'box' and i.get('eid') == 'tabs' and i.get('id') != 'tabs'], key=lambda i: i['r'][0])
    TABTXT = {'SOUND': 'sound', 'FILTER': 'filter', 'MATRIX': 'mod', 'FX': 'fx', 'MIXER': 'mixer', 'ARP': 'arp', 'WAVE LAB': 'wave', 'PRESETS': 'presets'}
    for k, tb in enumerate(tabboxes):  # each tab opens the page named on it (the page numbers stay the same whatever the tab order)
        tx = next((t['txt'] for t in its if t['t'] == 'text' and inside(t['r'], tb['r']) and t.get('txt', '').upper() in TABTXT), None)
        pg_ = PAGES.index(TABTXT[tx.upper()]) if tx else k
        ctl(-1, 'b', '', tb['r'], a=pg_, label=PAGES[pg_])
    ncanvas = 0; nq = {}
    srcboxes = [i['r'] for i in its if i['t'] == 'box' and i.get('src')]
    mg = [i['r'] for i in its if i['t'] == 'box' and i['cls'].startswith('mgc')]; mgx = sorted(set(round(r[0]) for r in mg)); mgy = sorted(set(round(r[1]) for r in mg))
    wkeys = sorted([i['r'] for i in its if i['t'] == 'box' and i['cls'] == 'wk'], key=lambda r: r[0]); bkeys = sorted([i['r'] for i in its if i['t'] == 'box' and i['cls'] == 'bk'], key=lambda r: r[0])
    if wkeys:
        note = 36; wi = 0
        for w in wkeys:
            keys.append((w, 0, note)); nx = wkeys[wi + 1] if wi + 1 < len(wkeys) else None
            has_black = any(abs((b[0] + b[2] / 2) - (w[0] + w[2])) < w[2] * .4 for b in bkeys)
            if has_black:
                b = next(b for b in bkeys if abs((b[0] + b[2] / 2) - (w[0] + w[2])) < w[2] * .4); keys.append((b, 1, note + 1)); note += 2
            else: note += 1
            wi += 1
    global CURVAR
    for i in its:
        t = i['t']; r = i['r']; g = grp(r); CURVAR = i.get('var', 0)
        if t == 'box':
            c = i['cls']
            if i.get('eid') == 'tabs' and i.get('id') != 'tabs': continue
            if c.startswith('mgc'):
                if r is mg[0]: ctl(pidx, 'M', '', [min(q[0] for q in mg), min(q[1] for q in mg), max(q[0] + q[2] for q in mg) - min(q[0] for q in mg), max(q[1] + q[3] for q in mg) - min(q[1] for q in mg)], c=mg[0], a=len(mgy), b=len(mgx), tip='Every source against every group of controls. Click a cell to add or remove a route. Scroll over a lit cell to change its amount.', lfs=(mgx[-1] - mgx[0]) / (len(mgx) - 1), vfs=(mgy[-1] - mgy[0]) / (len(mgy) - 1))
                continue
            if c in ('wk', 'bk', 'fh', 'fill'): continue
            if i.get('src'): ctl(pidx, 'h', i['src'], r, a=1 if ' hd' in c else 0, tip='Drag this onto any knob to modulate it.')
            if c == 'wheel': ctl(pidx, 'w', '', r, a=sum(1 for x in ctls if "'w'" in x)); continue
            if c == 'ft': ctl(pidx, 'f', 'bus.%s.vol' % BUS[bus(r)], [r[0] - 14, r[1], r[2] + 28, r[3]], a=ebus(bus(r))); continue
            if c.startswith('scell'):
                row = ['on', 'vel', 'semi', 'rat'].index(c.split(' ')[1]); nq[row] = nq.get(row, 0) + 1; ctl(pidx, 'q', '', r, a=row, b=nq[row] - 1); continue
            if i.get('id') == 'pname': ctl(pidx, 'n', '', r); continue
            boxes.append('{%d, %.1ff, %.1ff, %.1ff, %.1ff, %s, %s, %.1ff, %.1ff, %.2ff, %d, %d}' % (pidx, r[0], r[1], r[2], r[3], col(i['bg']), col(i['bc']), i['bw'], min(i['rad'], min(r[2], r[3]) / 2), i['op'], g, CURVAR))
        elif t == 'text':
            if i.get('eid') in ('tabs', 'pname') or i['cls'] in ('wk', 'bk'): continue
            dyn = 0; s = i['txt']
            if i.get('eid') == 'zoomread': dyn = 7
            if s.isdigit() and i['cls'] == '' and any(inside(r, b) for b in srcboxes): continue  # use count of a source chip: drawn live
            if page == 'mod' and not glob and re.fullmatch(r'\d+ / 64', s): dyn = 4
            if page == 'filter' and not glob and i['cls'].startswith('cap') and 344 <= r[1] <= 362: dyn = 5 if r[0] < 400 else 6
            if 'limgr' in i['cls']: dyn = 2
            elif i.get('eid') == 'nvoices' and i['mono']: dyn = 3
            elif i.get('eid') == 'polymax': dyn = 8
            elif i.get('eid', '').startswith('vol_'): dyn = 10 + ENGBUS.index(i['eid'][4:])
            if s.startswith('Studio 87') and 'mockup' in s: s = 'Studio 87 · WhiskerWave'
            if re.fullmatch(r'C\d', s) and raw(i['fs']) <= 9 and glob: continue
            texts.append('{%d, %.1ff, %.1ff, %.1ff, %.1ff, %s, %.1ff, %d, %s, %d, %d, %.1ff, %.2ff, %d, %d, %d}' % (pidx, r[0], r[1], r[2], r[3], esc(s), raw(i['fs']), i['fw'], col(i['col']), i['mono'], i['up'], i['ls'], i['op'], g, dyn, CURVAR))
        elif t == 'knob':
            ctl(pidx, 'k', i['k'], r, i['c'], i['l'], i['tip'], g, int(round((i['lr'][1] - r[1]) * 10)), int(round((i['vr'][1] - r[1]) * 10)), i['lfs'], i['vfs'])
        elif t == 'sel':
            if i['k']: ctl(pidx, 's', i['k'], r, tip=i['tip'], grp=g)
            elif (i['txt'] in TABLES or i['txt'] in ALGS) and page == 'sound': ctl(pidx, 'T', '', r, tip='Wavetable of this oscillator.', grp=g)
            elif str(i.get('eid') or '').startswith('smpsel-'): ctl(pidx, 'I', '', r, tip=i['tip'], grp=g)
            elif i['txt'].startswith('Assign to'): ctl(pidx, 'D', '', r, tip='Send this modulator to a control: pick the destination here, or drag the circle onto a knob.', grp=g)
            elif i.get('eid') == 'demosel' or (glob and len(i.get('opts') or []) > 20): ctl(pidx, 'd', '', r, tip='Pick what the demo plays. It plays on the sound that is loaded and never changes the preset.')
            elif page == 'mixer' and bus(r) >= 0: ctl(pidx, 's', 'bus.%s.dest' % BUS[bus(r)], r, tip='Where this track goes: Master, an FX bus or a later track.')
        elif t == 'seg':
            tx = [c['txt'] for c in i['cells']]; a = len(cells)
            for c in i['cells']: cells.append('{%.1ff, %.1ff, %.1ff, %.1ff, %s}' % (c['r'][0], c['r'][1], c['r'][2], c['r'][3], esc(c['txt'])))
            typ = 'g' if i['k'] else 'G' if tx in (['A', 'D'], ['B', 'E'], ['C', 'F']) else 'N' if tx[:2] == ['AMP', 'FLT'] else 'L' if tx == ['4', '8', '12', '16'] else 'X' if tx == ['Filter 1', 'Filter 2', 'Both'] else 'V' if tx == ['Grid', 'List'] else 'F' if tx in (['1', '2', '3'], ['1', '2', '3', 'R']) else ''
            if typ: ctl(pidx, typ, i['k'], r, tip=i['tip'], grp=g, a=a, b=len(cells))
            else: del cells[a:]
        elif t == 'btn':
            tx = i['txt']
            if i.get('id') in SKIP_BTN_ID or tx in SKIP_BTN_TXT: continue
            if i['k'] and tx in ('<', '>'): ctl(pidx, 'P', i['k'], r, tip=i['tip'], grp=g, a=-1 if tx == '<' else 1); continue  # step a menu
            if i['k']: ctl(pidx, 't', i['k'], r, label=tx, tip=i['tip'], grp=g); continue
            act = BTN_ID_ACT.get(i.get('id'), 0) or BTN_TXT_ACT.get(tx, 0) or (42 if str(i.get('id') or '').startswith('saytxt') else 0)  # 42: Speech words button
            if tx in ('Mute', 'Solo') and page == 'mixer': ctl(pidx, 'a', '', r, label=tx, tip=i['tip'], a=28 if tx == 'Mute' else 29, b=ebus(bus(r))); continue
            if act: ctl(pidx, 'a', '', r, label=tx, tip=i['tip'], grp=g, a=act); continue
            if tx == '' and r[2] < 14 and g: ctl(pidx, 'l', 'abc'[g - 1] + '.on', r, tip='Switches this oscillator on or off.', grp=g); continue
            if tx in ('<', '>'):
                if glob: act = 1 if tx == '<' else 2
                elif g and r[1] < 300: act = 6 if tx == '<' else 7
                elif g: act = 8 if tx == '<' else 9
            elif tx == 'Save': act = 3
            elif tx == 'About': act = 4
            elif tx == 'Panic': act = 5
            elif tx == 'ALL' and g == 5: act = 40
            elif tx == 'Random': act = 10
            elif tx == 'Reset': act = 11
            elif tx == 'Copy 1 to 2': act = 12
            elif tx == 'Copy 2 to 1': act = 13
            elif tx == 'Swap': act = 14
            elif tx == 'Reset both': act = 15
            elif tx == 'Edit in bank': act = 16 if r[0] < 600 else 17
            elif tx == 'Add': act = 18
            elif tx == 'Clear all': act = 19
            elif tx in ('ADSR', 'Draw', 'LFO', 'Random', 'Komplex', 'Path') and g == 4: ctl(pidx, 's', 'e1.mode', r, tip='How this modulator works: ADSR envelope, drawn shape or LFO.', grp=4); continue
            if act: ctl(pidx, 'a', '', r, label=tx, tip=i['tip'], grp=g, a=act)
        elif t == 'canvas':
            kind = 0; idx = 0
            if glob: kind = [1, 2, 3][min(ncanvas, 2)]
            elif page == 'sound': kind = 12 if i.get('disp') == 'sub' else 13 if i.get('disp') == 'noise' else 4 if g in (1, 2, 3) else 11 if g == 5 else 5
            elif page == 'filter': idx = 1 if r[0] < 600 else 2; kind = 8 if r[3] > 195 else 6 if r[3] > 165 else 9 if r[3] > 100 else 10
            elif page == 'mixer': kind = 7; idx = ebus(bus(r))
            ncanvas += 1
            ctl(pidx, 'c', '', r, grp=g, a=kind, b=idx)

# ---- variants of the Sound page. An item gets var = 0 (always) or a code with one bit per state it is shown in:
#   oscillator panels: 0x100 | (1 wavetable mode, 2 sample or granular mode);  modulator panel: 0x10 | (1 ADSR, 2 Draw, 4 LFO, 8 Random)
def sig(i): return (i['t'], i.get('k') or '', '' if (i.get('k') or i['t'] == 'canvas' or 'mtype' in i.get('cls', '')) else (i.get('txt') or ''), round(i['r'][0]), round(i['r'][1]), round(i['r'][2]), round(i['r'][3]), '' if i['t'] in ('btn', 'box') and i.get('k') else i.get('cls', '').replace(' on', ''))
def region_boxes(items):
    its = [i for i in items if i.get('pg', 0) != 0]
    pns = sorted([i['r'] for i in its if i['t'] == 'box' and i['cls'].split(' ')[0] == 'pn'], key=lambda r: (round(r[1] / 50), r[0]))
    modp = next((i['r'] for i in its if i['t'] == 'box' and i['cls'].startswith('pn') and any(t['t'] == 'text' and t['txt'] == 'MODULATORS' and inside(t['r'], i['r']) for t in its)), None)
    filp = next((i['r'] for i in its if i['t'] == 'box' and i['cls'].startswith('pn') and any(t['t'] == 'text' and t['txt'] == 'FILTER' and inside(t['r'], i['r']) for t in its)), None)
    return pns[:3], modp, filp
if 'sound_smp' in L:
    base = L['sound']['items']; oscp, modp, filp = region_boxes(base)
    def in_fil(i): return i.get('pg', 0) != 0 and filp is not None and inside(i['r'], filp)
    def in_osc(i): return i.get('pg', 0) != 0 and any(inside(i['r'], p) for p in oscp)
    def in_mod(i): return i.get('pg', 0) != 0 and modp is not None and inside(i['r'], modp)
    states = {'osc': [('sound', 1), ('sound_smp', 2), ('sound_alg', 4), ('sound_say', 8), ('sound_grn', 16), ('sound_cls', 32), ('sound_gt', 64), ('sound_pwm', 128), ('sound_hs', 256), ('sound_va', 512), ('sound_chip', 1024)], 'mod': [('sound', 1), ('sound_m1', 2), ('sound_m2', 4), ('sound_m3', 8), ('sound_m4', 16), ('sound_m5', 32)], 'fil': [('sound', 1), ('sound_fr', 2)]}
    for reg, test, tag, full in (('osc', in_osc, 0x100000, 2047), ('mod', in_mod, 0x1000, 63), ('fil', in_fil, 0x10000, 3)):
        seen = {}  # signature -> [item, mask]
        for pg, bit in states[reg]:
            for i in L[pg]['items']:
                if not test(i): continue
                s = sig(i)
                if s in seen: seen[s][1] |= bit
                else: seen[s] = [i, bit]
        for s, (i, mask) in seen.items():
            i['var'] = 0 if mask == full else (tag | mask)
        extra = [i for s, (i, mask) in seen.items() if not any(i is b for b in base)]
        base.extend(extra)
emit('sound', L['sound']['items'], True)
for p in PAGES:
    if p in L: emit(p, L[p]['items'], False)
W = L['sound']['w']; H = L['sound']['h']
h = '// Generated by tools/gen_layout.py from the mockup itself (tools/extract_layout.py). Do not edit by hand.\n#pragma once\n#include <cstdint>\nnamespace wwl {\n'
h += 'constexpr float kW = %.1ff, kH = %.1ff;\n' % (W, H)
h += '// var: 0 = always shown; 0x100000 | bits = oscillator panel (1 wavetable mode, 2 sample mode, 4 algorithm mode, 8 Speech, 16 granular mode, 32 Classic, 64 Grain or Formant Table, 128 Wavetable PWM, 256 HyperSaw, 512 VA Algo, 1024 Retro Chip); 0x10000 | bits = filter panel (1 filters 1 to 3, 2 the R tab); 0x1000 | bits = modulator panel (1 ADSR, 2 Draw, 4 LFO, 8 Random, 16 Komplex, 32 Path)\n'
h += 'struct Box { int page; float x, y, w, h; uint32_t bg, bc; float bw, rad, op; int grp, var; };\n'
h += 'struct Text { int page; float x, y, w, h; const char* s; float fs; int fw; uint32_t col; int mono, up; float ls, op; int grp, dyn, var; };\n'
h += 'struct Ctl { int page; char type; const char* key; float x, y, w, h, cx, cy, cw, ch; const char* label; const char* tip; int grp, a, b; float lfs, vfs; int var; };\n'
h += 'struct Cell { float x, y, w, h; const char* s; };\nstruct Key { float x, y, w, h; int black, note; };\n'
h += 'inline const Box kBoxes[] = {\n  ' + ',\n  '.join(boxes) + '\n};\n'
h += 'inline const Text kTexts[] = {\n  ' + ',\n  '.join(texts) + '\n};\n'
h += 'inline const Ctl kCtls[] = {\n  ' + ',\n  '.join(ctls) + '\n};\n'
h += 'inline const Cell kCells[] = {\n  ' + ',\n  '.join(cells) + '\n};\n'
h += 'inline const Key kKeys[] = {\n  ' + ',\n  '.join('{%.1ff, %.1ff, %.1ff, %.1ff, %d, %d}' % (k[0][0], k[0][1], k[0][2], k[0][3], k[1], k[2]) for k in keys) + '\n};\n'
h += '// what Zoom shows on the Sound page (the other pages are shown in quarters)\nstruct ZoomArea { const char* name; float x, y, w, h; };\ninline const ZoomArea kZoom[] = { ' + ', '.join('{%s, %.1ff, %.1ff, %.1ff, %.1ff}' % (esc(z[0]), *z[1:]) for z in L['zoom']) + ' };\nconstexpr int kNumZoom = %d;\n' % len(L['zoom'])
h += 'constexpr int kNumBoxes = %d, kNumTexts = %d, kNumCtls = %d, kNumCells = %d, kNumKeys = %d;\n}\n' % (len(boxes), len(texts), len(ctls), len(cells), len(keys))
open('src/Layout.h', 'w').write(h)
import collections
print(len(boxes), 'boxes', len(texts), 'texts', len(ctls), 'ctls', len(cells), 'cells', len(keys), 'keys')
print(collections.Counter(re.search(r"'(.)'", c).group(1) for c in ctls))
