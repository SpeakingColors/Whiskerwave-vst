/* Purrr Voice Channel engine, copied unchanged from SpeakingColors/purrrvoicechannel docs/mockup/index.html (same author, AGPL-3.0-or-later). The C++ twin is src/purrvc/VoiceDsp.h. */
function VoiceDSP(sr) {
  var osr = sr * 4, i, j, SUB = 16, PI = Math.PI;
  function bessel(x) { var s = 1, t = 1, k; for (k = 1; k < 40; k++) { var q = x / (2 * k); t *= q * q; s += t; } return s; }
  function halfband(M, beta) { var K = (M - 1) / 2, h = new Float64Array(M), sum = 0, i; for (i = 0; i < M; i++) { var k0 = i - K, v0 = k0 === 0 ? 0.5 : (k0 % 2 === 0 ? 0 : Math.sin(PI * k0 / 2) / (PI * k0)), r0 = k0 / K; h[i] = v0 * bessel(beta * Math.sqrt(Math.max(0, 1 - r0 * r0))) / bessel(beta); sum += h[i]; } var nz = []; for (i = 0; i < M; i++) { h[i] /= sum; if (Math.abs(h[i]) > 1e-12) nz.push(i); } return { M: M, K: K, h: h, nz: new Int32Array(nz), hn: Float64Array.from(nz.map(function (q) { return h[q]; })) }; }
  var H1 = halfband(47, 7), H2 = halfband(17, 6), LAT = H1.K + H2.K / 2;
  var LN = Math.max(8, Math.round(0.0015 * sr)), LMASK = 1023;
  function Ring(M) { return { b: new Float64Array(2 * M), p: 0 }; }
  function push(r, M, v) { r.b[r.p] = v; r.b[r.p + M] = v; r.p = r.p + 1 === M ? 0 : r.p + 1; }
  function dot(r, H) { var s = 0, o = r.p, b = r.b, h = H.hn, nz = H.nz, n = nz.length; for (var q = 0; q < n; q++) s += h[q] * b[o + nz[q]]; return s; }
  function ch() { return { u1: Ring(47), d1: Ring(47), u2: Ring(17), d2: Ring(17), xp: 0, fp: 0, lp: 0, dcx: 0, dcy: 0, lc: 0, vz: new Float64Array(10), sg: 0, bz: new Float64Array(2), hz2: new Float64Array(2), kz: new Float64Array(4), dv: 0, dg: 0, z: new Float64Array(8), tz: new Float64Array(4), hz: new Float64Array(2), fz: new Float64Array(32), f1h: 0, f1l: 0, kin: new Float64Array(4), kout: new Float64Array(4), dl: new Float64Array(1024), gdl: new Float64Array(1024), dp: 0, lv: 0, g1: 0, g2: 0, lb: new Float64Array(LMASK + 1) }; }
  var C = [ch(), ch()];
  var T = { gpos: 0, pad: false, imp: 1200, ph: false, lc: false, tvolt: "normal", tcol: 60, tvoice: 100, eqpos: "pre", eqbyp: false, lg: 0, lf: 150, lq: 0.7, m1g: 0, m1f: 400, m1q: 0.9, m2g: 0, m2f: 3500, m2q: 0.9, hg: 0, hf: 15000, hq: 0.7,
    thr: -20, ratio: 1, ds: 0, dsf: 6000, att: 10, rel: 400, eon: false, ethr: -50, emode: "exp", out: 0, byp: false, tube: "ax7", dsthr: -32, dsw: false, dsl: false, erat: 1.5, eatt: 2, ehys: 4, elook: false, ekhp: 20, eklp: 20000, tvar: 50, tnoise: false, mono: false,
    itrim: 0, makeup: 0, amk: false, mix: 100, knee: 6, schp: 0, link: 100, arel: false, erange: 60, erel: 40, ehold: 0, lim: true, match: false, delta: false, hpon: false, hpf: 80, hps: 1, lpon: false, lpf: 12000, lps: 1 };
  var c = { gdb: 0, odb: 0, imz: 0, lg: 0, lf: 150, lq: Math.log(0.7), m1g: 0, m1f: 400, m1q: Math.log(0.9), m2g: 0, m2f: 3500, m2q: Math.log(0.9), hg: 0, hf: 15000, hq: Math.log(0.7), thr: -20, ratio: 1, latt: Math.log(10), lrel: Math.log(400), ds: 0, ldsf: Math.log(6000), ethr: -48, col: 0.6, cc: 0, gt2: 0, vm: 1, fc: 18000,
    vls: 0, vhs: 0, vlm: 0, vpr: 0, vair: 0, vex: 0, vwd: 0, lhpf: Math.log(80), llpf: Math.log(12000), dsl: 0, itdb: 0, mkdb: 0, mix: 1, knee: 6, lsch: Math.log(100), link: 1, lerel: Math.log(40), amkm: 0, hpm: 0, arm: 0, gmdb: 0,
    lcm: 0, sgn: 1, eqm: 1, cA: 1, cD: 0, dk: 1 };
  var inited = false, toggles = 0, tubeK = 0, curPos = "pre", gateOpen = true, hold = 0, openT = 0, lvE = 0, eg = 0, den = 1e-25, stp0 = 0;
  var gin0 = 1, gin = 1, gout0 = 1, gout = 1, it0 = 1, it1 = 1, mk0 = 1, mk1 = 1;
  var vc = [[1, 0, 0, 0, 0], [1, 0, 0, 0, 0], [1, 0, 0, 0, 0], [1, 0, 0, 0, 0], [1, 0, 0, 0, 0]], lastV = [9, 9, 9, 9, 9], sagA = 0, sagK = 0, bpc = [1, 0, 0, 0, 0], lastDs = -1, eqc = [[1, 0, 0, 0, 0], [1, 0, 0, 0, 0], [1, 0, 0, 0, 0], [1, 0, 0, 0, 0]], tc2 = [[1, 0, 0, 0, 0], [1, 0, 0, 0, 0]], hpc = [1, 0, 0, 0, 0], lastTone = 9, lastHp = -1;
  var st = { toggles: 0, inL: 0, inR: 0, outL: 0, outR: 0, rms: 0, gr: 0, eg: 0, tubeK: 0, lgr: 0, shIn: -120, shOut: -120, off: 0, liIn: -120, liOut: -120, lat: 0, mk: 0 };
  function lin(d) { return Math.pow(10, d / 20); }
  /* ---------- analog matched biquad design (Vicanek): poles by matched z, zeros from the analog magnitude at DC, Nyquist and f0 ---------- */
  function design(type, f, g, Q, fs) { /* type 0 peak, 1 low shelf, 2 high shelf; returns [b0,b1,b2,a1,a2] */
    fs = fs || sr; f = Math.min(Math.max(f, 10), 0.45 * fs); Q = Math.max(Q, 0.05);
    var A = Math.pow(10, g / 40), w0 = 2 * PI * f / fs, wp, zeta, A2 = A * A;
    if (type === 0) { wp = w0; zeta = 1 / (2 * A * Q); } else if (type === 1) { wp = w0 / Math.sqrt(A); zeta = 1 / (2 * Q); } else { wp = w0 * Math.sqrt(A); zeta = 1 / (2 * Q); }
    var e = Math.exp(-zeta * wp), a1, a2 = e * e;
    if (zeta < 1) a1 = -2 * e * Math.cos(wp * Math.sqrt(1 - zeta * zeta)); else a1 = -2 * e * Math.cosh(wp * Math.sqrt(zeta * zeta - 1));
    function mag2(fr) { var O = fr / f, O2 = O * O, n, d;
      if (type === 0) { n = (1 - O2) * (1 - O2) + A2 * O2 / (Q * Q); d = (1 - O2) * (1 - O2) + O2 / (A2 * Q * Q); return n / d; }
      if (type === 1) { n = (A - O2) * (A - O2) + A * O2 / (Q * Q); d = (1 - A * O2) * (1 - A * O2) + A * O2 / (Q * Q); return A2 * n / d; }
      n = (1 - A * O2) * (1 - A * O2) + A * O2 / (Q * Q); d = (A - O2) * (A - O2) + A * O2 / (Q * Q); return A2 * n / d; }
    var A0 = (1 + a1 + a2) * (1 + a1 + a2), A1 = (1 - a1 + a2) * (1 - a1 + a2), A2c = -4 * a2, H0 = mag2(0), Hn = mag2(fs / 2), B0 = A0 * H0, B1 = A1 * Hn, s0 = Math.sqrt(B0), s1 = Math.sqrt(B1), W = (s0 + s1) / 2;
    function fit(fm) { var wm = 2 * PI * fm / fs, ph0 = Math.pow(Math.cos(wm / 2), 2), ph1 = Math.pow(Math.sin(wm / 2), 2), ph2 = 4 * ph0 * ph1, Dm = A0 * ph0 + A1 * ph1 + A2c * ph2, B2 = (mag2(fm) * Dm - B0 * ph0 - B1 * ph1) / ph2, b0 = (W + Math.sqrt(Math.max(0, W * W + B2))) / 2; return [b0, (s0 - s1) / 2, -B2 / (4 * b0), a1, a2]; }
    function errOf(cf) { var m = 0, q, fr, w, cw = 0, sw = 0, nr, ni, dr, di; for (q = 1; q <= 9; q++) { fr = q * 0.05 * fs; w = 2 * PI * fr / fs; cw = Math.cos(w); sw = Math.sin(w); nr = cf[0] + cf[1] * cw + cf[2] * (2 * cw * cw - 1); ni = -(cf[1] * sw + cf[2] * 2 * sw * cw); dr = 1 + cf[3] * cw + cf[4] * (2 * cw * cw - 1); di = -(cf[3] * sw + cf[4] * 2 * sw * cw); var dbv = 10 * Math.log10((nr * nr + ni * ni) / (dr * dr + di * di + 1e-30)) - 10 * Math.log10(mag2(fr)); if (Math.abs(dbv) > m) m = Math.abs(dbv); } return m; }
    var best = fit(f);
    if (f > 0.2 * fs) { var c2 = fit(0.25 * fs), c3 = fit(0.33 * fs), e1 = errOf(best), e2 = errOf(c2), e3 = errOf(c3); if (e2 < e1 && e2 <= e3) best = c2; else if (e3 < e1) best = c3; }
    return best;
  }
  function rbj(kind, f, Q) { /* RBJ 2nd order: 0 high-pass, 1 low-pass, 2 band-pass (0 dB peak) */
    var w = 2 * PI * f / sr, cs = Math.cos(w), al = Math.sin(w) / (2 * Q), ia = 1 / (1 + al);
    if (kind === 0) return [(1 + cs) / 2 * ia, -(1 + cs) * ia, (1 + cs) / 2 * ia, -2 * cs * ia, (1 - al) * ia];
    if (kind === 1) return [(1 - cs) / 2 * ia, (1 - cs) * ia, (1 - cs) / 2 * ia, -2 * cs * ia, (1 - al) * ia];
    return [al * ia, 0, -al * ia, -2 * cs * ia, (1 - al) * ia]; }
  function toneOf(imp) { /* Impedance as a tone control (our own modelling): z -1 (150 Ohm, darker and fuller) .. +1 (3.4 kOhm, brighter and leaner) */
    var z = imp >= 1200 ? Math.log(imp / 1200) / Math.log(3400 / 1200) : Math.log(imp / 1200) / Math.log(1200 / 150); z = Math.max(-1, Math.min(1, z));
    return { z: z, top: 3 * z, body: -1.5 * z }; }
  function toneCoefs(z) { return [design(2, 3500, 3 * z, 0.6), design(0, 220, -1.5 * z, 0.5)]; }
  /* ---------- tube stages: Koren triode model (Koren 2003) solved on a plate load line, tabulated, with 1st order ADAA ----------
     Koren parameters: 12AX7 and 12AU7 from N. Koren, "Improved vacuum tube models for SPICE simulations", Table 1; 12AT7 from a secondary source (GitHub issue Rikarin/Cathode #86).
     Plate current Ip = 2 E1^Ex / Kg1, E1 = (Vp/Kp) ln(1 + exp(Kp (1/mu + Vg / sqrt(Kvb + Vp^2)))). Circuit values, aging and the flavours (Meowlard, Siamese) are OUR voicing. */
  var KP = { ax7: { mu: 100, ex: 1.4, kg1: 1060, kp: 600, kvb: 300 }, au7: { mu: 21.5, ex: 1.3, kg1: 1180, kp: 84, kvb: 300 }, at7: { mu: 60, ex: 1.35, kg1: 590, kp: 300, kvb: 300 } };
  var TSP = { /* k: Koren set, B: supply V, RL: plate load, Vg: bias V, ag: aged, ls/hs: voicing shelf dB at 160 Hz / 5 kHz, fc: bandwidth Hz, sag: supply sag, gt: gain trim dB (our mapping of measured rank), nz: noise rating 1..5 (5 = quietest) */
    au7: { k: "au7", B: 250, RL: 10000, Vg: -8.5, ag: 0, ls: -1, hs: 1.5, fc: 24000, sag: 0, gt: -1.5, nz: 4 },
    au7a: { k: "au7", B: 250, RL: 10000, Vg: -6.5, ag: 1, ls: 3, hs: -4, fc: 11000, sag: 0.2, gt: -1.2, nz: 3 },
    at7: { k: "at7", B: 250, RL: 22000, Vg: -2.5, ag: 0, ls: 1, hs: 2, fc: 21000, sag: 0.05, gt: 0.3, nz: 4 },
    at7a: { k: "at7", B: 250, RL: 22000, Vg: -1.7, ag: 1, ls: 3.5, hs: -5, fc: 9500, sag: 0.3, gt: -0.8, nz: 3 },
    ax7: { k: "ax7", B: 250, RL: 100000, Vg: -1.8, ag: 0, ls: 2.5, hs: 3, fc: 16000, sag: 0.25, gt: 0.5, nz: 5 },
    mw: { k: "ax7", B: 300, RL: 100000, Vg: -1.3, ag: 0, ls: 4, hs: -4, fc: 11000, sag: 0.4, gt: 1.5, nz: 5 },
    tsol: { k: "ax7", B: 250, RL: 150000, Vg: -1.5, ag: 0, ls: 3, hs: 5, fc: 22000, sag: 0.1, gt: 1, nz: 4 },
    jj: { k: "ax7", B: 250, RL: 100000, Vg: -2.2, ag: 0, ls: 3.5, hs: -5.5, fc: 12000, sag: 0.25, gt: 0, nz: 4 },
    sov: { k: "ax7", B: 300, RL: 220000, Vg: -2.6, ag: 0, ls: -1, hs: 4, fc: 22000, sag: 0.02, gt: -0.3, nz: 4 },
    ax7a: { k: "ax7", B: 250, RL: 100000, Vg: -1.1, ag: 1, ls: 3.5, hs: -7, fc: 7500, sag: 0.6, gt: -1.2, nz: 2 } };
  var XM = 16, NT = 4096, HH = 2 * XM / NT, IH = 1 / HH, KIN = 1.0, TB = {}, buildQ = [];
  function koren(p, Vg, Vp) { var e1 = (Vp / p.kp) * Math.log(1 + Math.exp(p.kp * (1 / p.mu + Vg / Math.sqrt(p.kvb + Vp * Vp)))); return e1 > 0 ? 2 * Math.pow(e1, p.ex) / p.kg1 : 0; }
  function planFor(id, hi) { var sp = TSP[id] || TSP.ax7, k = KP[sp.k], p = { mu: k.mu * (sp.ag ? 0.88 : 1), ex: k.ex, kg1: k.kg1 * (sp.ag ? 1.35 : 1), kp: k.kp, kvb: k.kvb }; return { p: p, B: sp.B * (hi ? 1.35 : 1), RL: sp.RL, Vg: sp.Vg }; }
  function solveI(pl, vg, I0) { var lo = 0, hi = pl.B / pl.RL, I = Math.min(Math.max(I0, lo), hi), q; for (q = 0; q < 60; q++) { var h = I - koren(pl.p, vg, pl.B - I * pl.RL); if (h > 0) hi = I; else lo = I; var nI = (lo + hi) / 2; if (hi - lo < 1e-13) { I = nI; break; } I = nI; } return I; }
  function newTable(id, hi) { var pl = planFor(id, hi), I0 = solveI(pl, pl.Vg, 0.001), g = 0, dd = 0.005; g = (solveI(pl, pl.Vg + dd, I0) - solveI(pl, pl.Vg - dd, I0)) * pl.RL / (2 * dd);
    return { id: id, hi: hi, pl: pl, I0: I0, g: g, f: new Float64Array(NT + 1), F: new Float64Array(NT + 1), n: 0, I: I0, done: false }; }
  function buildChunk(tb, cnt) { var i, e = Math.min(NT + 1, tb.n + cnt), pl = tb.pl; for (i = tb.n; i < e; i++) { var x = -XM + i * HH, vin = x * KIN, vg = pl.Vg + (vin < 0 ? vin : 0.4 * Math.tanh(vin / 0.4)), I = solveI(pl, vg, tb.I); tb.I = I; tb.f[i] = (I - tb.I0) * pl.RL / tb.g / KIN; if (i > 0) tb.F[i] = tb.F[i - 1] + HH * (tb.f[i - 1] + tb.f[i]) / 2; }
    tb.n = e; if (e >= NT + 1) tb.done = true; }
  function tabKey(id, hi) { return id + (hi ? "H" : "N"); }
  function tabGet(id, hi, sync) { var k = tabKey(id, hi), tb = TB[k]; if (!tb) { tb = TB[k] = newTable(id, hi); buildQ.push(tb); } if (sync) while (!tb.done) buildChunk(tb, 1024); return tb.done ? tb : null; }
  function buildTick() { if (buildQ.length) { var tb = buildQ[0]; buildChunk(tb, 120); if (tb.done) buildQ.shift(); } }
  var LF = 0, LFF = 0;
  function lk(tb, x) { var t = (x + XM) * IH; if (t <= 0) { LF = tb.f[0]; LFF = tb.F[0] + (x + XM) * tb.f[0]; return; } if (t >= NT) { LF = tb.f[NT]; LFF = tb.F[NT] + (x - XM) * tb.f[NT]; return; } var i = t | 0, fr = t - i, a = tb.f[i], d = tb.f[i + 1] - a; LF = a + fr * d; LFF = tb.F[i] + HH * fr * (a + 0.5 * fr * d); }
  var curId = "ax7", nxtId = "", tw = 0, twStep = 1 / (0.03 * sr), wT = [null, null, null, null], wW = [0, 0, 0, 0], wn = 0, wChg = true, kEff = 0;
  tabGet("ax7", false, true);
  function setWeights() { /* active tables and weights: (current|next) x (normal|high) */
    wn = 0; var ids = nxtId ? [curId, nxtId] : [curId], wi = nxtId ? [1 - tw, tw] : [1], q, hh;
    for (q = 0; q < ids.length; q++) { var tn = tabGet(ids[q], false), th = kEff > 0.0005 ? tabGet(ids[q], true) : null; var kk = th ? kEff : 0; if (!tn) continue; if (wi[q] * (1 - kk) > 0) { wT[wn] = tn; wW[wn++] = wi[q] * (1 - kk); } if (th && wi[q] * kk > 0) { wT[wn] = th; wW[wn++] = wi[q] * kk; } }
    if (!wn) { var t0 = TB[tabKey("ax7", false)]; wT[0] = t0; wW[0] = 1; wn = 1; } wChg = true; }
  function fmixF(x) { var F = 0, q; for (q = 0; q < wn; q++) { lk(wT[q], x); F += wW[q] * LFF; } return F; }
  function fmixf(x) { var f = 0, q; for (q = 0; q < wn; q++) { lk(wT[q], x); f += wW[q] * LF; } return f; }
  var lastKE = -1, pendB = true; function ready() { var ids = nxtId ? [curId, nxtId] : [curId], q; for (q = 0; q < ids.length; q++) { var tn = TB[tabKey(ids[q], false)]; if (!tn || !tn.done) return false; if (kEff > 0.0005) { var th = TB[tabKey(ids[q], true)]; if (!th || !th.done) return false; } } return true; }
  function spec() { return TSP[nxtId || curId] || TSP.ax7; }
  /* K weighting, ITU-R BS.1770 */
  var KS1, KS2; (function () { var f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196, K = Math.tan(PI * f0 / sr), Vh = Math.pow(10, G / 20), Vb = Math.pow(Vh, 0.4996667741545416), a0 = 1 + K / Q + K * K;
    KS1 = [(Vh + Vb * K / Q + K * K) / a0, 2 * (K * K - Vh) / a0, (Vh - Vb * K / Q + K * K) / a0, 2 * (K * K - 1) / a0, (1 - K / Q + K * K) / a0];
    f0 = 38.13547087602444; Q = 0.5003270373238773; K = Math.tan(PI * f0 / sr); a0 = 1 + K / Q + K * K; KS2 = [1, -2, 1, 2 * (K * K - 1) / a0, (1 - K / Q + K * K) / a0]; })();
  function kf(v, z, o) { var y = KS1[0] * v + z[o]; z[o] = KS1[1] * v - KS1[3] * y + z[o + 1]; z[o + 1] = KS1[2] * v - KS1[4] * y; var y2 = KS2[0] * y + z[o + 2]; z[o + 2] = KS2[1] * y - KS2[3] * y2 + z[o + 3]; z[o + 3] = KS2[2] * y - KS2[4] * y2; return y2; }
  var LB = { sIn: 0, sOut: 0, off: 0, sbI: 0, sbO: 0, sbN: 0, rI: [0, 0, 0, 0], rO: [0, 0, 0, 0], nb: 0, cI: new Float64Array(800), sI: new Float64Array(800), cO: new Float64Array(800), sO: new Float64Array(800) };
  var subLen = Math.round(0.1 * sr), stA = 1 - Math.exp(-1 / (1.0 * sr)), offA = 1 - Math.exp(-SUB / (0.8 * sr));
  function binAdd(cnt, sum, ms) { var L = -0.691 + 10 * Math.log10(ms + 1e-20); if (L > -70 && L < 10) { var b = Math.floor((L + 70) * 10); cnt[b]++; sum[b] += ms; } }
  function integ(cnt, sum) { var n = 0, s = 0, b; for (b = 0; b < 800; b++) { n += cnt[b]; s += sum[b]; } if (!n) return -120; var thr = -0.691 + 10 * Math.log10(s / n) - 10, bt = Math.max(0, Math.ceil((thr + 70) * 10)); n = 0; s = 0; for (b = bt; b < 800; b++) { n += cnt[b]; s += sum[b]; } return n ? -0.691 + 10 * Math.log10(s / n) : -120; }
  function resetLoud() { LB.cI.fill(0); LB.sI.fill(0); LB.cO.fill(0); LB.sO.fill(0); LB.sbI = 0; LB.sbO = 0; LB.sbN = 0; LB.nb = 0; LB.rI = [0, 0, 0, 0]; LB.rO = [0, 0, 0, 0]; }
  /* derived per step */
  var lcA = 0, dsA = 0, aA = 0, rA = 0, slope = 0, osA = 0, gOpen = 0, gClose = 0, sAt = 0, sRl = 0, gkH = [1, 0, 0, 0, 0], gkL = [1, 0, 0, 0, 0], lastKh = -1, lastKl = -1, dgA = 0, dgR = 0, dvR = 0, nzs = 12345, dtR = Math.exp(-1 / (0.005 * sr)), NL = Math.min(Math.round(0.002 * sr), 900 - 40), gp = 0, hold2 = 0;
  var relE = Math.exp(-1 / (0.05 * sr)), detR = Math.exp(-1 / (0.0015 * sr)), lcCoef = Math.exp(-2 * PI * 100 / sr), swA = 1 - Math.exp(-1 / (0.004 * sr)), bmA = 1 - Math.exp(-1 / (0.008 * sr)), dkA = 1 - Math.exp(-1 / (0.005 * sr));
  var smA = 1 - Math.exp(-SUB / (0.02 * sr)), kA = 1 - Math.exp(-SUB / (5.5 * sr)), lrc = 1 - Math.exp(-1 / (0.08 * sr)), CEIL = 0.87096358995608;
  var TPC = (function () { var o = [], q, k; for (q = 1; q <= 3; q++) { var t = q / 4, c = [], sm = 0; for (k = -3; k <= 4; k++) { var x = k - t, sn = Math.abs(x) < 1e-9 ? 1 : Math.sin(PI * x) / (PI * x), w = 0.5 + 0.5 * Math.cos(PI * x / 4.5); c.push(sn * w); sm += sn * w; } for (k = 0; k < 8; k++) c[k] /= sm; o.push(c); } return o; })(), ldbLast = -120, DSMAX = 20, denv = -70, denvA = 0, denvR = 0, sgK = 1 - Math.exp(-1 / (0.05 * sr)), lbP = 0, gg = new Float64Array(LMASK + 1).fill(1), rr = new Float64Array(LMASK + 1).fill(1), sumR = LN, Rprev = 1, lgrMax = 0;
  function autoMk() { if (c.ratio < 1.0005) return 0; var sl = 1 - 1 / c.ratio, W = c.knee, o = 6, half = W / 2; return o > half ? sl * o : (W > 0.01 ? sl * (o + half) * (o + half) / (2 * W) : 0); }
  function step() {
    buildTick(); var tg = T.tvolt === "high" ? 1 : 0; tubeK += (tg - tubeK) * kA; kEff = tubeK;
    var tz = toneOf(T.imp).z, sp = TSP[T.tube] || TSP.ax7, vr = T.tvar <= 0 ? 0.2 : 0.2 + 4.8 * Math.pow(T.tvar / 100, 1.2), ex = vr, colk = T.tcol / 100, vm = Math.max(0, Math.min(3, (T.tvoice === undefined ? 100 : T.tvoice) / 100));
    var nzL = Math.min(-50, -90 + 5 * (5 - sp.nz) * (1 + T.tvar / 100));
    var tgt = { gdb: 0.6 * T.gpos - (T.pad ? 20 : 0) + 1.5 * tubeK + Math.max(-8, Math.min(8, sp.gt * ex * vm)), odb: T.out <= -59.5 ? -120 : T.out, imz: tz, lg: T.lg, lf: T.lf, lq: Math.log(T.lq), m1g: T.m1g, m1f: T.m1f, m1q: Math.log(T.m1q), m2g: T.m2g, m2f: T.m2f, m2q: Math.log(T.m2q), hg: T.hg, hf: T.hf, hq: Math.log(T.hq), thr: T.thr, ratio: T.ratio,
      latt: Math.log(T.att), lrel: Math.log(T.rel), ds: T.ds / 100, ldsf: Math.log(T.dsf), dsthr: T.dsthr, dsl: T.dsl ? 1 : 0, dsw: T.dsw ? 1 : 0, col: colk, vm: vm, cc: 0.7 * colk * colk + 0.1 * colk, gt2: Math.max(0, Math.min(1, (colk - 0.4) / 0.6)), fc: 0, vls: 0, vhs: 0, vlm: 0, vpr: 0, vair: 0, vex: 0, vwd: 0, itdb: T.itrim, mkdb: T.makeup, mix: T.mix / 100, knee: T.knee, lsch: Math.log(Math.max(20, T.schp || 100)), link: T.link / 100,
      ethr: T.ethr, erange: T.erange, erat: T.erat, ehys: T.ehys, lhpf: Math.log(T.hpf), llpf: Math.log(T.lpf), lerel: Math.log(T.erel), leatt: Math.log(T.eatt), lkh: Math.log(T.ekhp), lkl: Math.log(T.eklp), clk: T.elook ? 1 : 0, eonm: T.eon ? 1 : 0, tn: T.tnoise ? Math.pow(10, nzL / 20) * 1.732 : 0,
      amkm: T.amk ? 1 : 0, hpm: T.schp > 0 ? 1 : 0, arm: T.arel ? 1 : 0, gmdb: T.match ? LB.off : 0 };
    tgt.fc = 24000 + Math.max(3500 - 24000, (sp.fc * (1 + 0.3 * tubeK) - 24000) * ex * (vm <= 1 ? vm : 1 + 0.2 * (vm - 1))); tgt.vls = Math.max(-18, Math.min(18, sp.ls * ex * vm)); tgt.vhs = Math.max(-18, Math.min(18, sp.hs * ex * vm)); tgt.vlm = 2.5 * Math.max(0, vm - 1); tgt.vpr = 3 * Math.max(0, vm - 1); tgt.vair = 2 * Math.max(0, vm - 1); tgt.vex = 0.5 * Math.max(0, vm - 1); tgt.vwd = T.mono ? 0 : 0.45 * Math.max(0, vm - 1);
    if (T.tube !== (nxtId || curId) && TSP[T.tube]) { if (tabGet(T.tube, false)) { if (nxtId) { curId = nxtId; } nxtId = T.tube; tw = 0; sagK = 0; } }
    sagA = sp.sag * ex;
    var eqMoved = false, hpMoved = false, keyMoved = false, dsMoved = false, k, d;
    for (k in tgt) { d = tgt[k] - c[k]; if (!inited) c[k] = tgt[k]; else if (d !== 0) { c[k] += d * smA; if (Math.abs(tgt[k] - c[k]) < 1e-6 * (1 + Math.abs(tgt[k]))) c[k] = tgt[k]; if (k === "lg" || k === "lf" || k === "lq" || k === "m1g" || k === "m1f" || k === "m1q" || k === "m2g" || k === "m2f" || k === "m2q" || k === "hg" || k === "hf" || k === "hq") eqMoved = true; if (k === "lsch") hpMoved = true; if (k === "lkh" || k === "lkl") keyMoved = true; if (k === "ldsf") dsMoved = true; } }
    if (!inited) { eqMoved = true; hpMoved = true; keyMoved = true; dsMoved = true; c.lcm = T.lc ? 1 : 0; c.fhm = T.hpon ? 1 : 0; c.flm = T.lpon ? 1 : 0; curHs = T.hps; curLs = T.lps; fltDirty = true; c.sgn = T.ph ? -1 : 1; c.eqm = T.eqbyp ? 0 : 1; c.cA = T.byp ? (T.delta ? 1 : 0) : 1; inited = true; }
    gin0 = gin; gout0 = gout; gin = lin(c.gdb); gout = lin(c.odb); it0 = it1; it1 = lin(c.itdb); mk0 = mk1; mk1 = lin(c.mkdb + c.amkm * autoMk()); if (!stp0) { gin0 = gin; gout0 = gout; it0 = it1; mk0 = mk1; stp0 = 1; }
    if (c.lhpf !== lastF[0] || c.llpf !== lastF[1] || fltDirty) designFlt();
    if (eqMoved) { eqc[0] = design(1, c.lf, c.lg, Math.exp(c.lq)); eqc[1] = design(0, c.m1f, c.m1g, Math.exp(c.m1q)); eqc[2] = design(0, c.m2f, c.m2g, Math.exp(c.m2q)); eqc[3] = design(2, c.hf, c.hg, Math.exp(c.hq)); }
    if (c.imz !== lastTone) { tc2 = toneCoefs(c.imz); lastTone = c.imz; }
    if (hpMoved) { var fh = Math.exp(c.lsch), wh = 2 * PI * Math.min(fh, 0.45 * sr) / sr, cs = Math.cos(wh), al = Math.sin(wh) / (2 * 0.7071), ia = 1 / (1 + al); hpc = [(1 + cs) / 2 * ia, -(1 + cs) * ia, (1 + cs) / 2 * ia, -2 * cs * ia, (1 - al) * ia]; }
    var att = Math.exp(c.latt), rel = Math.exp(c.lrel) * (1 - 0.6 * c.arm), erl = Math.exp(c.lerel), eat = Math.exp(c.leatt);
    aA = 1 - Math.exp(-1 / (att * 0.001 * sr)); rA = 1 - Math.exp(-1 / (rel * 0.001 * sr)); slope = 1 - 1 / Math.max(1, c.ratio);
    sAt = 1 - Math.exp(-1 / (3 * Math.exp(c.lrel) * 0.001 * sr)); sRl = 1 - Math.exp(-1 / (2.5 * Math.exp(c.lrel) * 0.001 * sr));
    gClose = 1 - Math.exp(-1 / (erl * 0.001 * sr)); gOpen = 1 - Math.exp(-1 / (eat * 0.001 * sr));
    if (keyMoved) { gkH = rbj(0, Math.exp(c.lkh), 0.7071); gkL = rbj(1, Math.min(Math.exp(c.lkl), 0.45 * sr), 0.7071); }
    if (dsMoved) bpc = rbj(2, Math.min(Math.exp(c.ldsf), 0.45 * sr), 1.4);
    dgA = 1 - Math.exp(-1 / (0.0004 * sr)); dgR = 1 - Math.exp(-1 / (0.03 * sr)); dvR = Math.exp(-1 / (0.002 * sr)); denvA = 1 - Math.exp(-1 / (0.3 * sr)); denvR = 1 - Math.exp(-1 / (1.5 * sr));
    osA = 1 - Math.exp(-2 * PI * Math.min(c.fc, osr * 0.45) / osr); if (c.vls !== lastV[0] || c.vhs !== lastV[1] || c.vlm !== lastV[2] || c.vpr !== lastV[3] || c.vair !== lastV[4]) { vc = [design(1, 160, c.vls, 0.7), design(2, 5000, c.vhs, 0.7), design(0, 300, c.vlm, 0.8), design(0, 3200, c.vpr, 0.9), design(2, 9000, c.vair, 0.7)]; lastV[0] = c.vls; lastV[1] = c.vhs; lastV[2] = c.vlm; lastV[3] = c.vpr; lastV[4] = c.vair; }
    if (nxtId) { tw += twStep * SUB; if (tw >= 1) { curId = nxtId; nxtId = ""; tw = 0; } }
    if (nxtId || tubeK !== lastKE || pendB || !ready()) { setWeights(); lastKE = tubeK; pendB = !ready(); }
    /* loudness: short term offset between the unprocessed and the processed signal, held while quiet */
    var lI = -0.691 + 10 * Math.log10(LB.sIn + 1e-12), lO = -0.691 + 10 * Math.log10(LB.sOut + 1e-12);
    if (lI > -60 && lO > -60) { var of = Math.max(-24, Math.min(24, lO - lI)); LB.off += (of - LB.off) * offA; }
    st.shIn = lI; st.shOut = lO; st.off = LB.off;
  }
  /* Colour: even harmonics, then a peak-envelope saturator. Runs inside the 4x oversampled block so its harmonics do not fold back. */
  function colourStage(ci, v) { var tmE = c.cc * v * v / (Math.abs(v) + 0.02); ci.em = (ci.em || 0); ci.em += (tmE - ci.em) * emA; v += tmE - ci.em; var avS = Math.abs(v), ceN = ci.ce || 0; ceN = avS > ceN ? avS : ceN * ceR; ci.ce = ceN; if (c.gt2 > 0.001) { var ySat = ceN * Math.tanh(v / (0.35 * ceN + 1e-9)); v += c.gt2 * (ySat - v); }
    /* Voicing above 100 %: sparkle. Second harmonics of the band above 5.5 kHz, made at the 4x rate so they do not fold back. */
    ci.x1 = (ci.x1 || 0); ci.x1 += xA * (v - ci.x1); var h = v - ci.x1; ci.x2 = (ci.x2 || 0); ci.x2 += xA * (h - ci.x2); h -= ci.x2; var q = h * h / Math.sqrt(h * h + 0.0025); ci.x3 = (ci.x3 || 0); ci.x3 += xA * (q - ci.x3); v += c.vex * XG * (q - ci.x3); return v; }
  function tubeStage(ci, v) { var xd = v - ci.xp, y, Fv = fmixF(v), Fp = wChg ? fmixF(ci.xp) : ci.fp;
    if (Math.abs(xd) > 1e-5) y = (Fv - Fp) / xd; else y = fmixf((v + ci.xp) / 2);
    ci.xp = v; ci.fp = Fv; ci.lp += osA * (y - ci.lp); return ci.lp; }
  function bqs(q, z, o, v) { var y = q[0] * v + z[o]; z[o] = q[1] * v - q[3] * y + z[o + 1]; z[o + 1] = q[2] * v - q[4] * y; return y; }
  function eq(ci, v) { for (var b = 0; b < 4; b++) v = bqs(eqc[b], ci.z, b * 2, v); return v; }
  function smax(a, b) { return 0.5 * (a + b + Math.sqrt((a - b) * (a - b) + 1e-4)); }
  /* High-pass and low-pass (plugin extra): Butterworth, 6 to 96 dB per octave */
  var FORD = [0, 1, 2, 4, 8], hc = [], lc2 = [], nH = 1, nL = 1, h1a = 0, l1a = 0, curHs = 1, curLs = 1, lastF = [0, 0], fltDirty = true;
  function designFlt() { var fh = Math.min(Math.max(Math.exp(c.lhpf), 10), 0.45 * sr), fl = Math.min(Math.max(Math.exp(c.llpf), 10), 0.45 * sr), q; nH = FORD[curHs]; nL = FORD[curLs]; h1a = 1 - Math.exp(-2 * PI * fh / sr); l1a = 1 - Math.exp(-2 * PI * fl / sr); for (q = 0; q < nH; q++) hc[q] = rbj(0, fh, 1 / (2 * Math.cos(PI * (2 * q + 1) / (4 * nH)))); for (q = 0; q < nL; q++) lc2[q] = rbj(1, fl, 1 / (2 * Math.cos(PI * (2 * q + 1) / (4 * nL)))); lastF[0] = c.lhpf; lastF[1] = c.llpf; fltDirty = false; }
  var xA = 1 - Math.exp(-2 * Math.PI * 5500 / osr), XG = 1.5;
  /* Voicing above 100 %: width. Two slowly detuned copies (about 5 cents) go to the side only (L plus, R minus), so the mono sum does not change. */
  var wBuf = new Float64Array(4096), wP = 0, wLp = 0, wPh1 = 0, wPh2 = 1.3, wHA = 1 - Math.exp(-2 * Math.PI * 250 / sr), wD1 = 2 * Math.PI * 0.55 / sr, wD2 = 2 * Math.PI * 0.71 / sr, wB1 = 0.009 * sr, wB2 = 0.0137 * sr, wDep = 0.0008 * sr;
  function wtap(d) { var rp = wP - d; if (rp < 0) rp += 4096; var i0 = Math.floor(rp), fr = rp - i0; return wBuf[i0 & 4095] * (1 - fr) + wBuf[(i0 + 1) & 4095] * fr; }
  var emA = 1 - Math.pow(1 - 0.0015, 48000 / osr), ceR = Math.pow(0.9997, 48000 / osr), dcR = Math.pow(0.9995, 48000 / sr);
  var smMix = 1, smDsw = 0, smDsl = 0, x = [0, 0], x0 = [0, 0], yy = [0, 0], oy = [0, 0];
  function process(iL, iR, oL, oR, n) {
    var pkIL = 0, pkIR = 0, pkOL = 0, pkOR = 0, rms = 0, grMax = 0, egMax = 0, dgMax = 0, s, e, ci, ii = [iL, iR], oo = [oL, oR];
    lgrMax = 0;
    for (s = 0; s < n; s += SUB) {
      step(); e = Math.min(n, s + SUB);
      for (var m = s; m < e; m++) {
        den = -den; var ramp = (m - s + 1) / SUB; var a0 = Math.abs(iL[m]), a1 = Math.abs(iR[m]); if (a0 > pkIL) pkIL = a0; if (a1 > pkIR) pkIR = a1;
        c.sgn += ((T.ph ? -1 : 1) - c.sgn) * swA; c.lcm += ((T.lc ? 1 : 0) - c.lcm) * swA; c.fhm += ((T.hpon ? 1 : 0) - c.fhm) * swA; c.flm += ((T.lpon ? 1 : 0) - c.flm) * swA; c.eqm += ((T.eqbyp ? 0 : 1) - c.eqm) * swA;
        var dkT = 1; if (T.eqpos !== curPos) { dkT = 0; if (c.dk < 0.02) { curPos = T.eqpos; C[0].z.fill(0); C[1].z.fill(0); } }
        if (T.hps !== curHs || T.lps !== curLs) { dkT = 0; if (c.dk < 0.02) { curHs = T.hps; curLs = T.lps; C[0].fz.fill(0); C[1].fz.fill(0); C[0].f1h = C[0].f1l = C[1].f1h = C[1].f1l = 0; designFlt(); } }
        c.dk += (dkT - c.dk) * dkA; smMix += (c.mix - smMix) * dkA; smDsw += (c.dsw - smDsw) * dkA; smDsl += (c.dsl - smDsl) * dkA;
        /* preamp: gain, noise, supply sag, tube (4x, ADAA), voicing shelves, DC, low cut, impedance tone, invert */
        for (var k = 0; k < 2; k++) {
          ci = C[k]; var xin = ii[k][m]; x0[k] = xin; ci.dl[ci.dp] = xin; nzs = (nzs * 1664525 + 1013904223) >>> 0;
          var v = xin * (gin0 + (gin - gin0) * ramp) + c.tn * ((nzs / 2147483648) - 1) + den;
          ci.sg += (Math.abs(v) - ci.sg) * sgK; v /= 1 + 2 * sagA * c.vm * ci.sg;
          push(ci.u1, 47, v); var ua = 2 * dot(ci.u1, H1); push(ci.u1, 47, 0); var ub = 2 * dot(ci.u1, H1), r;
          for (r = 0; r < 2; r++) { var w = r ? ub : ua; push(ci.u2, 17, w); var p0 = 2 * dot(ci.u2, H2); push(ci.u2, 17, 0); var p1 = 2 * dot(ci.u2, H2);
            push(ci.d2, 17, colourStage(ci, tubeStage(ci, p0))); var back = dot(ci.d2, H2); push(ci.d2, 17, colourStage(ci, tubeStage(ci, p1))); if (r) ub = back; else ua = back; }
          push(ci.d1, 47, ua); v = dot(ci.d1, H1); push(ci.d1, 47, ub);
          v = bqs(vc[4], ci.vz, 8, bqs(vc[3], ci.vz, 6, bqs(vc[2], ci.vz, 4, bqs(vc[1], ci.vz, 2, bqs(vc[0], ci.vz, 0, v)))));
          var dcy = v - ci.dcx + dcR * ci.dcy; ci.dcx = v; ci.dcy = dcy; v = dcy;
          ci.lc = (1 - lcCoef) * v + lcCoef * ci.lc; v = v - c.lcm * ci.lc;
          v = bqs(tc2[1], ci.tz, 2, bqs(tc2[0], ci.tz, 0, v));
          if (c.fhm > 0.0005) { var wh = v, qf; if (nH === 0) { ci.f1h += h1a * (wh - ci.f1h); wh -= ci.f1h; } else for (qf = 0; qf < nH; qf++) wh = bqs(hc[qf], ci.fz, qf * 2, wh); v += c.fhm * (wh - v); }
          if (c.flm > 0.0005) { var wl2 = v, ql; if (nL === 0) { ci.f1l += l1a * (wl2 - ci.f1l); wl2 = ci.f1l; } else for (ql = 0; ql < nL; ql++) wl2 = bqs(lc2[ql], ci.fz, 16 + ql * 2, wl2); v += c.flm * (wl2 - v); }
          x[k] = v * c.sgn;
        }
        var wm = 0.5 * (x[0] + x[1]); wLp += wHA * (wm - wLp); wBuf[wP] = wm - wLp; wPh1 += wD1; if (wPh1 > 6.283185307179586) wPh1 -= 6.283185307179586; wPh2 += wD2; if (wPh2 > 6.283185307179586) wPh2 -= 6.283185307179586;
        if (c.vwd > 0.0005) { var ws = c.vwd * (wtap(wB1 + wDep * Math.sin(wPh1)) - wtap(wB2 + wDep * Math.sin(wPh2))); x[0] += ws; x[1] -= ws; }
        wP = (wP + 1) & 4095;
        if (curPos === "pre") { for (k = 0; k < 2; k++) { var q0 = x[k]; x[k] = q0 + c.eqm * (eq(C[k], q0) - q0); } }
        /* input trim of the dynamics block */
        var gi = it0 + (it1 - it0) * ramp; x[0] *= gi; x[1] *= gi;
        /* expander / gate: key filtered, linked detector, hysteresis, hold, attack (open), release (close), range, optional lookahead */
        var kf0 = bqs(gkL, C[0].kz, 2, bqs(gkH, C[0].kz, 0, x[0])), kf1 = bqs(gkL, C[1].kz, 2, bqs(gkH, C[1].kz, 0, x[1])), lv = Math.max(Math.abs(kf0), Math.abs(kf1));
        lvE = lv > lvE ? lv : lvE * dtR; var ldb = 20 * Math.log10(lvE + 1e-9) - c.gdb, tg = 0, ethr = c.ethr; ldbLast = ldb; /* minus the preamp gain: the threshold compares with the level coming in, so turning Gain up does not push the signal out of the gate's reach */
        if (T.eon) {
          var hs = T.ehold > 0 ? Math.round(T.ehold * 0.001 * sr) : 0;
          if (T.emode === "gate") {
            if (gateOpen) { openT++; if (ldb < ethr - c.ehys) { if (hold > 0) hold--; else { gateOpen = false; toggles++; } } else hold = hs > 0 ? hs : Math.round(Math.min(0.25, Math.max(0.02, openT / sr * 0.25)) * sr); }
            else { openT = 0; if (ldb > ethr) { gateOpen = true; toggles++; } }
            tg = gateOpen ? 0 : c.erange;
          } else {
            gateOpen = true; tg = ldb < ethr ? Math.min(c.erange, (c.erat - 1) * (ethr - ldb)) : 0;
            if (hs > 0) { if (ldb >= ethr) hold2 = hs; else if (hold2 > 0) { hold2--; if (tg > eg) tg = eg; } }
          }
          eg += (tg - eg) * (tg > eg ? gClose : gOpen);
        } else { eg += (0 - eg) * gOpen; gateOpen = true; }
        C[0].gdl[gp] = x[0]; C[1].gdl[gp] = x[1];
        if (c.clk > 0.0005) { var dg0 = C[0].gdl[(gp - NL) & 1023], dg1 = C[1].gdl[(gp - NL) & 1023]; x[0] += c.clk * (dg0 - x[0]); x[1] += c.clk * (dg1 - x[1]); }
        gp = (gp + 1) & 1023;
        var egl = lin(-eg); x[0] *= egl; x[1] *= egl; if (eg > egMax) egMax = eg;
        /* compressor / limiter: per channel detectors, stereo link, sidechain high-pass, soft knee, program dependent release, makeup, mix */
        var cOn = c.ratio > 1.0005, mkg = mk0 + (mk1 - mk0) * ramp, ref = 0, W = c.knee, half = W / 2;
        for (k = 0; k < 2; k++) {
          ci = C[k]; var xk = x[k], dx = xk + c.hpm * (bqs(hpc, ci.hz, 0, xk) - xk);
          var dt = Math.abs(dx); ci.lv = dt > ci.lv ? dt : ci.lv * detR; if (ci.lv > ref) ref = ci.lv;
        }
        for (k = 0; k < 2; k++) {
          ci = C[k]; var xk2 = x[k], lvk = ci.lv + c.link * (ref - ci.lv), grk, ycomp;
          if (cOn) {
            var dd = 20 * Math.log10(lvk + 1e-9), over = dd - c.thr, tr = 0;
            if (over > half) tr = over * slope; else if (over > -half && W > 0.01) tr = slope * (over + half) * (over + half) / (2 * W);
            ci.g1 += (tr - ci.g1) * (tr > ci.g1 ? aA : rA); ci.g2 += (ci.g1 - ci.g2) * (ci.g1 > ci.g2 ? sAt : sRl);
            grk = ci.g1 + c.arm * (smax(ci.g1, ci.g2) - ci.g1);
            ycomp = xk2 * lin(-grk) * mkg; ycomp = xk2 + smMix * (ycomp - xk2);
          } else { ci.g1 += (0 - ci.g1) * rA; ci.g2 += (ci.g1 - ci.g2) * sRl; grk = ci.g1; ycomp = xk2 + smMix * (xk2 * mkg - xk2); }
          if (grk > grMax) grMax = grk; yy[k] = ycomp;
        }
        /* de-esser: detector band-pass at DE-ESS Hz, linked; split-band (only that band is reduced) or wideband; listen to the detected band */
        var bd0 = bqs(bpc, C[0].bz, 0, yy[0]), bd1 = bqs(bpc, C[1].bz, 0, yy[1]), ab0 = Math.abs(bd0), ab1 = Math.abs(bd1);
        C[0].dv = ab0 > C[0].dv ? ab0 : C[0].dv * dvR; C[1].dv = ab1 > C[1].dv ? ab1 : C[1].dv * dvR;
        var dvm = Math.max(C[0].dv, C[1].dv), bdb = 20 * Math.log10(dvm + 1e-9);
        if (bdb > -75) denv += (bdb - denv) * (bdb > denv ? denvA : denvR);
        var dcap = c.ds <= 0.25 ? 24 * c.ds : c.ds <= 0.75 ? 6 + 16 * (c.ds - 0.25) : 14 + 24 * (c.ds - 0.75);
        var dover = bdb - (denv + 9 - 11 * c.ds), dtg = c.ds > 0.001 ? Math.min(dcap, Math.max(0, dover)) : 0;
        C[0].dg += (dtg - C[0].dg) * (dtg > C[0].dg ? dgA : dgR); var dgl = lin(-C[0].dg); if (C[0].dg > dgMax) dgMax = C[0].dg;
        var o0 = smDsw * yy[0] * (dgl - 1) + yy[0] - (1 - smDsw) * (1 - dgl) * bd0, o1 = smDsw * yy[1] * (dgl - 1) + yy[1] - (1 - smDsw) * (1 - dgl) * bd1;
        yy[0] = o0 + smDsl * (bd0 - o0); yy[1] = o1 + smDsl * (bd1 - o1);
        if (curPos === "post") { var p0e = yy[0], p1e = yy[1]; yy[0] = p0e + c.eqm * (eq(C[0], p0e) - p0e); yy[1] = p1e + c.eqm * (eq(C[1], p1e) - p1e); }
        var g2 = (gout0 + (gout - gout0) * ramp) * c.dk; yy[0] *= g2; yy[1] *= g2;
        /* loudness (K weighted): unprocessed input and the processed signal, before the Before / After switch */
        var eI = 0, eO = 0, kk; for (kk = 0; kk < 2; kk++) { var ki = kf(x0[kk], C[kk].kin, 0), ko = kf(yy[kk], C[kk].kout, 0); eI += ki * ki; eO += ko * ko; }
        LB.sIn += (eI - LB.sIn) * stA; LB.sOut += (eO - LB.sOut) * stA; LB.sbI += eI; LB.sbO += eO;
        if (++LB.sbN >= subLen) { LB.rI.shift(); LB.rI.push(LB.sbI); LB.rO.shift(); LB.rO.push(LB.sbO); LB.sbI = 0; LB.sbO = 0; LB.sbN = 0; if (++LB.nb >= 4) { binAdd(LB.cI, LB.sI, (LB.rI[0] + LB.rI[1] + LB.rI[2] + LB.rI[3]) / (4 * subLen)); binAdd(LB.cO, LB.sO, (LB.rO[0] + LB.rO[1] + LB.rO[2] + LB.rO[3]) / (4 * subLen)); } }
        /* Before / After: crossfaded; the Before path is the input delayed by the oversampler latency and gets the matched gain; delta = After minus Before */
        var tA = T.byp ? (T.delta ? 1 : 0) : 1, tD2 = T.byp ? (T.delta ? -1 : 1) : (T.delta ? -1 : 0); c.cA += (tA - c.cA) * bmA; c.cD += (tD2 * lin(c.gmdb) - c.cD) * bmA;
        var d0 = C[0].dl[(C[0].dp + 1024 - LAT) & 1023], d1 = C[1].dl[(C[1].dp + 1024 - LAT) & 1023]; if (c.clk > 0.0005) { d0 += c.clk * (C[0].dl[(C[0].dp + 1024 - LAT - NL) & 1023] - d0); d1 += c.clk * (C[1].dl[(C[1].dp + 1024 - LAT - NL) & 1023] - d1); }
        yy[0] = c.cA * yy[0] + c.cD * d0; yy[1] = c.cA * yy[1] + c.cD * d1;
        C[0].dp = (C[0].dp + 1) & 1023; C[1].dp = (C[1].dp + 1) & 1023;
        /* lookahead true-peak safety limiter (2x cubic estimate), linked, ceiling -1 dBFS */
        var pk = 0, kq, p;
        for (kq = 0; kq < 2; kq++) { var lb = C[kq].lb; lb[lbP] = yy[kq]; var b0 = lbP - 4; p = Math.abs(lb[b0 & LMASK]); if (p > pk) pk = p;
          for (var ph = 0; ph < 3; ph++) { var cf = TPC[ph], acc = 0; for (var tk = 0; tk < 8; tk++) acc += cf[tk] * lb[(b0 - 3 + tk) & LMASK]; p = Math.abs(acc); if (p > pk) pk = p; } }
        var gnow = (T.lim && pk > CEIL) ? CEIL / pk : 1; gg[lbP] = gnow; var Mn = 1, qq; for (qq = 0; qq < LN; qq++) { var gv = gg[(lbP - qq) & LMASK]; if (gv < Mn) Mn = gv; }
        var Rn = Rprev + (1 - Rprev) * lrc; if (Mn < Rn) Rn = Mn; Rprev = Rn; sumR += Rn - rr[(lbP - LN) & LMASK]; rr[lbP] = Rn; var G = sumR / LN; if (1 - G > lgrMax) lgrMax = 1 - G;
        for (kq = 0; kq < 2; kq++) oy[kq] = C[kq].lb[(lbP - LN) & LMASK] * G;
        lbP = (lbP + 1) & LMASK;
        oL[m] = oy[0]; oR[m] = oy[1]; var b0 = Math.abs(oy[0]), b1 = Math.abs(oy[1]); if (b0 > pkOL) pkOL = b0; if (b1 > pkOR) pkOR = b1; rms += oy[0] * oy[0] + oy[1] * oy[1]; wChg = false;
      }
    }
    st.inL = pkIL; st.inR = pkIR; st.outL = pkOL; st.outR = pkOR; st.rms = Math.sqrt(rms / (2 * n)); st.gr = T.byp ? 0 : grMax; st.eg = T.byp ? 0 : egMax; st.tubeK = tubeK; st.toggles = toggles; st.dgr = dgMax; st.gdb = ldbLast; st.gopen = gateOpen ? 1 : 0; st.lgr = lgrMax > 0 ? -20 * Math.log10(1 - lgrMax) : 0;
    st.lat = LAT + LN + c.clk * NL; st.mk = c.mkdb + c.amkm * autoMk(); st.liIn = integ(LB.cI, LB.sI); st.liOut = integ(LB.cO, LB.sO);
    return st;
  }
  function set(p) { for (var k in p) if (k in T) T[k] = p[k]; if (p.tubeK !== undefined) tubeK = p.tubeK; if (p.rl) resetLoud(); }
  function reset() { toggles = 0; stp0 = 0; var k; for (k = 0; k < 2; k++) { var o = C[k]; o.u1.b.fill(0); o.d1.b.fill(0); o.u2.b.fill(0); o.d2.b.fill(0); o.xp = 0; o.fp = 0; o.lp = 0; o.dcx = 0; o.dcy = 0; o.lc = 0; o.sg = 0; o.dv = 0; o.dg = 0; o.bz.fill(0); o.vz.fill(0); o.kz.fill(0); o.gdl.fill(0); o.z.fill(0); o.tz.fill(0); o.fz.fill(0); o.f1h = 0; o.f1l = 0; o.hz.fill(0); o.kin.fill(0); o.kout.fill(0); o.dl.fill(0); o.lv = 0; o.g1 = 0; o.g2 = 0; o.lb.fill(0); } inited = false; lvE = 0; hold2 = 0; smMix = 1; smDsw = 0; smDsl = 0; gp = 0; eg = 0; gateOpen = true; gg.fill(1); rr.fill(1); sumR = LN; Rprev = 1; LB.sIn = 0; LB.sOut = 0; LB.off = 0; resetLoud(); lastTone = 9; }
  function xfer(id, k, x) { var a = tabGet(id, false, true), r; lk(a, x); r = LF * (1 - k); if (k > 0.001) { var b = tabGet(id, true, true); lk(b, x); r += k * LF; } return r; }
  return { xfer: xfer, tsp: function (id) { return TSP[id] || TSP.ax7; }, tonecurve: function (z, fs) { return [design(2, 3500, 3 * z, 0.6, fs), design(0, 220, -1.5 * z, 0.5, fs)]; }, set: set, process: process, reset: reset, latency: LAT + LN, st: st, design: design, tone: toneOf, kcoef: function () { return [KS1, KS2]; } };
}G.VoiceDSP=VoiceDSP;
