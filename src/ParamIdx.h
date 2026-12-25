// Name to index lookup for the generated parameter table, plus per-section index structs.
#pragma once
#include "ParamTable.h"
#include <string>
#include <unordered_map>
namespace whisker {
inline int pidx(const std::string& key) {
  static const std::unordered_map<std::string, int> m = [] { std::unordered_map<std::string, int> r; for (int i = 0; i < kNumParams; i++) r[kParams[i].key] = i; return r; }();
  auto it = m.find(key); return it == m.end() ? -1 : it->second;
}
struct OscIdx { int we[6]; int sch, hsy, hsb, vat, vaa, vab, chp, cha, chb, chr, chs, alg, ash, amd, spm, spr, ck, ckl, ckt, ckh, tr, trr, trs, frn, vin, on, eng, pos, w1, w1a, w2, w2a, sw, sk, oct, semi, fine, lvl, pan, ph, rnd, uv, ud, us, ub, usp, anl, mm, ms, ma, dv, dt, fb, rt, sroot, sloop, sst, sen, sls, sle, sxf, skt, gp, gs, gd, gj, csh, cwv, cpw, gtm, gfs, gsp, gld, gip, pit, ea, ed, es, er, env, eo; };
struct EnvIdx { int a, h, d, s, r, c, ca, mode, lr, lsy, lsh, rsh, lph, lsm, lfd, len, sync, loop, ls, le, slew, tb, em, lmd, ldl, elp, dly, ka, kb, ksa, ksb, kc, kbl, ken, pth, px, py; };
struct LfoIdx { int shape, rate, sync, ph, fade, mode, sm, dly; };
struct FiltIdx { int type, cut, res, drv, kt, env, es, mix, sh, dm, hpf, hps, lpf, lps, rc; };
struct Idx {
  OscIdx osc[6]; EnvIdx env[16]; LfoIdx lfo[4]; FiltIdx filt[3];
  int srcEnv[8][6];            // ea ed es er env eo for a b c sub nz d e f order
  int sub, sw, so, sl, nz, nt, nl, pk, sfn, spn, sph, spw, sth, sfm, sdr, skt, sfh, srs, srt_, srtn, npn, nw, nhp, nlp, ntn, nd, nr;
  int cinv = -1, master, poly, vmode, glide, bendr, stk, stkd, stkw, stki, stkv, stkdr, bpm, vel, lim, ceil, frt, fbal, fsat, fsd, punch, infSrc, infAtt, infRel, infGain, m[8];
  int arpRhy = -1, arpOn, arpMode, arpRate, arpOct, arpGate, arpSwing, arpHold, arpType;
  int busVol[11], busPan[11], busWid[12], busS1[8], busS2[8], busDest[8], fxDest; // t0..t7, x1, x2, fx (busWid also mst)
};
inline const Idx& idx() {
  static const Idx I = [] {
    Idx r{}; const char* O = "abcdef"; const char* S[8] = {"a", "b", "c", "sub", "nz", "d", "e", "f"};
    for (int o = 0; o < 6; o++) {
      const std::string k = std::string(1, O[o]) + "."; OscIdx& x = r.osc[o];
      #define G(n) x.n = pidx(k + #n);
      for (int n = 0; n < 6; n++) x.we[n] = pidx(k + "we" + std::to_string(n + 1));
      G(sch) G(hsy) G(hsb) G(vat) G(vaa) G(vab) G(chp) G(cha) G(chb) G(chr) G(chs) G(csh) G(cwv) G(cpw) G(gtm) G(gfs) G(gsp) G(gld) G(gip) G(alg) G(ash) G(amd) G(spm) G(spr) G(ckh) G(tr) G(trr) G(trs) G(frn) G(vin) G(on) G(eng) G(pos) G(w1) G(w1a) G(w2) G(w2a) G(sw) G(sk) G(oct) G(semi) G(fine) G(lvl) G(pan) G(ph) G(rnd) G(uv) G(ud) G(us) G(ub) G(usp) G(anl) G(mm) G(ms) G(ma) G(dv) G(dt) G(fb) G(rt) G(sroot) G(sloop) G(sst) G(sen) G(sls) G(sle) G(sxf) G(skt) G(gp) G(gs) G(gd) G(gj) G(pit) G(ea) G(ed) G(es) G(er) G(env) G(eo) G(ck) G(ckl) G(ckt)
      #undef G
    }
    for (int i = 0; i < 16; i++) {
      const std::string k = "e" + std::to_string(i + 1) + "."; EnvIdx& x = r.env[i];
      x.a = pidx(k + "a"); x.h = pidx(k + "h"); x.d = pidx(k + "d"); x.s = pidx(k + "s"); x.r = pidx(k + "r"); x.c = pidx(k + "c"); x.ca = pidx(k + "ca"); x.mode = pidx(k + "mode");
      x.lr = pidx(k + "lr"); x.lsy = pidx(k + "lsy"); x.lsh = pidx(k + "lsh"); x.rsh = pidx(k + "rsh"); x.lph = pidx(k + "lph"); x.lsm = pidx(k + "lsm"); x.lfd = pidx(k + "lfd");
      x.len = pidx(k + "len"); x.sync = pidx(k + "sync"); x.loop = pidx(k + "loop"); x.ls = pidx(k + "ls"); x.le = pidx(k + "le"); x.slew = pidx(k + "slew"); x.tb = pidx(k + "tb"); x.em = pidx(k + "em"); x.lmd = pidx(k + "lmd"); x.elp = pidx(k + "elp"); x.dly = pidx(k + "dly"); x.ka = pidx(k + "ka"); x.pth = pidx(k + "pth"); x.px = pidx(k + "px"); x.py = pidx(k + "py"); x.kb = pidx(k + "kb"); x.ksa = pidx(k + "ksa"); x.ksb = pidx(k + "ksb"); x.kc = pidx(k + "kc"); x.kbl = pidx(k + "kbl"); x.ken = pidx(k + "ken"); x.ldl = pidx(k + "ldl");
    }
    for (int i = 0; i < 4; i++) { const std::string k = "l" + std::to_string(i + 1) + "."; LfoIdx& x = r.lfo[i]; x.shape = pidx(k + "shape"); x.rate = pidx(k + "rate"); x.sync = pidx(k + "sync"); x.ph = pidx(k + "ph"); x.fade = pidx(k + "fade"); x.dly = pidx(k + "dly"); x.mode = pidx(k + "mode"); x.sm = pidx(k + "sm"); }
    for (int f = 0; f < 3; f++) { const std::string k = "f" + std::to_string(f + 1) + "."; FiltIdx& x = r.filt[f]; x.type = pidx(k + "type"); x.cut = pidx(k + "cut"); x.res = pidx(k + "res"); x.rc = pidx(k + "rc"); x.drv = pidx(k + "drv"); x.kt = pidx(k + "kt"); x.env = pidx(k + "env"); x.es = pidx(k + "es"); x.mix = pidx(k + "mix"); x.sh = pidx(k + "sh"); x.dm = pidx(k + "dm"); x.hpf = pidx(k + "hpf"); x.hps = pidx(k + "hps"); x.lpf = pidx(k + "lpf"); x.lps = pidx(k + "lps"); }
    for (int i = 0; i < 8; i++) { const std::string k = std::string(S[i]) + "."; r.srcEnv[i][0] = pidx(k + "ea"); r.srcEnv[i][1] = pidx(k + "ed"); r.srcEnv[i][2] = pidx(k + "es"); r.srcEnv[i][3] = pidx(k + "er"); r.srcEnv[i][4] = pidx(k + "env"); r.srcEnv[i][5] = pidx(k + "eo"); }
    #define S(n) r.n = pidx(std::string("s.") + #n);
    S(sub) S(sw) S(so) S(sl) S(nz) S(nt) S(nl) S(pk) S(sfn) S(spn) S(sph) S(spw) S(sth) S(sfm) S(sdr) S(skt) S(sfh) S(srs) S(npn) S(nw) S(nhp) S(nlp) S(ntn) S(nd) S(nr)
    #undef S
    r.srt_ = pidx("s.srt"); r.srtn = pidx("s.rt");
    r.cinv = pidx("cinv"); r.fbal = pidx("fbal"); r.fsat = pidx("fsat"); r.fsd = pidx("fsd"); r.punch = pidx("punch"); r.infSrc = pidx("inf.src"); r.infAtt = pidx("inf.att"); r.infRel = pidx("inf.rel"); r.infGain = pidx("inf.gain"); r.master = pidx("master"); r.poly = pidx("poly"); r.vmode = pidx("vmode"); r.glide = pidx("glide"); r.bendr = pidx("bendr"); r.stk = pidx("stk"); r.stkd = pidx("stkd"); r.stkw = pidx("stkw"); r.stki = pidx("stki"); r.stkv = pidx("stkv"); r.stkdr = pidx("stkdr"); r.bpm = pidx("bpm"); r.vel = pidx("vel"); r.lim = pidx("lim"); r.ceil = pidx("ceil"); r.frt = pidx("frt");
    for (int i = 0; i < 8; i++) r.m[i] = pidx("m" + std::to_string(i + 1));
    r.arpRhy = pidx("arp.rhy"); r.arpOn = pidx("arp.on"); r.arpType = pidx("arp.type"); r.arpMode = pidx("arp.mode"); r.arpRate = pidx("arp.rate"); r.arpOct = pidx("arp.oct"); r.arpGate = pidx("arp.gate"); r.arpSwing = pidx("arp.swing"); r.arpHold = pidx("arp.hold");
    const char* B[12] = {"t0", "t1", "t2", "t3", "t4", "t5", "t6", "t7", "x1", "x2", "fx", "mst"};
    for (int i = 0; i < 11; i++) { r.busVol[i] = pidx(std::string("bus.") + B[i] + ".vol"); r.busPan[i] = pidx(std::string("bus.") + B[i] + ".pan"); }
    for (int i = 0; i < 12; i++) r.busWid[i] = pidx(std::string("bus.") + B[i] + ".wid"); r.fxDest = pidx("bus.fx.dest");
    for (int i = 0; i < 8; i++) { r.busS1[i] = pidx(std::string("bus.t") + std::to_string(i) + ".s1"); r.busS2[i] = pidx(std::string("bus.t") + std::to_string(i) + ".s2"); r.busDest[i] = pidx(std::string("bus.t") + std::to_string(i) + ".dest"); }
    return r;
  }();
  return I;
}
} // namespace whisker
