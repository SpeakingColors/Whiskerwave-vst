// FX: MB Comp Limiter (id dmaster), MultiPaw multiband compressor, Multiband Drive (port of the same classes in dsp3e.js).
#pragma once
#include "FxDyn.h"
#include "FxDist.h"
namespace whisker {
inline double dmClip(double x, double prev, double c) { const double d = x - prev; return (d < 1e-5 && d > -1e-5) ? c * std::tanh(.5 * (x + prev) / c) : c * c * (lnCosh(x / c) - lnCosh(prev / c)) / d; }

struct FxDMasterI : FxInst {
  XSplit x { 3 }, xd { 3 }; float bb[3][2][kBlock], bd[3][2][kBlock]; double env[3] = {0, 0, 0}, gn[3] = {1, 1, 1}, f[2] = {150, 3000}; OS4 oc, od; AdSt cs[2];
  FxDMasterI() { hasGr = true; nvb = 3; }
  void proc(float* L, float* R, int n, const FxPar& P, const FxNode&, int) override {
    namespace q = fxp::dmaster; const double sr = E->sr, drv = P(q::p_drive), cl = P(q::p_clip), am = P(q::p_att), rm = P(q::p_rel), th = P(q::p_thr), og = dbv(P(q::p_out)); const double tr[3] = {P(q::p_low), P(q::p_mid), P(q::p_high)}; f[0] = P(q::p_xlo); f[1] = P(q::p_xhi);
    x.set(f, sr); x.split(L, R, n, bb); oc.prep(sr); AdSt& c0 = cs[0]; AdSt& c1 = cs[1];
    auto k0 = [&c0](double v, double cc, double) { return cc * shpAd(c0, 0, v / cc); }; auto k1 = [&c1](double v, double cc, double) { return cc * shpAd(c1, 0, v / cc); };
    static const double AT[3] = {.014, .007, .0025}, RL[3] = {.16, .09, .05}, T0[3] = {-9, -10, -12}; const double Rr = 1.5 + 3.5 * drv, kk = 1 - 1 / Rr, gc = 1 + cl * 1.2, c = dbv(P(q::p_ceil)), knee = std::max(P(q::p_knee), .01); double ca[3], cr[3], gmax = 0;
    for (int b = 0; b < 3; b++) { ca[b] = 1 - std::exp(-1 / std::max(1.0, AT[b] * am * sr)); cr[b] = 1 - std::exp(-1 / std::max(1.0, RL[b] * rm * sr)); }
    for (int i = 0; i < n; i++) {
      double wl = 0, wr = 0;
      for (int b = 0; b < 3; b++) {
        const double bl = bb[b][0][i], br = bb[b][1][i], pk = std::max(std::fabs(bl), std::fabs(br)); double e = env[b]; e += (pk > e ? ca[b] : cr[b]) * (pk - e); env[b] = e;
        const double T = T0[b] - 12 * drv + th, over = 20 * std::log10(e + 1e-9) - T; double g; if (over <= -knee * .5) g = 0; else if (over >= knee * .5) g = over * kk; else { const double xx = over + knee * .5; g = kk * xx * xx / (2 * knee); }
        gn[b] += (dbv(-g + .85 * (-T) * kk + tr[b] * 6) - gn[b]) * .2; wl += bl * gn[b]; wr += br * gn[b]; vb[b] = (float)-g; if (g > gmax) gmax = g;
      }
      L[i] = (float)(og * oc.p(0, wl * gc, k0, c, 0)); R[i] = (float)(og * oc.p(1, wr * gc, k1, c, 0));
    }
    gr = -gmax;
  }
  void alignDry(float* L, float* R, int n) override { xd.set(f, E->sr); xd.split(L, R, n, bd); od.prep(E->sr); auto id = [](double v, double, double) { return v; }; for (int i = 0; i < n; i++) { L[i] = (float)od.p(0, bd[0][0][i] + bd[1][0][i] + bd[2][0][i], id, 0, 0); R[i] = (float)od.p(1, bd[0][1][i] + bd[1][1][i] + bd[2][1][i], id, 0, 0); } }
};

struct FxMbcI : FxInst {
  XSplit x { 4 }, xd { 4 }; float bb[4][2][kBlock], bd[4][2][kBlock]; double e[4] = {-90, -90, -90, -90}, g[4] = {0, 0, 0, 0}, le[4] = {0, 0, 0, 0}, f[3] = {120, 2000, 8000};
  std::unique_ptr<LookLim> ll; std::vector<float> adl, adr; int aw = 0;
  FxMbcI() { hasGr = true; nvb = 4; }
  void prepare(double sr) override { ll.reset(new LookLim(sr)); adl.assign((size_t)ll->M, 0.f); adr.assign((size_t)ll->M, 0.f); aw = 0; }
  void proc(float* L, float* R, int n, const FxPar& P, const FxNode&, int) override {
    namespace q = fxp::mbc; if (!ll) return; const double sr = E->sr; f[0] = P(q::p_x1); f[1] = P(q::p_x2); f[2] = P(q::p_x3); x.set(f, sr); x.split(L, R, n, bb);
    static const double A[4] = {30, 15, 8, 4}, RL[4] = {200, 150, 100, 80}; static const int TI[4] = {q::p_t1, q::p_t2, q::p_t3, q::p_t4}, RI[4] = {q::p_r1, q::p_r2, q::p_r3, q::p_r4}, GI[4] = {q::p_g1, q::p_g2, q::p_g3, q::p_g4};
    const double as = P(q::p_att), rs = P(q::p_rel), kn = std::max(P(q::p_knee), .01), og = dbv(P(q::p_out)); const bool bl_ = P.ix(q::p_blim) > 0, lim = P.ix(q::p_lim) > 0; double at[4], rl[4], thr[4], ir[4], mk[4];
    for (int b = 0; b < 4; b++) { thr[b] = P(TI[b]); ir[b] = 1 / P(RI[b]) - 1; mk[b] = dbv(thr[b] * ir[b] * .5 + P(GI[b])); at[b] = std::exp(-1 / (sr * A[b] * as * .001));
      const double rm = rs < .05 ? 60 + 40 * std::fabs(g[b]) : RL[b] * rs; rl[b] = std::exp(-1 / (sr * rm * .001)); }
    const double lr = std::exp(-1 / (sr * .06)); double gmin = 0;
    for (int i = 0; i < n; i++) {
      double ol = 0, orr = 0;
      for (int b = 0; b < 4; b++) {
        double yl = bb[b][0][i], yr = bb[b][1][i]; const double lv = 20 * std::log10(std::max(std::fabs(yl), std::fabs(yr)) + 1e-9);
        double ee = e[b]; ee = lv > ee ? at[b] * ee + (1 - at[b]) * lv : rl[b] * ee + (1 - rl[b]) * lv; e[b] = ee;
        const double ov = ee - thr[b]; double grr; if (2 * ov < -kn) grr = 0; else if (2 * std::fabs(ov) <= kn) { const double t = ov + kn / 2; grr = ir[b] * t * t / (2 * kn); } else grr = ir[b] * ov;
        g[b] = grr; if (grr < gmin) gmin = grr; const double gl = dbv(grr) * mk[b]; yl *= gl; yr *= gl;
        if (bl_) { const double pk = std::max(std::fabs(yl), std::fabs(yr)); double l2 = le[b]; l2 = pk > l2 ? pk : l2 * lr; le[b] = l2; if (l2 > 1) { yl /= l2; yr /= l2; } }
        ol += yl; orr += yr;
      }
      L[i] = (float)(ol * og); R[i] = (float)(orr * og);
    }
    for (int b = 0; b < 4; b++) vb[b] = (float)g[b];
    ll->proc(L, R, n, lim ? dbv(P(q::p_ceil)) : 1000.0, 80); gr = gmin + (lim ? ll->gr : 0);
  }
  void alignDry(float* L, float* R, int n) override {
    if (!ll) return; const int M = ll->M; xd.set(f, E->sr); xd.split(L, R, n, bd);
    for (int i = 0; i < n; i++) { float l = 0, r = 0; for (int b = 0; b < 4; b++) { l += bd[b][0][i]; r += bd[b][1][i]; } const int w = aw; L[i] = adl[(size_t)w]; R[i] = adr[(size_t)w]; adl[(size_t)w] = l; adr[(size_t)w] = r; aw = (w + 1) % M; }
  }
};

struct FxMbDistI : FxInst {
  XSplit x { 3 }, xd { 3 }; float bb[3][2][kBlock], bd[3][2][kBlock]; OS4 os[3], od; AdSt ad[3][2]; double f[2] = {200, 2500}, dc[2] = {0, 0};
  void proc(float* L, float* R, int n, const FxPar& P, const FxNode&, int) override {
    namespace q = fxp::mbdist; const double sr = E->sr; f[0] = P(q::p_x1); f[1] = P(q::p_x2); x.set(f, sr); x.split(L, R, n, bb); const double og = dbv(P(q::p_out));
    static const int TI[3] = {q::p_lt, q::p_mt, q::p_ht}, DI[3] = {q::p_ld, q::p_md, q::p_hd}, GI[3] = {q::p_lg, q::p_mg, q::p_hg};
    for (int i = 0; i < n; i++) { L[i] = 0; R[i] = 0; }
    for (int b = 0; b < 3; b++) {
      const int t = P.ix(TI[b]) - 1; const double dg = t < 0 ? 1 : dbv(P(DI[b])), lv = dbv(P(GI[b])) * (t < 0 ? 1 : std::pow(dg, -.6)) * og; OS4& o = os[b]; o.prep(sr); AdSt& a0 = ad[b][0]; AdSt& a1 = ad[b][1];
      auto f0 = [&a0](double v, double tt, double) { return tt < 0 ? v : shpAd(a0, (int)tt, v); }; auto f1 = [&a1](double v, double tt, double) { return tt < 0 ? v : shpAd(a1, (int)tt, v); };
      for (int i = 0; i < n; i++) { L[i] += (float)(o.p(0, bb[b][0][i] * dg, f0, t, 0) * lv); R[i] += (float)(o.p(1, bb[b][1][i] * dg, f1, t, 0) * lv); }
    }
    for (int i = 0; i < n; i++) { dc[0] += kDCB * (L[i] - dc[0]); L[i] = (float)(L[i] - dc[0]); dc[1] += kDCB * (R[i] - dc[1]); R[i] = (float)(R[i] - dc[1]); }
  }
  void alignDry(float* L, float* R, int n) override { xd.set(f, E->sr); xd.split(L, R, n, bd); od.prep(E->sr); auto id = [](double v, double, double) { return v; };
    for (int i = 0; i < n; i++) { L[i] = (float)od.p(0, bd[0][0][i] + bd[1][0][i] + bd[2][0][i], id, 0, 0); R[i] = (float)od.p(1, bd[0][1][i] + bd[1][1][i] + bd[2][1][i], id, 0, 0); } }
};
} // namespace whisker
