// Unisoniser, Rotary and X-over Delay (ideas from the Cobalt8 effect list; our own maths). Same as dsp3j.js in the mockup.
#pragma once
#include "FxTime.h"
namespace whisker {
struct FxUnisonI : FxInst {
  PShift ps[8];
  void prepare(double sr) override { for (int i = 0; i < 8; i++) { ps[i].init(sr); ps[i].ph = i / 8.0; } }
  void reset() override { for (int i = 0; i < 8; i++) { ps[i].d.clear(); ps[i].ph = i / 8.0; } }
  void proc(float* L, float* R, int n, const FxPar& P, const FxNode&, int) override {
    namespace q = fxp::unison; const double sr = E->sr; const int V = std::max(2, std::min(8, (int)std::lround(P(q::p_voices)))); const double det = P(q::p_detune), spr = P(q::p_spread), w = P(q::p_win), g = 1 / std::sqrt((double)V);
    double r[8], gl[8], gr[8];
    for (int v = 0; v < V; v++) { const double u = V > 1 ? 2.0 * v / (V - 1) - 1 : 0; r[v] = std::pow(2.0, det * u / 1200); const double a = (spr * u * .5 + .5) * kPi / 2; gl[v] = std::cos(a) * std::sqrt(2.0) * g; gr[v] = std::sin(a) * std::sqrt(2.0) * g; ps[v].setW(sr, w); }
    for (int i = 0; i < n; i++) { const double m = ((double)L[i] + R[i]) * .5; double ol = 0, orr = 0; for (int v = 0; v < V; v++) { const double y = ps[v].p(m, r[v]); ol += y * gl[v]; orr += y * gr[v]; } L[i] = (float)ol; R[i] = (float)orr; }
  }
};
struct FxRotaryI : FxInst {
  DelayLine dh, dd; double lp = 0, hs = .83, ds = .67, hp = 0, dp = 0;
  void prepare(double sr) override { dh.init((int)std::floor(sr * .01) + 16); dd.init((int)std::floor(sr * .01) + 16); }
  void reset() override { dh.clear(); dd.clear(); lp = 0; }
  void proc(float* L, float* R, int n, const FxPar& P, const FxNode&, int) override {
    namespace q = fxp::rotary; const double sr = E->sr; const bool fast = P.ix(q::p_speed) == 1; const double acc = P(q::p_accel), dr = P(q::p_drive), hb = P(q::p_horn), wd = P(q::p_width);
    const double kH = 1 - std::exp(-1 / (sr * acc)), kD = 1 - std::exp(-1 / (sr * acc * 1.6)), th = fast ? 6.75 : .83, td = fast ? 5.9 : .67, a = 1 - std::exp(-kTau * 800 / sr), dk = 1 + dr * 4, dn = 1 / dk, gh = hb * 2, gd = (1 - hb) * 2;
    for (int i = 0; i < n; i++) {
      double m = ((double)L[i] + R[i]) * .5; if (dr > 0) m = std::tanh(m * dk) * dn; lp += a * (m - lp); const double lo = lp, hi = m - lo; dh.write(hi); dd.write(lo);
      hs += (th - hs) * kH; ds += (td - ds) * kD; hp += hs / sr; if (hp >= 1) hp -= 1; dp += ds / sr; if (dp >= 1) dp -= 1;
      double o[2];
      for (int c = 0; c < 2; c++) { const double ah = std::sin(kTau * (hp + c * .25)), ad = std::sin(kTau * (dp + c * .25)); const double yh = dh.read((1 + ah) * .0007 * sr + 2) * (1 + .4 * ah), yd = dd.read((1 + ad) * .0002 * sr + 2) * (1 + .25 * ad); o[c] = yh * gh + yd * gd; }
      const double mm = (o[0] + o[1]) * .5, ss = (o[0] - o[1]) * .5 * wd; L[i] = (float)(mm + ss); R[i] = (float)(mm - ss);
    }
  }
};
struct FxXDelayI : FxInst {
  DelayLine dl[2]; BiS hp[2], lp[2]; double tl = 0, tr = 0; bool init = false;
  void prepare(double sr) override { const int m = (int)std::floor(sr * 4) + 16; dl[0].init(m); dl[1].init(m); init = false; }
  void reset() override { dl[0].clear(); dl[1].clear(); for (int c = 0; c < 2; c++) { hp[c].reset(); lp[c].reset(); } }
  void proc(float* L, float* R, int n, const FxPar& P, const FxNode&, int) override {
    namespace q = fxp::xdelay; const double sr = E->sr, beat = 60000 / E->bpm; const int sl = P.ix(q::p_sync); const double ms = sl > 0 ? beat * kSyncDiv[sl] : P(q::p_time), fb = std::min(.95, P(q::p_fb)), cr = P(q::p_cross), rt = P(q::p_ratio);
    for (int c = 0; c < 2; c++) { hp[c].set(BT::hp, P(q::p_lc), .7071, 0, sr); lp[c].set(BT::lp, P(q::p_hc), .7071, 0, sr); }
    const double tgL = clampd(ms * sr * .001, 8, sr * 3.9), tgR = clampd(ms * rt * sr * .001, 8, sr * 3.9); if (!init) { tl = tgL; tr = tgR; init = true; }
    for (int i = 0; i < n; i++) { tl += (tgL - tl) * .0012; tr += (tgR - tr) * .0012; const double yl = dl[0].read(tl - 1), yr = dl[1].read(tr - 1);
      const double fl = lp[0].p(0, hp[0].p(0, yl)), fr = lp[1].p(1, hp[1].p(1, yr));
      dl[0].write(L[i] + fb * ((1 - cr) * fl + cr * fr)); dl[1].write(R[i] + fb * ((1 - cr) * fr + cr * fl)); L[i] = (float)yl; R[i] = (float)yr; }
  }
};
// Vocal FX: chipmunk, monster, opera, choir, robot, whisper (same as FxVocal in the mockup, dsp3j.js)
struct FxVocalI : FxInst {
  PShift ps[3]; BiS bp[3]; double vp = 0, t = 0, env = 0;
  void prepare(double sr) override { for (int i = 0; i < 3; i++) ps[i].init(sr); ps[1].ph = .33; ps[2].ph = .66; }
  void reset() override { for (int i = 0; i < 3; i++) { ps[i].d.clear(); bp[i].reset(); } ps[0].ph = 0; ps[1].ph = .33; ps[2].ph = .66; env = 0; }
  void proc(float* L, float* R, int n, const FxPar& P, const FxNode&, int) override {
    namespace q = fxp::vocal; static const double VF[5][3] = {{800, 1150, 2900}, {400, 1600, 2700}, {270, 2140, 2950}, {450, 830, 2830}, {325, 700, 2530}}; static const double QQ[3] = {6, 9, 11};
    const double sr = E->sr; const int md = P.ix(q::p_mode); const double am = P(q::p_amount), vw = P(q::p_vowel), vib = P(q::p_vib), rate = P(q::p_rate), br = P(q::p_bright);
    const double st = md == 0 ? 7 + 5 * am : md == 1 ? -(7 + 5 * am) : 0, r0 = std::pow(2.0, st / 12), fs = (md == 0 ? 1.25 + .35 * am : md == 1 ? .7 - .15 * am : 1.0) * std::pow(2.0, br * .5);
    const double p = clampd(vw, 0, 1) * 4; const int i = std::min(3, (int)std::floor(p)); const double f = p - i;
    for (int j = 0; j < 3; j++) bp[j].set(BT::bp, clampd((VF[i][j] * (1 - f) + VF[i + 1][j] * f) * fs, 60, sr * .45), QQ[j], 0, sr);
    const double vc = vib * (md == 2 ? 45 : md == 3 ? 20 : 12), ch = md == 3 ? 6 + 10 * am : 0, cu = std::pow(2.0, ch / 1200), cd = 1 / cu, ea = 1 - std::exp(-1 / (sr * .005)), er = 1 - std::exp(-1 / (sr * .06)), fw = md >= 2 ? am : .5 * am;
    for (int k = 0; k < n; k++) {
      const double m = ((double)L[k] + R[k]) * .5; vp += rate / sr; if (vp >= 1) vp -= 1; const double r = r0 * std::pow(2.0, vc * std::sin(kTau * vp) / 1200);
      double yl, yr; if (md == 3) { const double a = ps[0].p(m, r * cu), b = ps[1].p(m, r * cd), c = ps[2].p(m, r); yl = (a + .6 * c) * .62; yr = (b + .6 * c) * .62; } else { yl = yr = ps[0].p(m, r); }
      if (md == 4) { t += 100 / sr; if (t >= 1) t -= 1; const double rg = std::sin(kTau * t) * 1.4; yl = yl * (1 - am) + yl * rg * am; yr = yr * (1 - am) + yr * rg * am; }
      if (md == 5) { const double a = std::abs(yl); env += (a > env ? ea : er) * (a - env); const double nz = gRng.bi() * env * 1.6 * am; yl = yl * (1 - am) + nz; yr = yr * (1 - am) + nz; }
      const double fm = (yl + yr) * .5, fo = (bp[0].p(0, fm) + .7 * bp[1].p(0, fm) + .45 * bp[2].p(0, fm)) * 2.2;
      L[k] = (float)((fo * fw + yl * (1 - fw * .7)) * 1.7); R[k] = (float)((fo * fw + yr * (1 - fw * .7)) * 1.7);
    }
  }
};
}
