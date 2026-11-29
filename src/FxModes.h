// FX modes inside the EQ and Drive families (port of the same classes at the end of dsp3j.js): Analog, Digital and Paragraphic EQ, Dual Band Drive, Colour EQ (dynamic).
#pragma once
#include "FxMb.h"
namespace whisker {
// EQ modes, same knobs as EQ (mode 1 Analog: proportional Q, passive style shelves, 12 dB cuts; 2 Digital: Butterworth 24 dB cuts; 3 Paragraphic: four bells)
template <int M> struct FxEqVI : FxInst {
  BiS b[4], h[2], l[2];
  void proc(float* L, float* R, int n, const FxPar& P, const FxNode&, int) override {
    namespace q = fxp::eq; const double sr = E->sr; const double g[4] = {P(q::p_lg), P(q::p_m1g), P(q::p_m2g), P(q::p_hg)};
    auto pq = [](double qq, double gd) { return M == 1 ? qq * (.4 + .6 * std::min(1.0, std::fabs(gd) / 12)) : qq; };
    if (M == 3) { b[0].set(BT::peak, P(q::p_lf), 1, g[0], sr); b[3].set(BT::peak, P(q::p_hf), 1, g[3], sr); }
    else { const double sq = M == 1 ? 1 : .7071; b[0].set(BT::ls, P(q::p_lf), sq, g[0], sr); b[3].set(BT::hs, P(q::p_hf), sq, g[3], sr); }
    b[1].set(BT::peak, P(q::p_m1f), pq(P(q::p_m1q), g[1]), g[1], sr); b[2].set(BT::peak, P(q::p_m2f), pq(P(q::p_m2q), g[2]), g[2], sr);
    const double hp = P(q::p_hp), lpf = P(q::p_lp); const bool uh = hp > 22, ul = lpf < 19000, two = M != 1; const double q0 = M == 2 ? .5412 : .7071, q1 = M == 2 ? 1.3066 : .7071;
    if (uh) { h[0].set(BT::hp, hp, M == 1 ? .6 : q0, 0, sr); h[1].set(BT::hp, hp, q1, 0, sr); }
    if (ul) { l[0].set(BT::lp, lpf, M == 1 ? .6 : q0, 0, sr); l[1].set(BT::lp, lpf, q1, 0, sr); }
    for (int i = 0; i < n; i++) {
      double x = L[i], y = R[i];
      if (uh) { x = h[0].p(0, x); y = h[0].p(1, y); if (two) { x = h[1].p(0, x); y = h[1].p(1, y); } }
      for (int k = 0; k < 4; k++) if (std::fabs(g[k]) > .02) { x = b[k].p(0, x); y = b[k].p(1, y); }
      if (ul) { x = l[0].p(0, x); y = l[0].p(1, y); if (two) { x = l[1].p(0, x); y = l[1].p(1, y); } }
      L[i] = (float)x; R[i] = (float)y;
    }
  }
  void reset() override { for (auto& f : b) f.reset(); for (auto& f : h) f.reset(); for (auto& f : l) f.reset(); }
};
static_assert((int) fxp::eqa::p_lg == (int) fxp::eq::p_lg && (int) fxp::eqd::p_hp == (int) fxp::eq::p_hp && (int) fxp::eqp::p_lp == (int) fxp::eq::p_lp, "EQ modes share the EQ knobs");

// Dual Band Drive: one split, each side its own curve, drive and level
struct FxDbDistI : FxInst {
  XSplit x { 2 }, xd { 2 }; float bb[2][2][kBlock], bd[2][2][kBlock]; OS4 os[2], od; AdSt ad[2][2]; double f[1] = {250}, dc[2] = {0, 0};
  void proc(float* L, float* R, int n, const FxPar& P, const FxNode&, int) override {
    namespace q = fxp::dbdist; const double sr = E->sr; f[0] = P(q::p_x1); x.set(f, sr); x.split(L, R, n, bb); const double og = dbv(P(q::p_out));
    static const int TI[2] = {q::p_lt, q::p_ht}, DI[2] = {q::p_ld, q::p_hd}, GI[2] = {q::p_lg, q::p_hg};
    for (int i = 0; i < n; i++) { L[i] = 0; R[i] = 0; }
    for (int b = 0; b < 2; b++) {
      const int t = P.ix(TI[b]) - 1; const double dg = t < 0 ? 1 : dbv(P(DI[b])), lv = dbv(P(GI[b])) * (t < 0 ? 1 : std::pow(dg, -.6)) * og; OS4& o = os[b]; o.prep(sr); AdSt& a0 = ad[b][0]; AdSt& a1 = ad[b][1];
      auto f0 = [&a0](double v, double tt, double) { return tt < 0 ? v : shpAd(a0, (int)tt, v); }; auto f1 = [&a1](double v, double tt, double) { return tt < 0 ? v : shpAd(a1, (int)tt, v); };
      for (int i = 0; i < n; i++) { L[i] += (float)(o.p(0, bb[b][0][i] * dg, f0, t, 0) * lv); R[i] += (float)(o.p(1, bb[b][1][i] * dg, f1, t, 0) * lv); }
    }
    for (int i = 0; i < n; i++) { dc[0] += kDCB * (L[i] - dc[0]); L[i] = (float)(L[i] - dc[0]); dc[1] += kDCB * (R[i] - dc[1]); R[i] = (float)(R[i] - dc[1]); }
  }
  void alignDry(float* L, float* R, int n) override { xd.set(f, E->sr); xd.split(L, R, n, bd); od.prep(E->sr); auto id = [](double v, double, double) { return v; };
    for (int i = 0; i < n; i++) { L[i] = (float)od.p(0, bd[0][0][i] + bd[1][0][i], id, 0, 0); R[i] = (float)od.p(1, bd[0][1][i] + bd[1][1][i], id, 0, 0); } }
};

// Colour EQ (dynamic): harmonics only in one band and only when that band is louder than the threshold; runs inside 4x oversampling
struct FxDcolI : FxInst {
  OS4 os, od; BiS bp[2]; double env[2] = {0, 0}; int t = 2; double amt = 12, thr = -30, ka = 0, kr = 0;
  double fn(int ch, double v) { const double b = bp[ch].p(0, v), a = std::fabs(b); env[ch] = a > env[ch] ? env[ch] + (a - env[ch]) * ka : env[ch] + (a - env[ch]) * kr;
    const double ed = 20 * std::log10(env[ch] + 1e-9), g = std::pow(10.0, amt * clampd((ed - thr) / 12, 0, 1) / 20); return v + (shp(t, b * g) / g - b); }
  void proc(float* L, float* R, int n, const FxPar& P, const FxNode&, int) override {
    namespace q = fxp::dcol; const double sr = E->sr, s4 = sr * 4, og = dbv(P(q::p_out)); t = P.ix(q::p_t); amt = P(q::p_amt); thr = P(q::p_thr);
    ka = 1 - std::exp(-1 / (s4 * P(q::p_att) * .001)); kr = 1 - std::exp(-1 / (s4 * P(q::p_rel) * .001));
    for (auto& f : bp) f.set(BT::bp, P(q::p_f), P(q::p_q), 0, s4); os.prep(sr);
    auto f0 = [this](double v, double, double) { return fn(0, v); }; auto f1 = [this](double v, double, double) { return fn(1, v); };
    for (int i = 0; i < n; i++) { L[i] = (float)(os.p(0, L[i], f0, 0, 0) * og); R[i] = (float)(os.p(1, R[i], f1, 0, 0) * og); }
  }
  void alignDry(float* L, float* R, int n) override { od.prep(E->sr); auto id = [](double v, double, double) { return v; }; for (int i = 0; i < n; i++) { L[i] = (float)od.p(0, L[i], id, 0, 0); R[i] = (float)od.p(1, R[i], id, 0, 0); } }
  void reset() override { env[0] = env[1] = 0; bp[0].reset(); bp[1].reset(); }
};
} // namespace whisker
