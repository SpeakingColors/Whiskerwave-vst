#!/usr/bin/env python3
"""Builds data/ww-samples.bin, the few sampled instruments compiled into WhiskerWave.
Format (same as the SupurrSaw packs): b"S87I", <II version, jsonLen>, JSON {instruments:[{name, gain, zones:[{root,tune,ls,le,lo,hi,vlo,vhi}]}]},
then per zone <I len> + a FLAC blob (mono).
Usage: make_sample_pack.py <supurrrsaw-vst clone> data/ww-samples.bin"""
import json, struct, subprocess, sys, tempfile, os
src, out = sys.argv[1], sys.argv[2]

def read_pack(p):
    d = open(p, 'rb').read(); _, jl = struct.unpack_from('<II', d, 4); j = json.loads(d[12:12 + jl]); pos = 12 + jl; blobs = []
    for ins in j['instruments']:
        bl = []
        for z in ins['zones']:
            n, = struct.unpack_from('<I', d, pos); bl.append(d[pos + 4:pos + 4 + n]); pos += 4 + n
        blobs.append(bl)
    return j, blobs

def to_mono_flac(data, gain_db=0.0, peak=None):
    with tempfile.TemporaryDirectory() as t:
        a, b = os.path.join(t, 'in'), os.path.join(t, 'o.flac'); open(a, 'wb').write(data)
        flt = 'volume=%gdB' % gain_db
        if peak is not None: flt = 'volume=%g' % peak
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', a, '-ac', '1', '-af', flt, '-c:a', 'flac', '-compression_level', '8', '-sample_fmt', 's16', b], check=True)
        return open(b, 'rb').read()

j, blobs = read_pack(os.path.join(src, 'assets/instruments.bin'))
pick = {'Meow1 Piano 1': 'Dance Piano', 'Meow1 Synth Pizz Long': 'Synth Pizz'}  # neutral names, no model names
outI, outB = [], []
for ins, bl in zip(j['instruments'], blobs):
    if ins['name'] not in pick: continue
    g = float(ins.get('gain', 0) or 0); zs = []
    for z, b in zip(ins['zones'], bl):
        zs.append({'len': z['len'], 'root': z['root'], 'tune': z.get('tune', 0), 'ls': z.get('loopStart', 0), 'le': z.get('loopEnd', 0), 'lo': z['lo'], 'hi': z['hi'], 'vlo': 0, 'vhi': 127})
        outB.append(to_mono_flac(b, g))
    outI.append({'name': pick[ins['name']], 'zones': zs})
# Aah stab: one zone, root F#4 (66); MEASURED with the same pitch detector as the synth (YIN 30 ms after the attack): 2 cents flat, so no tune
wav = open(os.path.join(src, 'assets/samples/choir_stab_classic.wav'), 'rb').read()
outI.append({'name': 'Aah Stab', 'zones': [{'len': 144000, 'root': 66, 'tune': 0, 'ls': 0, 'le': 0, 'lo': 0, 'hi': 127, 'vlo': 0, 'vhi': 127}]})
outB.append(to_mono_flac(wav, peak=0.64))  # the source peaks at +2.9 dBFS; 0.64 brings it to about -1 dBFS
# remove the 620 Hz blip at 150 ms (tools/sample_repair.py); run tools/repair_samples.py on the written pack
REPAIR_AFTER = True
js = json.dumps({'instruments': outI}, separators=(',', ':')).encode()
with open(out, 'wb') as f:
    f.write(b'S87I' + struct.pack('<II', 1, len(js)) + js)
    for b in outB: f.write(struct.pack('<I', len(b)) + b)
print(out, os.path.getsize(out), [(i['name'], len(i['zones'])) for i in outI])
if REPAIR_AFTER: subprocess.run([sys.executable, os.path.join(os.path.dirname(__file__), 'repair_samples.py'), out], check=True)
