#!/usr/bin/env python3
"""Writes small test files for the sampler loaders: tests/fixtures/test.sf2 (2 presets, key and velocity zones, a loop,
a stereo pair, tuning, attenuation) and tests/fixtures/sfz/ (an .sfz with a WAV that carries its own loop and an AIFF)."""
import math, struct, os, subprocess, sys
root = sys.argv[1] if len(sys.argv) > 1 else 'tests/fixtures'
def ck(id, data): return id + struct.pack('<I', len(data)) + data + (b'\0' if len(data) & 1 else b'')
def lst(t, *chs): d = t + b''.join(chs); return ck(b'LIST', d)
# samples
s0 = [int(12000 * math.sin(2 * math.pi * i / 100)) for i in range(44100)]                 # 441 Hz at 44.1 kHz, loops every 100
s1 = [int(9000 * ((i * 220 / 32000) % 1 * 2 - 1)) for i in range(16000)]                   # saw 220 Hz at 32 kHz (left)
s2 = [int(-9000 * ((i * 220 / 32000) % 1 * 2 - 1)) for i in range(16000)]                  # its right half (inverted, so a mono mix is silence-free only if mixed wrong)
s2 = [int(5000 * math.sin(2 * math.pi * i * 220 / 32000)) for i in range(16000)]
data, starts = [], []
for s in (s0, s1, s2): starts.append(len(data)); data += s + [0] * 46
smpl = struct.pack('<%dh' % len(data), *data)
def shdr(name, st, en, sl, el, sr, pitch, corr, link, typ): return name.encode().ljust(20, b'\0') + struct.pack('<5IBbHH', st, en, sl, el, sr, pitch, corr, link, typ)
SH = shdr('SineA', starts[0], starts[0] + 44100, starts[0] + 10000, starts[0] + 20000, 44100, 69, 0, 0, 1) + \
     shdr('SawL', starts[1], starts[1] + 16000, starts[1], starts[1], 32000, 57, -5, 2, 4) + \
     shdr('SawR', starts[2], starts[2] + 16000, starts[2], starts[2], 32000, 57, -5, 1, 2) + shdr('EOS', 0, 0, 0, 0, 0, 0, 0, 0, 0)
def g(op, amt): return struct.pack('<Hh', op, amt)
def rg(op, lo, hi): return struct.pack('<HBB', op, lo, hi)
# instrument zones: global (attenuation 60 cB), A low keys from SawL with +1 semitone, B high keys soft vel from SineA looped with root 70,
# C high keys loud vel from SineA looped, loop start +100, +10 cents, D the right half (skipped: mixed into A)
izones = [[g(48, 60)], [rg(43, 0, 64), g(51, 1), g(54, 0), g(53, 1)], [rg(43, 65, 127), rg(44, 0, 100), g(54, 1), g(58, 70), g(53, 0)],
          [rg(43, 65, 127), rg(44, 101, 127), g(2, 100), g(52, 10), g(54, 1), g(53, 0)], [rg(43, 0, 64), g(53, 2)]]
igen, ibag = b'', b''
n = 0
for z in izones: ibag += struct.pack('<HH', n, 0); igen += b''.join(z); n += len(z)
ibag += struct.pack('<HH', n, 0); igen += g(0, 0)
inst = 'Inst1'.encode().ljust(20, b'\0') + struct.pack('<H', 0) + 'EOI'.encode().ljust(20, b'\0') + struct.pack('<H', len(izones))
# presets: 0 "Piano Test" keys 30..100 with -1 semitone; 1 "Second" (bank 1, prog 5) global attenuation 30 then the instrument
pz = [[rg(43, 30, 100), g(51, -1), g(41, 0)], [g(48, 30)], [g(41, 0)]]
pgen, pbag = b'', b''
n = 0
for z in pz: pbag += struct.pack('<HH', n, 0); pgen += b''.join(z); n += len(z)
pbag += struct.pack('<HH', n, 0); pgen += g(0, 0)
def ph(name, prog, bank, bag): return name.encode().ljust(20, b'\0') + struct.pack('<HHHIII', prog, bank, bag, 0, 0, 0)
phdr = ph('Piano Test', 0, 0, 0) + ph('Second', 5, 1, 1) + ph('EOP', 0, 0, 3)
mod = struct.pack('<HHhHH', 0, 0, 0, 0, 0)
info = lst(b'INFO', ck(b'ifil', struct.pack('<HH', 2, 1)), ck(b'isng', b'EMU8000\0'), ck(b'INAM', b'Test font\0'))
sdta = lst(b'sdta', ck(b'smpl', smpl))
pdta = lst(b'pdta', ck(b'phdr', phdr), ck(b'pbag', pbag), ck(b'pmod', mod), ck(b'pgen', pgen), ck(b'inst', inst), ck(b'ibag', ibag), ck(b'imod', mod), ck(b'igen', igen), ck(b'shdr', SH))
body = b'sfbk' + info + sdta + pdta
open(os.path.join(root, 'test.sf2'), 'wb').write(b'RIFF' + struct.pack('<I', len(body)) + body)
# SFZ: C3.wav (sine 130.81 Hz at 48 kHz with a smpl loop 4800..9599), sub/G4.aiff (sine 392 Hz, 16 bit big endian)
def wav(path, sr, f, n, loop=None):
    d = struct.pack('<%dh' % n, *[int(10000 * math.sin(2 * math.pi * f * i / sr)) for i in range(n)])
    fmt = struct.pack('<HHIIHH', 1, 1, sr, sr * 2, 2, 16); chs = ck(b'fmt ', fmt) + ck(b'data', d)
    if loop: chs += ck(b'smpl', struct.pack('<9I', 0, 0, 0, 60, 0, 0, 0, 1, 0) + struct.pack('<6I', 0, 0, loop[0], loop[1], 0, 0))
    open(path, 'wb').write(b'RIFF' + struct.pack('<I', 4 + len(chs)) + b'WAVE' + chs)
sd = os.path.join(root, 'sfz')
wav(os.path.join(sd, 'samples', 'C3.wav'), 48000, 130.8128, 24000, (4800, 9599))
wav('/tmp/g4.wav', 44100, 392.0, 22050)
subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', '/tmp/g4.wav', '-c:a', 'pcm_s16be', os.path.join(sd, 'samples', 'sub', 'G4.aiff')], check=True)
open(os.path.join(sd, 'test.sfz'), 'w').write('''// test map
#define $VOL -6
<control> default_path=samples/
<global> volume=$VOL
<group> lovel=0 hivel=127
<region> sample=C3.wav key=c3 /* own loop from the file */
<region> sample=sub\\G4.aiff lokey=g3 hikey=c5 pitch_keycenter=g4 tune=-20 transpose=1 loop_mode=no_loop offset=100 end=20000
<group> volume=0 lovel=100
<region> sample=C3.wav lokey=0 hikey=47 pitch_keycenter=48 loop_mode=loop_continuous loop_start=1000 loop_end=2999
''')
print('ok')
