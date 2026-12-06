"""Applies tools/sample_repair.py to the built-in pack in place: python3 tools/repair_samples.py data/ww-samples.bin
(make_sample_pack.py applies the same repair when the pack is rebuilt from the sources)."""
import json, struct, subprocess, sys, tempfile, os
import numpy as np
sys.path.insert(0, os.path.dirname(__file__)); from sample_repair import repair_aah
p = sys.argv[1]; d = open(p, 'rb').read(); ver, jl = struct.unpack_from('<II', d, 4); js = d[12:12 + jl]; j = json.loads(js); pos = 12 + jl; blobs = []
for ins in j['instruments']:
    for z in ins['zones']: n, = struct.unpack_from('<I', d, pos); blobs.append([ins['name'], d[pos + 4:pos + 4 + n]]); pos += 4 + n
with tempfile.TemporaryDirectory() as t:
    for b in blobs:
        if b[0] != 'Aah Stab': continue
        open(t + '/a.flac', 'wb').write(b[1]); subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', t + '/a.flac', '-f', 'f32le', '-ac', '1', t + '/a.f32'], check=True)
        y = repair_aah(np.fromfile(t + '/a.f32', dtype=np.float32)).astype(np.float32); y.tofile(t + '/b.f32')
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ar', '48000', '-ac', '1', '-i', t + '/b.f32', '-c:a', 'flac', '-compression_level', '8', '-sample_fmt', 's16', t + '/b.flac'], check=True)
        b[1] = open(t + '/b.flac', 'rb').read(); print('repaired Aah Stab')
with open(p, 'wb') as f:
    f.write(b'S87I' + struct.pack('<II', ver, len(js)) + js)
    for b in blobs: f.write(struct.pack('<I', len(b[1])) + b[1])
print(p, os.path.getsize(p))
