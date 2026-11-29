/* ================= Purrrverb inside the rack =================
   The reverb engine of our Purrrverb plugin (repo SpeakingColors/Purrrverb, AGPL-3.0-or-later, copy of commit c448241): Dattorro style plate,
   8 line hall, Velvet, Room, Chamber, Arena, Spring, Gated and Reverse, two shimmer voices and the Lexicat hall engine side by side.
   The C++ plugin uses the same engine from src/PurrReverb.h. */
const PURR=(function(){
function DL() { this.buf = new Float32Array(8); this.n = 8; this.w = 0; }
DL.prototype.prepare = function (m) { this.n = m + 4; this.buf = new Float32Array(this.n); this.w = 0; };
DL.prototype.clear = function () { this.buf.fill(0); };
DL.prototype.push = function (x) { this.buf[this.w] = x; if (++this.w >= this.n) this.w = 0; };
DL.prototype.read = function (d) { var p = this.w - d, n = this.n; while (p < 0) p += n; var i = p | 0, j = i + 1; if (j >= n) j = 0; var f = p - i; return this.buf[i] * (1 - f) + this.buf[j] * f; };
DL.prototype.readInt = function (d) { var i = this.w - d, n = this.n; while (i < 0) i += n; return this.buf[i]; };
DL.prototype.capacity = function () { return this.n - 4; };

function AP() { this.dl = new DL(); this.len = 1; }
AP.prototype.prepare = function (len, maxMod) { this.len = len; this.dl.prepare(len + (maxMod || 0) + 2); };
AP.prototype.clear = function () { this.dl.clear(); };
AP.prototype.readInt = function (d) { return this.dl.readInt(d); };
AP.prototype.tick = function (x, g, mod) { var d = this.dl.read(this.len + (mod || 0)), v = x - g * d; this.dl.push(v); return d + g * v; };

var TWO_PI = 6.283185307179586;
function Plate() { this.sr = 48000; this.k = 1.6; this.lp = [0, 0]; this.fb = [0, 0]; this.lfo = 0; this.pre = new DL(); this.d1 = [new DL(), new DL()]; this.d2 = [new DL(), new DL()]; this.inA = [new AP(), new AP(), new AP(), new AP()]; this.ap1 = [new AP(), new AP()]; this.ap2 = [new AP(), new AP()]; this.oL = 0; this.oR = 0; }
Plate.prototype.sc = function (n) { return Math.max(2, Math.round(n * this.k)); };
Plate.prototype.prepare = function (sr) {
  this.sr = sr; this.k = sr / 29761; var sc = this.sc.bind(this), idl = [142, 107, 379, 277], b;
  this.pre.prepare(Math.floor(0.5 * sr)); for (var i = 0; i < 4; i++) this.inA[i].prepare(sc(idl[i]));
  for (b = 0; b < 2; b++) { this.ap1[b].prepare(sc(b ? 908 : 672), 64); this.d1[b].prepare(sc(b ? 4217 : 4453) + 8); this.ap2[b].prepare(sc(b ? 2656 : 1800), sc(300)); this.d2[b].prepare(sc(b ? 3163 : 3720) + 8); }
  this.reset();
};
Plate.prototype.reset = function () { this.pre.clear(); this.inA.forEach(function (a) { a.clear(); }); for (var b = 0; b < 2; b++) { this.ap1[b].clear(); this.d1[b].clear(); this.ap2[b].clear(); this.d2[b].clear(); this.lp[b] = 0; this.fb[b] = 0; } this.lfo = 0; };
Plate.prototype.process = function (inL, inR, p) {
  var sr = this.sr, k = this.k, sc = this.sc.bind(this); this.pre.push(0.5 * (inL + inR));
  var x = p.preDelayMs > 0 ? this.pre.read(Math.max(1, p.preDelayMs * 0.001 * sr)) : this.pre.readInt(1);
  var damp = Math.exp(-TWO_PI * p.dampHz / sr);
  x = this.inA[0].tick(x, 0.75); x = this.inA[1].tick(x, 0.75); x = this.inA[2].tick(x, 0.625); x = this.inA[3].tick(x, 0.625);
  var decay = Math.min(0.97, 0.2 + 0.77 * p.decay);
  this.lfo += TWO_PI * 0.8 / sr; if (this.lfo > TWO_PI) this.lfo -= TWO_PI;
  var mod = p.modDepth * 16 * k * Math.sin(this.lfo), nb = [0, 0];
  for (var b = 0; b < 2; b++) {
    var inn = x + decay * this.fb[1 - b], s = this.ap1[b].tick(inn, -0.7, b ? -mod : mod); this.d1[b].push(s);
    var v = this.d1[b].read(sc(b ? 4217 : 4453)); this.lp[b] = v * (1 - damp) + this.lp[b] * damp;
    var t = this.ap2[b].tick(this.lp[b] * decay, 0.5); this.d2[b].push(t); nb[b] = this.d2[b].read(sc(b ? 3163 : 3720));
  }
  this.fb[0] = nb[0]; this.fb[1] = nb[1];
  var d1 = this.d1, d2 = this.d2, a2 = this.ap2;
  this.oL = 0.3 * (d1[0].readInt(sc(266)) + d1[0].readInt(sc(2974)) - a2[0].readInt(sc(1913)) + d2[0].readInt(sc(1996)) - d1[1].readInt(sc(1990)) - a2[1].readInt(sc(187)) - d2[1].readInt(sc(1066)));
  this.oR = 0.3 * (d1[1].readInt(sc(353)) + d1[1].readInt(sc(3627)) - a2[1].readInt(sc(1228)) + d2[1].readInt(sc(2673)) - d1[0].readInt(sc(2111)) - a2[0].readInt(sc(335)) - d2[0].readInt(sc(121)));
};

var HN = 8, HLINES = [29.7, 37.1, 41.1, 43.7, 53.3, 59.9, 67.7, 71.3], HDIFF = [5.1, 7.7, 11.3, 13.9];
function Hall() { this.sr = 48000; this.lp = new Float32Array(HN); this.ph = 0; this.dl = []; for (var i = 0; i < HN; i++) this.dl.push(new DL()); this.pre = new DL(); this.dL = []; this.dR = []; for (i = 0; i < 4; i++) { this.dL.push(new AP()); this.dR.push(new AP()); } this.y = new Float32Array(HN); this.oL = 0; this.oR = 0; }
Hall.prototype.prepare = function (sr) { this.sr = sr; for (var i = 0; i < HN; i++) this.dl[i].prepare(Math.floor(0.25 * sr)); for (i = 0; i < 4; i++) { this.dL[i].prepare(Math.floor(HDIFF[i] * 0.001 * sr)); this.dR[i].prepare(Math.floor((HDIFF[i] + 1.7) * 0.001 * sr)); } this.pre.prepare(Math.floor(0.5 * sr)); this.reset(); };
Hall.prototype.reset = function () { for (var i = 0; i < HN; i++) { this.dl[i].clear(); this.lp[i] = 0; } for (i = 0; i < 4; i++) { this.dL[i].clear(); this.dR[i].clear(); } this.pre.clear(); this.ph = 0; };
Hall.prototype.process = function (inL, inR, p) {
  var sr = this.sr; this.pre.push(0.5 * (inL + inR));
  var x = p.preDelayMs > 0 ? this.pre.read(Math.max(1, p.preDelayMs * 0.001 * sr)) : this.pre.readInt(1), dl = x, dr = x, i;
  for (i = 0; i < 4; i++) { dl = this.dL[i].tick(dl, 0.6); dr = this.dR[i].tick(dr, 0.6); }
  var rt60 = 0.3 + 9.7 * p.decay * p.decay, damp = Math.exp(-TWO_PI * p.dampHz / sr);
  this.ph += TWO_PI * 0.37 / sr; if (this.ph > TWO_PI) this.ph -= TWO_PI;
  var y = this.y, sum = 0;
  for (i = 0; i < HN; i++) {
    var len = HLINES[i] * 0.001 * sr * p.size; len = Math.min(len, this.dl[i].capacity() - 40);
    var mod = p.modDepth * 6 * Math.sin(this.ph * (1 + 0.13 * i) + i), v = this.dl[i].read(Math.max(2, len + mod)), g = Math.pow(10, -3 * (len / sr) / rt60);
    this.lp[i] = v * (1 - damp) + this.lp[i] * damp; y[i] = this.lp[i] * g; sum += y[i];
  }
  var mix = sum * (2 / HN);
  for (i = 0; i < HN; i++) { var inn = (i % 2 ? dr : dl) * 0.5; this.dl[i].push(y[i] - mix + inn); }
  var oL = 0, oR = 0; for (i = 0; i < HN; i++) { var s = y[i] * ((i & 2) ? -1 : 1); if (i % 2) oR += s; else oL += s; }
  this.oL = oL * 0.5; this.oR = oR * 0.5;
};


/* Lexicat: our own hall engine with five modes. Same structure as the plugin's LexReverb. */
var LXL = [31.3, 37.9, 43.1, 47.9, 53.9, 61.1, 67.3, 73.9], LXA = [5.3, 7.1, 8.9, 10.7, 6.1, 9.7, 11.3, 12.9], LXD = [4.7, 6.9, 10.3, 14.3], LXE = [11, 17.5, 26, 38], LXG = [0.8, 0.65, 0.5, 0.4], LXLEVEL = 1.9, LXM = [{ size: 1, move: 0.25, df: 0, early: 1, sm: 1, lv: 1 }, { size: 1, move: 1, df: 0, early: 1, sm: 1, lv: 1 }, { size: 0.55, move: 0.3, df: 0.9, early: 0.25, sm: 0.2, lv: 0.66 }, { size: 0.72, move: 0.4, df: 0.8, early: 1.2, sm: 0.3, lv: 0.52 }, { size: 0.42, move: 0.15, df: 0.7, early: 1.4, sm: 0.2, lv: 0.41 }];
function Lex() {
  var i; this.sr = 48000; this.dl = []; this.ap = []; this.dL = []; this.dR = []; for (i = 0; i < 8; i++) { this.dl.push(new DL()); this.ap.push(new AP()); } for (i = 0; i < 4; i++) { this.dL.push(new AP()); this.dR.push(new AP()); }
  this.raw = new DL(); this.iL = new DL(); this.iR = new DL(); this.pL = new DL(); this.pR = new DL();
  this.lp = new Float32Array(8); this.lo = new Float32Array(8); this.ph = new Float32Array(8); this.a = new Float32Array(8); this.b = new Float32Array(8); this.rng = new Uint32Array(8); this.y = new Float32Array(8);
  this.eph = new Float32Array(4); this.ea = new Float32Array(4); this.eb = new Float32Array(4); this.erng = new Uint32Array(4); this.oL = 0; this.oR = 0;
}
Lex.prototype.rnd = function (i) { this.rng[i] = (Math.imul(this.rng[i], 1664525) + 1013904223) >>> 0; return ((this.rng[i] >>> 8) & 0xFFFF) / 32768 - 1; };
Lex.prototype.ernd = function (j) { this.erng[j] = (Math.imul(this.erng[j], 1664525) + 1013904223) >>> 0; return ((this.erng[j] >>> 8) & 0xFFFF) / 32768 - 1; };
Lex.prototype.prepare = function (sr) {
  var i; this.sr = sr; for (i = 0; i < 8; i++) { this.dl[i].prepare(Math.floor(0.32 * sr)); this.ap[i].prepare(Math.floor(LXA[i] * 0.001 * sr), Math.floor(0.003 * sr) + 8); }
  for (i = 0; i < 4; i++) { this.dL[i].prepare(Math.floor(LXD[i] * 0.001 * sr), 40); this.dR[i].prepare(Math.floor((LXD[i] + 1.9) * 0.001 * sr), 40); }
  this.raw.prepare(Math.floor(0.3 * sr)); this.iL.prepare(Math.floor(0.5 * sr)); this.iR.prepare(Math.floor(0.5 * sr)); this.pL.prepare(Math.floor(0.5 * sr)); this.pR.prepare(Math.floor(0.5 * sr)); this.reset();
};
Lex.prototype.reset = function () {
  var i, j; for (i = 0; i < 8; i++) { this.dl[i].clear(); this.ap[i].clear(); this.lp[i] = 0; this.lo[i] = 0; this.rng[i] = Math.imul(0x9E3779B9, i + 1) >>> 0; this.ph[i] = i / 8; this.a[i] = this.rnd(i); this.b[i] = this.rnd(i); }
  for (i = 0; i < 4; i++) { this.dL[i].clear(); this.dR[i].clear(); }
  this.raw.clear(); this.iL.clear(); this.iR.clear(); this.pL.clear(); this.pR.clear();
  for (j = 0; j < 4; j++) { this.eph[j] = 0.25 * j; this.erng[j] = Math.imul(0x85EBCA6B, j + 7) >>> 0; this.ea[j] = this.ernd(j); this.eb[j] = this.ernd(j); }
};
function c01(v) { return Math.max(0, Math.min(1, v)); }
Lex.prototype.process = function (inL, inR, p) {
  var sr = this.sr, i, k, j;
  this.raw.push(0.5 * (inL + inR)); this.pL.push(inL); this.pR.push(inR);
  var xl = inL, xr = inR; if (p.preDelayMs > 0) { var pd = Math.max(1, p.preDelayMs * 0.001 * sr); xl = this.pL.read(pd); xr = this.pR.read(pd); }
  var mdl = LXM[Math.max(0, Math.min(4, p.lexMode | 0))], diffE = Math.max(c01(p.diffusion), mdl.df), sizeE = p.size * mdl.size;
  var dg = 0.2 + 0.55 * diffE; for (i = 0; i < 4; i++) { xl = this.dL[i].tick(xl, dg); xr = this.dR[i].tick(xr, dg); }
  this.iL.push(xl); this.iR.push(xr);
  var winMs = 3 + 190 * c01(p.spread) * c01(p.spread), sh = c01(p.shape * mdl.sm), il = 0, ir = 0, ws = 0;
  for (k = 0; k < 8; k++) { var w = (1 - sh) * (k === 0 ? 1 : 0) + sh * (k + 1) / 36, dly = Math.max(1, winMs * 0.001 * sr * k / 7); il += w * this.iL.read(dly); ir += w * this.iR.read(dly); ws += w; }
  il /= ws; ir /= ws;
  var rt60 = 0.3 + 9.7 * p.decay * p.decay, bass = Math.max(0.3, Math.min(3, p.bass)), damp = Math.exp(-TWO_PI * p.dampHz / sr), kx = 1 - Math.exp(-TWO_PI * Math.min(p.xoverHz, 0.45 * sr) / sr);
  var mv = mdl.move, spinHz = 0.05 + (0.7 + 0.9 * mv) * p.spin, wanderS = (0.0012 + 0.0073 * mv) * c01(p.wander) * sr * (0.5 + 0.5 * sizeE), apg = 0.3 + 0.3 * diffE, y = this.y, sum = 0;
  for (i = 0; i < 8; i++) {
    this.ph[i] += spinHz * (0.75 + 0.07 * i) / sr; if (this.ph[i] >= 1) { this.ph[i] -= 1; this.a[i] = this.b[i]; this.b[i] = this.rnd(i); }
    var t = this.ph[i]; t = t * t * (3 - 2 * t); var md = this.a[i] + (this.b[i] - this.a[i]) * t;
    var len = LXL[i] * 0.001 * sr * sizeE; len = Math.min(len, this.dl[i].capacity() - 2 * wanderS - 8);
    var v = this.dl[i].read(Math.max(2, len + wanderS * md)); v = this.ap[i].tick(v, apg, -0.25 * wanderS * md);
    var lenS = (len + LXA[i] * 0.001 * sr) / sr, gMid = Math.min(0.9995, Math.pow(10, -3 * lenS / rt60)), gLow = Math.min(0.9995, Math.pow(10, -3 * lenS / (rt60 * bass)));
    this.lp[i] = v * (1 - damp) + this.lp[i] * damp; this.lo[i] += kx * (this.lp[i] - this.lo[i]);
    y[i] = this.lo[i] * gLow + (this.lp[i] - this.lo[i]) * gMid; sum += y[i];
  }
  var mk = sum * (2 / 8); for (i = 0; i < 8; i++) this.dl[i].push(y[i] - mk + (i % 2 ? ir : il) * 0.5);
  var oL = 0, oR = 0; for (i = 0; i < 8; i++) { var s2 = y[i] * ((i & 2) ? -1 : 1); if (i % 2) oR += s2; else oL += s2; }
  oL *= 0.5 * LXLEVEL * mdl.lv; oR *= 0.5 * LXLEVEL * mdl.lv;
  var lvl = Math.min(1, 0.9 * c01(p.early) * mdl.early);
  for (j = 0; j < 4; j++) {
    this.eph[j] += spinHz * 0.6 / sr; if (this.eph[j] >= 1) { this.eph[j] -= 1; this.ea[j] = this.eb[j]; this.eb[j] = this.ernd(j); }
    var te = this.eph[j]; te = te * te * (3 - 2 * te); var em = this.ea[j] + (this.eb[j] - this.ea[j]) * te;
    var d = LXE[j] * 0.001 * sr * (0.4 + 0.6 * sizeE) + 0.0004 * sr * c01(p.wander) * em, e = this.raw.read(Math.max(2, d)) * lvl * LXG[j];
    if (j % 2) oR += e; else oL += e;
  }
  this.oL = oL; this.oR = oR;
};

function PS() { this.buf = new DL(); this.win = 2880; this.phase = 0; }
PS.prototype.prepare = function (sr, wms) { this.win = (wms || 60) * 0.001 * sr; this.buf.prepare(Math.floor(this.win * 2) + 16); this.phase = 0; };
PS.prototype.reset = function () { this.buf.clear(); this.phase = 0; };
PS.prototype.tick = function (x, ratio) {
  this.buf.push(x); this.phase += (1 - ratio) / this.win; this.phase -= Math.floor(this.phase);
  var p2 = this.phase + 0.5; p2 -= Math.floor(p2); var s1 = Math.sin(Math.PI * this.phase), s2 = Math.sin(Math.PI * p2);
  return s1 * s1 * this.buf.read(Math.max(1, this.phase * this.win + 1)) + s2 * s2 * this.buf.read(Math.max(1, p2 * this.win + 1));
};

function Velvet() { this.a = new Hall(); this.b = new Hall(); this.k = 0.1; this.loL = 0; this.loR = 0; this.oL = 0; this.oR = 0; this.pa = {}; this.pb = {}; }
Velvet.prototype.prepare = function (sr) { this.a.prepare(sr); this.b.prepare(sr); this.k = 1 - Math.exp(-TWO_PI * 1200 / sr); this.reset(); };
Velvet.prototype.reset = function () { this.a.reset(); this.b.reset(); this.loL = this.loR = 0; };
Velvet.prototype.process = function (inL, inR, p) {
  var pa = this.pa, pb = this.pb, kk; for (kk in p) { pa[kk] = p[kk]; pb[kk] = p[kk]; }
  pb.size = p.size * 1.37; pb.modDepth = Math.min(1, p.modDepth * 1.5 + 0.15); pb.dampHz = p.dampHz * 0.8;
  this.a.process(inL, inR, pa); this.b.process(inR, inL, pb);
  var oL = 0.6 * (this.a.oL + this.b.oL), oR = 0.6 * (this.a.oR + this.b.oR), t = Math.max(-1, Math.min(1, p.color)) * 0.7;
  this.loL += this.k * (oL - this.loL); this.loR += this.k * (oR - this.loR);
  this.oL = this.loL * (1 - t) + (oL - this.loL) * (1 + t); this.oR = this.loR * (1 - t) + (oR - this.loR) * (1 + t);
};

/* Spring: two short loops with a chain of allpass filters inside (the boing). special = chirp strength. Mirrors SpringReverb in Reverb.h. */
function Spring() { this.dl = [new DL(), new DL()]; this.lp = [0, 0]; this.ax = [new Float32Array(36), new Float32Array(36)]; this.ay = [new Float32Array(36), new Float32Array(36)]; this.sr = 48000; this.oL = 0; this.oR = 0; }
Spring.prototype.prepare = function (sr) { this.sr = sr; this.dl[0].prepare(Math.floor(0.1 * sr)); this.dl[1].prepare(Math.floor(0.1 * sr)); this.reset(); };
Spring.prototype.reset = function () { for (var c = 0; c < 2; c++) { this.dl[c].clear(); this.lp[c] = 0; this.ax[c].fill(0); this.ay[c].fill(0); } };
Spring.prototype.process = function (inL, inR, p) {
  var sr = this.sr, rt60 = 0.4 + 3.6 * p.decay * p.decay, damp = Math.exp(-TWO_PI * Math.min(p.dampHz, 5000) / sr), a = 0.35 + 0.45 * c01(p.special === undefined ? 0.5 : p.special), inp = [inL, inR], o = [0, 0], c, k;
  for (c = 0; c < 2; c++) {
    var len = (c ? 41 : 34) * 0.001 * sr * (0.7 + 0.3 * Math.min(1.6, Math.max(0.5, p.size))), x = this.dl[c].read(len), ax = this.ax[c], ay = this.ay[c];
    for (k = 0; k < 36; k++) { var y = -a * x + ax[k] + a * ay[k]; ax[k] = x; ay[k] = y; x = y; }
    this.lp[c] += (1 - damp) * (x - this.lp[c]);
    var g = Math.pow(10, -3 * (len / sr) / rt60);
    this.dl[c].push(inp[c] * 0.5 + Math.tanh(this.lp[c] * g)); o[c] = this.lp[c];
  }
  this.oL = o[0] * 1.3; this.oR = o[1] * 1.3;
};
/* Reverse tail: the wet is recorded and played backwards in two crossfaded windows. Mirrors ReverseWet. */
function RevWet() { this.b = [new DL(), new DL()]; this.ph = 0; this.sr = 48000; this.oL = 0; this.oR = 0; }
RevWet.prototype.prepare = function (sr) { this.sr = sr; this.b[0].prepare(Math.floor(2.2 * sr)); this.b[1].prepare(Math.floor(2.2 * sr)); this.reset(); };
RevWet.prototype.reset = function () { this.b[0].clear(); this.b[1].clear(); this.ph = 0; };
RevWet.prototype.process = function (l, r, special) {
  var win = (0.1 + 0.9 * c01(special === undefined ? 0.5 : special)) * this.sr;
  this.b[0].push(l); this.b[1].push(r); this.ph += 1 / win; this.ph -= Math.floor(this.ph);
  var h1 = this.ph, h2 = this.ph + 0.5 - Math.floor(this.ph + 0.5), w1 = Math.sin(Math.PI * h1), w2 = Math.sin(Math.PI * h2);
  this.oL = w1 * w1 * this.b[0].read(2 * win * h1 + 2) + w2 * w2 * this.b[0].read(2 * win * h2 + 2);
  this.oR = w1 * w1 * this.b[1].read(2 * win * h1 + 2) + w2 * w2 * this.b[1].read(2 * win * h2 + 2);
};
/* types: 0 plate, 1 hall, 2 velvet, 3 room, 4 chamber, 5 arena, 6 spring, 7 gated, 8 reverse. Shimmer is its own switch. Lexicat runs side by side with any of them (lexBlend). */
function RUnit() { this.plate = new Plate(); this.hall = new Hall(); this.velvet = new Velvet(); this.lex = new Lex(); this.spring = new Spring(); this.rvw = new RevWet(); this.pp = {}; this.gEnv = 0; this.gG = 0; this.gHold = 0; this.ps = [new PS(), new PS()]; this.qs = [new PS(), new PS()]; this.last = [0, 0]; this.f = [0, 0, 0, 0]; this.sr = 48000; this.oL = 0; this.oR = 0; }
RUnit.prototype.prepare = function (sr) { this.sr = sr; this.plate.prepare(sr); this.hall.prepare(sr); this.velvet.prepare(sr); this.lex.prepare(sr); this.spring.prepare(sr); this.rvw.prepare(sr); this.ps[0].prepare(sr, 80); this.ps[1].prepare(sr, 80); this.qs[0].prepare(sr, 80); this.qs[1].prepare(sr, 80); this.reset(); };
RUnit.prototype.reset = function () { this.plate.reset(); this.hall.reset(); this.velvet.reset(); this.lex.reset(); this.spring.reset(); this.rvw.reset(); this.gEnv = this.gG = 0; this.gHold = 0; this.ps[0].reset(); this.ps[1].reset(); this.qs[0].reset(); this.qs[1].reset(); this.last[0] = this.last[1] = 0; this.f = [0, 0, 0, 0]; };
RUnit.prototype.process = function (inL, inR, s) {
  var shim = !!s.shimmer && (s.shimmerAmount > 0 || s.shimmer2Amount > 0), ratio = Math.pow(2, s.shimmerSemis / 12), fl = inL, fr = inR;
  if (shim) {
    var sg = s.shGain === undefined ? 1 : s.shGain, g = 0.4 * Math.min(1, Math.max(0, s.shimmerAmount)) * sg, g2 = 0.4 * Math.min(1, Math.max(0, s.shimmer2Amount)) * sg;
    if (g + g2 > 0.4) { var kk = 0.4 / (g + g2); g *= kk; g2 *= kk; }
    if ((s.type | 0) === 0 && (s.lexBlend || 0) < 0.5) { var dk = Math.min(1, Math.max(0.25, (1 - s.p.decay) / 0.1)); g *= dk; g2 *= dk; }   /* same as the plugin: the plate loop is nearly closed at the longest decays */
    fl += g * this.ps[0].tick(this.last[0], ratio); fr += g * this.ps[1].tick(this.last[1], ratio);
    if (s.shimmer2Amount > 0) { var r2 = Math.pow(2, s.shimmer2Semis / 12); fl += g2 * this.qs[0].tick(this.last[0], r2); fr += g2 * this.qs[1].tick(this.last[1], r2); }
  }
  var wl = 0, wr = 0, u, bl = Math.min(1, Math.max(0, s.lexBlend || 0)), xl = 0, xr = 0;
  if (bl < 0.999) {
    var ty = s.type | 0, pp = s.p, kk, lv = 1;
    if (ty >= 3 && ty <= 5) {
      pp = this.pp; for (kk in s.p) pp[kk] = s.p[kk];
      if (ty === 3) { pp.size = s.p.size * 0.28; pp.decay = s.p.decay * 0.6; pp.modDepth = s.p.modDepth * 0.4; lv = 0.89; }
      else if (ty === 4) { pp.size = s.p.size * 0.55; pp.decay = s.p.decay * 0.85; pp.dampHz = s.p.dampHz * 0.9; lv = 0.94; }
      else { pp.size = s.p.size * 1.6; pp.decay = 0.35 + 0.65 * s.p.decay; pp.dampHz = s.p.dampHz * 0.55; lv = 1.3; }
    }
    if (ty === 0 || ty === 7) u = this.plate; else if (ty === 2) u = this.velvet; else if (ty === 6) u = this.spring; else u = this.hall;
    u.process(fl, fr, pp); wl = u.oL * lv; wr = u.oR * lv;
    if (ty === 7) {   /* gated: the plate tail is cut a set time after the input stops */
      var ga = Math.max(Math.abs(inL), Math.abs(inR));
      this.gEnv += (ga > this.gEnv ? 1 - Math.exp(-1 / (0.001 * this.sr)) : 1 - Math.exp(-1 / (0.05 * this.sr))) * (ga - this.gEnv);
      if (this.gEnv > 0.03) this.gHold = Math.floor((0.04 + 0.46 * c01(s.p.special === undefined ? 0.5 : s.p.special)) * this.sr); else if (this.gHold > 0) --this.gHold;
      var gt = this.gHold > 0 ? 1 : 0;
      this.gG += (gt > this.gG ? 1 - Math.exp(-1 / (0.002 * this.sr)) : 1 - Math.exp(-1 / (0.012 * this.sr))) * (gt - this.gG);
      wl *= this.gG; wr *= this.gG;
    } else if (ty === 8) { this.rvw.process(wl, wr, s.p.special); wl = this.rvw.oL; wr = this.rvw.oR; }
  }
  var spg = s.spGain === undefined ? 1 : s.spGain; wl *= spg; wr *= spg;
  if (bl > 0.001) { var lxg = s.lxGain === undefined ? 1 : s.lxGain; this.lex.process(fl, fr, s.p); xl = this.lex.oL * lxg; xr = this.lex.oR * lxg; }
  this.last[0] = Math.tanh(wl * (1 - bl) + xl * bl / LXLEVEL); this.last[1] = Math.tanh(wr * (1 - bl) + xr * bl / LXLEVEL);   /* feedback tap keeps the old loop gain */
  wl = wl * (1 - bl) + xl * bl; wr = wr * (1 - bl) + xr * bl;
  if (s.wetHpHz > 20.5 || s.wetLpHz < 19999) {
    var kh = 1 - Math.exp(-TWO_PI * Math.min(s.wetHpHz, 0.45 * this.sr) / this.sr), kl = 1 - Math.exp(-TWO_PI * Math.min(s.wetLpHz, 0.45 * this.sr) / this.sr), f = this.f;
    f[0] += kl * (wl - f[0]); wl = f[0]; f[1] += kh * (wl - f[1]); wl -= f[1];
    f[2] += kl * (wr - f[2]); wr = f[2]; f[3] += kh * (wr - f[3]); wr -= f[3];
  }
  var lv = s.level === undefined ? 1 : s.level; this.oL = inL * (1 - s.mix) + wl * s.mix * lv; this.oR = inR * (1 - s.mix) + wr * s.mix * lv;
};
return {RUnit:RUnit};})();
class FxPurr{constructor(E){this.E=E;this.u=new PURR.RUnit();this.u.prepare(E.sr);this.s={type:0,p:{},shimmer:true,mix:1,level:1,spGain:1,shGain:1,lxGain:1};}
  proc(L,R,n,P){const s=this.s,p=s.p,u=this.u;s.type=P('type');p.decay=P('decay');p.size=P('size');p.preDelayMs=P('pre');p.dampHz=P('damp');p.modDepth=P('mod');p.color=P('color');p.special=P('special');
    s.shimmerAmount=P('shim');s.shimmerSemis=P('spit');s.shimmer2Amount=P('shim2');s.shimmer2Semis=P('spit2');s.lexBlend=P('lex');p.lexMode=P('lmode');p.bass=P('bass');p.xoverHz=500;p.shape=P('shape');p.spread=.5;p.diffusion=P('diff');p.spin=P('spin');p.wander=.5;p.early=.5;
    s.wetHpHz=P('lc');s.wetLpHz=P('hc');
    for(let i=0;i<n;i++){u.process(L[i],R[i],s);L[i]=u.oL;R[i]=u.oR;}}}
fx('purr','Purrrverb','Space','The reverb engine of our Purrrverb plugin: nine room types, two shimmer voices that feed a pitched copy of the tail back in, and the Lexicat hall engine that can run next to any type.',[
 ['type','Type',0,0,1,{list:['Plate','Hall','Velvet','Room','Chamber','Arena','Spring','Gated','Reverse'],tip:'Plate is dense and bright. Hall is big and smooth. Velvet is two halls at once: the lush synth reverb. Room, Chamber and Arena are the hall at other sizes. Spring boings. Gated cuts the tail off. Reverse plays the tail backwards.'}],
 ['decay','Decay',0,1,.6,{tip:'Length of the tail.'}],['size','Size',.3,2,1,{tip:'Size of the space.'}],['pre','Pre-delay',0,250,20,{u:' ms',tip:'Gap before the reverb starts. Keeps the dry sound clear.'}],
 ['damp','Damping',800,16000,6000,{k:'exp',u:' Hz',tip:'The highs of the tail die away above this.'}],['mod','Modulation',0,1,.5,{tip:'Slow movement inside the tail. More is lusher.'}],
 ['color','Colour',-1,1,0,{tip:'Dark to bright. Works on Velvet.'}],['special','Special',0,1,.5,{tip:'Gated: hold time. Reverse: window length. Spring: how much boing.'}],
 ['shim','Shimmer',0,1,0,{tip:'How much of the pitched tail is fed back into the reverb. 0 is off.'}],['spit','Shimmer pitch',-12,24,12,{k:'int',u:' st',tip:'Pitch of the first shimmer voice. 12 is the classic octave up.'}],
 ['shim2','Shimmer 2',0,1,0,{tip:'Second shimmer voice. 0 is off.'}],['spit2','Shimmer 2 pitch',-12,24,7,{k:'int',u:' st',tip:'Pitch of the second shimmer voice. 7 is a fifth.'}],
 ['lex','Lexicat',0,1,0,{tip:'Blend of the Lexicat hall engine: 0 is the chosen type only, 100% is Lexicat only, in between both run side by side.'}],
 ['lmode','Lexicat mode',0,0,0,{list:['Hall','Random Hall','Plate','Chamber','Room'],tip:'Character of the Lexicat engine.'}],
 ['bass','Bass time',.5,2,1,{tip:'Lexicat: length of the low end of the tail against the mids. Above 1 the bass rings longer.'}],['shape','Shape',0,1,.5,{tip:'Lexicat: 0 the reverb is there at once, higher it builds up slowly.'}],
 ['diff','Diffusion',0,1,.7,{tip:'Lexicat: how fast the echoes get dense.'}],['spin','Spin',0,1,.5,{tip:'Lexicat: speed of the slow random movement.'}],
 ['lc','Low cut',20,1000,120,{k:'exp',u:' Hz',tip:'Removes lows from the reverb only. 20 Hz is off.'}],['hc','High cut',1000,20000,20000,{k:'exp',u:' Hz',tip:'Removes highs from the reverb only. 20 kHz is off.'}]
],FxPurr,.3);G.FxPurr=FxPurr;
