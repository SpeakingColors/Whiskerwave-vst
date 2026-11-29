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
}
