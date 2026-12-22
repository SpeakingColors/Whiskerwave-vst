var insine = 0;
// JS reference for tests/parity_render.cpp. Usage: node tools/parity_js.js /path/to/ww-dsp.js init|wonder
const fs = require('fs'); const G = {};
// the same random numbers as the plugin (src/Mod.h Rng: xorshift64 from the same seed), so random features compare exactly
{ let st = 0x9E3779B97F4A7C15n; const M = (1n << 64n) - 1n; Math.random = () => { st ^= (st << 13n) & M; st ^= st >> 7n; st ^= (st << 17n) & M; return Number(st >> 11n) / 9007199254740992; }; }
new Function('G', fs.readFileSync(process.argv[2], 'utf8') + ';WWMAKE(G);')(G);
const ov = process.argv[3] || '';
const e = new G.Engine(44100);
for (const k in G.PR) e.pv[k] = G.PR[k].d;
e.pv.master = 3; e.pv.lim = 0; e.pv['a.anl'] = .2; e.pv['b.anl'] = .2; e.pv['c.anl'] = .2;
let note = 57, chord = null; const slots = [];
for (const it of ov.split(';')) { if (!it) continue; const eq = it.indexOf('='), k = it.slice(0, eq), v = parseFloat(it.slice(eq + 1));
  if (k === 'insine') { insine = v; continue; }
  if (k === 'lane') { const l = it.slice(5).split(',').map(Number); const q = G.seqNew(); q.len = l.length; l.forEach((x, i) => q.lane[0][i] = x); e.msg({ t: 'seq', seq: q }); } else if (k === 'smp' || k === 'smps') { const st = k === 'smps', nz = v | 0, z = []; for (let i = 0; i < nz; i++) { const root = 48 + 12 * i, f = 440 * Math.pow(2, (root - 69) / 12), d = new Float32Array(44100); for (let j = 0; j < 44100; j++) d[j] = Math.sin(2 * Math.PI * f * j / 44100) * .6 + Math.sin(4 * Math.PI * f * j / 44100) * .3 * Math.exp(-j / 20000); const sdv = st ? new Float32Array(44100) : null; if (st) for (let j = 0; j < 44100; j++) sdv[j] = Math.sin(3 * Math.PI * f * j / 44100) * .25; z.push({ d, sd: sdv, sr: 44100, root, tune: 0, lo: i ? 48 + 12 * i - 5 : 0, hi: i < nz - 1 ? 48 + 12 * i + 6 : 127, vlo: 0, vhi: 127, ls: 11025, le: 33075 }); } for (let o = 0; o < 3; o++) e.msg({ t: 'sample', o, z }); } else if (k === 'chord') chord = it.slice(6).split(',').map(Number); else if (k === 'note') note = v; else if (k === 'slot') { const vi = it.indexOf('@'), vsrc = vi >= 0 ? it.slice(vi + 1) : ''; const m = (vi >= 0 ? it.slice(5, vi) : it.slice(5)).match(/^(\w+)>([\w.]+):(-?[\d.]+)(?::(\d):(\d):([\d.]+))?$/); slots.push({ s: m[1], d: m[2], a: parseFloat(m[3]), u: m[4] ? +m[4] : 0, c: m[5] ? +m[5] : 0, sm: m[6] ? +m[6] : 0, v: vsrc }); } else { if (!(k in G.PR)) throw new Error('unknown ' + k); e.pv[k] = v; } }
for (const k in e.pv) e.setParam(k, e.pv[k]);
e.msg({ t: 'slots', s: slots }); for (const n of (chord || [note])) e.msg({ t: 'on', n, v: .8 });
const N = Math.floor(4 * 44100 / 2048) * 2048, L = new Float32Array(N), R = new Float32Array(N), bl = new Float32Array(2048), br = new Float32Array(2048);
const INS = typeof insine === 'number' ? insine : 0, IL = new Float32Array(2048); // insine=<Hz>: a test input (sine at half level, with a 4 Hz on/off gate) for the Input follower and Input modulation
for (let b = 0; b < N / 2048; b++) { if (INS) { for (let i = 0; i < 2048; i++) { const t = (b * 2048 + i) / 44100; IL[i] = Math.sin(2 * Math.PI * INS * t) * .5 * (Math.floor(t * 8) % 2 ? 0 : 1); } e.setInput(IL, IL); } e.process(bl, br, 2048); L.set(bl, b * 2048); R.set(br, b * 2048); }
function fft(re, im) { const n = re.length; for (let i = 1, j = 0; i < n; i++) { let b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { [re[i], re[j]] = [re[j], re[i]]; [im[i], im[j]] = [im[j], im[i]]; } } for (let len = 2; len <= n; len <<= 1) { const a = -2 * Math.PI / len, wr = Math.cos(a), wi = Math.sin(a); for (let i = 0; i < n; i += len) { let cr = 1, ci = 0; for (let k = 0; k < len / 2; k++) { const u = i + k, v = i + k + len / 2; const tr = re[v] * cr - im[v] * ci, ti = re[v] * ci + im[v] * cr; re[v] = re[u] - tr; im[v] = im[u] - ti; re[u] += tr; im[u] += ti; const t = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = t; } } } }
let pk = 0, ss = 0, sd = 0; for (let i = 0; i < N; i++) { pk = Math.max(pk, Math.abs(L[i]), Math.abs(R[i])); ss += (L[i] * L[i] + R[i] * R[i]) / 2; sd += (L[i] - R[i]) * (L[i] - R[i]) / 4; }
const s0 = Math.floor(N * .3), W = 16384, re = new Float64Array(W), im = new Float64Array(W);
for (let i = 0; i < W; i++) { const w = .5 - .5 * Math.cos(2 * Math.PI * i / W); re[i] = (L[s0 + i] + R[s0 + i]) * .5 * w; } fft(re, im);
let tot = 0, cen = 0, b1 = 0, b2 = 0, b3 = 0;
for (let k = 1; k < W / 2; k++) { const f = k * 44100 / W, m = re[k] * re[k] + im[k] * im[k]; tot += m; cen += m * f; if (f < 500) b1 += m; else if (f < 2000) b2 += m; else if (f < 8000) b3 += m; }
const db = x => 10 * Math.log10(x / tot + 1e-12);
console.log(`peak ${pk.toFixed(2)} rms ${(10 * Math.log10(ss / N + 1e-12)).toFixed(1)}dB centroid ${Math.round(cen / tot)}Hz <500 ${db(b1).toFixed(0)} 0.5-2k ${db(b2).toFixed(0)} 2-8k ${db(b3).toFixed(0)} side ${(10 * Math.log10(sd / N + 1e-12)).toFixed(1)}dB`);
