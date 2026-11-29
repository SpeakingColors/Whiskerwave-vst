// Widener (six ways to widen) and Multiband Widener. Ports of dsp3f.js of the mockup engine.
#pragma once
#include "FxMb.h"
#include "PurrReverb.h"
namespace whisker {
struct FxWiderI : FxInst {
  DelayLine dm, dr; AP1 ap[6], al[4], ar[4]; BiS hp, sh; double ph = 0, cm = 0, cx = 0;
  FxWiderI() { nvb = 1; vb[0] = 1; }
  void prepare(double sr) override { const double k = std::max(1.0, sr / 44100); dm.init((int)std::floor(sr * .07)); dr.init((int)std::floor(sr * .07)); for (auto& a : ap) a.init((int)std::floor(1024 * k)); for (int i = 0; i < 4; i++) { al[i].init((int)std::floor(512 * k)); ar[i].init((int)std::floor(512 * k)); } }
  void proc(float* L, float* R, int n, const FxPar& P, const FxNode&, int) override {
    namespace q = fxp::wider; static const double AD[6] = {113, 167, 229, 307, 401, 521}, DL[4] = {23, 37, 53, 71}, DR[4] = {29, 43, 61, 83};
    const double sr = E->sr, w = P(q::p_width), a = P(q::p_amt), t = std::max(2.0, P(q::p_size) * .001 * sr), bm = P(q::p_bass), k = sr / 44100, inc = .35 / sr, g5 = .6 * a; const int mode = P.ix(q::p_mode);
    if (bm > 25) hp.set(BT::hp, bm, .7071, 0, sr); sh.set(BT::hp, 180, .7071, 0, sr);
    for (int i = 0; i < n; i++) {
      double l = L[i], r = R[i], m = (l + r) * .5, s = (l - r) * .5;
      if (mode == 1) { dm.write(m); s += a * sh.p(0, dm.read(t)); }
      else if (mode == 2) { dr.write(r); const double y = dr.read(t); r += (y - r) * a; m = (l + r) * .5; s = (l - r) * .5; }
      else if (mode == 3) { ph += inc; if (ph >= 1) ph -= 1; const double lf = std::sin(kTau * ph); dm.write(m); const double d1 = dm.read(t * (1 + .18 * lf)), d2 = dm.read(t * 1.31 * (1 - .18 * lf)); m += a * .35 * (d1 + d2); s += a * .6 * (d1 - d2); }
      else if (mode == 4) { double y = m; for (int z = 0; z < 6; z++) y = ap[z].p(y, std::floor(AD[z] * k), .55); s += a * sh.p(0, y); }
      else if (mode == 5 && a > 0) { for (int z = 0; z < 4; z++) { l = al[z].p(l, std::floor(DL[z] * k), g5); r = ar[z].p(r, std::floor(DR[z] * k), -g5); } m = (l + r) * .5; s = (l - r) * .5; }
      if (bm > 25) s = hp.p(1, s); s *= w; l = m + s; r = m - s; cm += (l * l + r * r - cm) * .0005; cx += (l * r - cx) * .0005; L[i] = (float)l; R[i] = (float)r;
    }
    vb[0] = cm > 1e-9 ? (float)std::max(-1.0, std::min(1.0, 2 * cx / cm)) : 1.f;
  }
};

struct FxMbwI : FxInst {
  XSplit x { 3 }, xd { 3 }; float bb[3][2][kBlock], bd[3][2][kBlock]; AP1 ap[2][6]; OS4 os, od; double f[2] = {150, 2500}, em[3] = {}, es[3] = {};
  FxMbwI() { nvb = 3; }
  void prepare(double sr) override { const double k = std::max(1.0, sr / 44100); for (auto& r : ap) for (auto& a : r) a.init((int)std::floor(1024 * k)); }
  void proc(float* L, float* R, int n, const FxPar& P, const FxNode&, int) override {
    namespace q = fxp::mbw; static const double AD[2][6] = {{113, 167, 229, 307, 401, 521}, {97, 149, 211, 283, 379, 499}};
    const double sr = E->sr, k = sr / 44100; f[0] = P(q::p_x1); f[1] = P(q::p_x2); x.set(f, sr); x.split(L, R, n, bb);
    const double W[3] = {P(q::p_wl), P(q::p_wm), P(q::p_wh)}, st = P(q::p_st), sd = P(q::p_sd), md = P(q::p_md), og = dbv(P(q::p_out)), sg = 1 + sd * 5, mg = 1 + md * 5, sc = std::pow(sg, -.6), mc = std::pow(mg, -.6);
    auto fm = [mg, mc](double v, double d, double) { return d > 0 ? std::tanh(v * mg) * mc : v; }; auto fs = [sg, sc](double v, double d, double) { return d > 0 ? std::tanh(v * sg) * sc : v; }; os.prep(sr);
    for (int i = 0; i < n; i++) {
      double M = 0, S = 0;
      for (int b = 0; b < 3; b++) {
        const double l = bb[b][0][i], r = bb[b][1][i], m = (l + r) * .5; double s = (l - r) * .5;
        if (b > 0 && st > 0) { double y = m; for (int z = 0; z < 6; z++) y = ap[b - 1][z].p(y, std::floor(AD[b - 1][z] * k), .55); s += st * (b == 1 ? .6 : 1) * y; }
        s *= W[b]; em[b] += (m * m - em[b]) * .0005; es[b] += (s * s - es[b]) * .0005; M += m; S += s;
      }
      M = os.p(0, M, fm, md, 0); S = os.p(1, S, fs, sd, 0); L[i] = (float)((M + S) * og); R[i] = (float)((M - S) * og);
    }
    for (int b = 0; b < 3; b++) vb[b] = em[b] > 1e-10 ? (float)std::min(2.0, std::sqrt(es[b] / em[b])) : 0.f;
  }
  void alignDry(float* L, float* R, int n) override { xd.set(f, E->sr); xd.split(L, R, n, bd); od.prep(E->sr); auto id = [](double v, double, double) { return v; };
    for (int i = 0; i < n; i++) { L[i] = (float)od.p(0, bd[0][0][i] + bd[1][0][i] + bd[2][0][i], id, 0, 0); R[i] = (float)od.p(1, bd[0][1][i] + bd[1][1][i] + bd[2][1][i], id, 0, 0); } }
};

// Purrrverb in the rack: the reverb unit of our Purrrverb plugin (src/PurrReverb.h), driven by the rack parameters.
struct FxPurrI : FxInst {
  wm::engine::ReverbUnit u; wm::engine::ReverbSettings s;
  void prepare(double sr) override { u.prepare((float)sr); }
  void reset() override { u.reset(); }
  void proc(float* L, float* R, int n, const FxPar& P, const FxNode&, int) override {
    namespace q = fxp::purr; auto& p = s.p; s.type = (wm::engine::ReverbType)std::clamp(P.ix(q::p_type), 0, 8); p.decay = (float)P(q::p_decay); p.size = (float)P(q::p_size); p.preDelayMs = (float)P(q::p_pre); p.dampHz = (float)P(q::p_damp); p.modDepth = (float)P(q::p_mod); p.color = (float)P(q::p_color); p.special = (float)P(q::p_special);
    s.shimmer = true; s.shimmerAmount = (float)P(q::p_shim); s.shimmerSemis = (float)P(q::p_spit); s.shimmer2Amount = (float)P(q::p_shim2); s.shimmer2Semis = (float)P(q::p_spit2); s.lexBlend = (float)P(q::p_lex); p.lexMode = std::clamp(P.ix(q::p_lmode), 0, 4); p.bass = (float)P(q::p_bass); p.xoverHz = 500; p.shape = (float)P(q::p_shape); p.spread = .5f; p.diffusion = (float)P(q::p_diff); p.spin = (float)P(q::p_spin); p.wander = .5f; p.early = .5f;
    s.wetHpHz = (float)P(q::p_lc); s.wetLpHz = (float)P(q::p_hc); s.mix = 1; s.level = 1; s.spGain = s.shGain = s.lxGain = 1;
    for (int i = 0; i < n; i++) { float ol, orr; u.process(L[i], R[i], ol, orr, s); L[i] = ol; R[i] = orr; }
  }
};
} // namespace whisker
