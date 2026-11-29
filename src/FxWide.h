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

// Step Delay: a delay whose echoes run through two effect slots, each driven by its own eight steps (port of dsp3h.js).
struct FxStepDelayI : FxInst {
  struct Slot { double cur = 0, ph = 0, cn = 0, hl = 0, hr = 0, fd = 0, stp[8] = {}; BiS f; ShTab::St st[2]; DelayLine fl[2]; int idx = 0, ty = -1; };
  DelayLine dl[2]; BiS hp[2], lp[2]; Slot sl[2]; double t = 0; bool init = false;
  FxStepDelayI() { nvb = 4; }
  void reset() override { dl[0].clear(); dl[1].clear(); for (auto& q : sl) { q.fl[0].clear(); q.fl[1].clear(); } }
  void prepare(double sr) override { const int m = (int)std::floor(sr * 4) + 16; dl[0].init(m); dl[1].init(m); for (auto& s : sl) { s.fl[0].init((int)std::floor(sr * .02) + 16); s.fl[1].init((int)std::floor(sr * .02) + 16); } }
  static void slot(Slot& s, int ty, double u, double amt, double l, double r, int i, double sr, double* o) {
    if (ty == 1) { const double g = 1 - amt + amt * u; o[0] = l * g; o[1] = r * g; return; }
    if (ty == 2) { const double p = (u * 2 - 1) * amt, a = (p * .5 + .5) * kPi / 2; o[0] = l * std::cos(a) * 1.414; o[1] = r * std::sin(a) * 1.414; return; }
    if (ty >= 3 && ty <= 5) {
      if ((i & 15) == 0) { if (ty == 3) s.f.set(BT::lp, std::exp(5.2983 + (1 - amt + amt * u) * 4.4998), 1.2, 0, sr); else if (ty == 4) s.f.set(BT::hp, std::exp(3.6889 + amt * u * 5.0106), 1.2, 0, sr); else s.f.set(BT::bp, std::exp(5.2983 + u * 3.4012), 2, 0, sr); }
      const double a = s.f.p(0, l), b = s.f.p(1, r); if (ty == 5) { o[0] = l + (a - l) * amt; o[1] = r + (b - r) * amt; } else { o[0] = a; o[1] = b; } return; }
    if (ty == 6) { s.ph += 30 * std::pow(2.0, u * 7) / sr; if (s.ph >= 1) s.ph -= 1; const double m = 1 - amt + amt * std::sin(kTau * s.ph); o[0] = l * m; o[1] = r * m; return; }
    if (ty == 7) { const double N = 1 + u * amt * 40; s.cn += 1; if (s.cn >= N) { s.cn -= N; s.hl = l; s.hr = r; } o[0] = s.hl; o[1] = s.hr; return; }
    if (ty == 8) { const double g = 1 + u * amt * 20, c = std::pow(g, -.5); const ShTab& T = tanhTab(); o[0] = T.p(s.st[0], l * g) * c; o[1] = T.p(s.st[1], r * g) * c; return; }
    if (ty == 9) { const double tg = (.3 + u * 6) * .001 * sr; s.fd += (tg - s.fd) * .002; s.fl[0].write(l); s.fl[1].write(r); const double k = 1 / (1 + amt * .5); o[0] = (l + amt * s.fl[0].read(s.fd)) * k; o[1] = (r + amt * s.fl[1].read(s.fd)) * k; return; }
    o[0] = l; o[1] = r;
  }
  void proc(float* L, float* R, int n, const FxPar& P, const FxNode&, int) override {
    namespace q = fxp::sdelay; const double sr = E->sr, beat = 60000 / E->bpm, tg = clampd(beat * SD(P.ix(q::p_time)) * sr * .001, 8, sr * 3.9), fb = std::min(.95, P(q::p_fb)), pp = P(q::p_pp); if (!init) { t = tg; init = true; }
    for (int c = 0; c < 2; c++) { hp[c].set(BT::hp, P(q::p_lc), .7071, 0, sr); lp[c].set(BT::lp, P(q::p_hc), .7071, 0, sr); }
    static const int B0[2] = {q::p_at, q::p_bt}; int ty[2], pre[2], md[2]; double amt[2], kg[2], adv[2], pos[2], o[2];
    for (int k = 0; k < 2; k++) { Slot& s = sl[k]; const int b = B0[k]; ty[k] = P.ix(b); amt[k] = P(b + 1); const double sp = SD(P.ix(b + 2)); md[k] = P.ix(b + 3); kg[k] = 1 - std::exp(-1 / (sr * std::max(.0005, P(b + 4) * .25))); pre[k] = P.ix(b + 5); adv[k] = E->bpm / 60 / sr / sp; pos[k] = E->beat / sp;
      for (int j = 0; j < 8; j++) s.stp[j] = P(b + 6 + j); if (ty[k] != s.ty) { s.ty = ty[k]; s.f.reset(); s.cn = 0; s.st[0] = ShTab::St(); s.st[1] = ShTab::St(); } }
    for (int i = 0; i < n; i++) {
      t += (tg - t) * .0012;
      for (int k = 0; k < 2; k++) { Slot& s = sl[k]; const long long nn = (long long)std::floor(pos[k]); int ix; if (md[k] == 0) ix = (int)(((nn % 8) + 8) % 8); else if (md[k] == 1) ix = 7 - (int)(((nn % 8) + 8) % 8); else if (md[k] == 2) { const int m = (int)(((nn % 14) + 14) % 14); ix = m < 8 ? m : 14 - m; } else ix = (int)((((uint32_t)(int32_t)nn * 2654435761u) >> 13) % 8);
        s.idx = ix; s.cur += (s.stp[ix] - s.cur) * kg[k]; pos[k] += adv[k]; }
      double yl = dl[0].read(t - 1), yr = dl[1].read(t - 1);
      for (int k = 0; k < 2; k++) if (ty[k] > 0 && pre[k] == 1) { slot(sl[k], ty[k], sl[k].cur, amt[k], yl, yr, i, sr, o); yl = o[0]; yr = o[1]; }
      const double fl = lp[0].p(0, hp[0].p(0, yl)), fr = lp[1].p(0, hp[1].p(0, yr)), il = L[i] * (1 - pp) + (L[i] + R[i]) * .5 * pp, ir = R[i] * (1 - pp);
      dl[0].write(clampd(il + fb * (fl * (1 - pp) + fr * pp), -4, 4)); dl[1].write(clampd(ir + fb * (fr * (1 - pp) + fl * pp), -4, 4));
      for (int k = 0; k < 2; k++) if (ty[k] > 0 && pre[k] == 0) { slot(sl[k], ty[k], sl[k].cur, amt[k], yl, yr, i, sr, o); yl = o[0]; yr = o[1]; }
      L[i] = (float)yl; R[i] = (float)yr;
    }
    vb[0] = (float)sl[0].idx; vb[1] = (float)sl[1].idx; vb[2] = (float)sl[0].cur; vb[3] = (float)sl[1].cur;
  }
};

// Thickener: opto leveller with weight, density, body and silk (port of FxThick in dsp3h.js).
struct FxThickI : FxInst {
  double env = 0, of = 0, os = 0, pe = 0, pg = 1, dc[2] = {}; ShTab::St st[2]; BiS body[2], silk[2]; std::string key;
  FxThickI() { nvb = 2; hasGr = true; }
  void proc(float* L, float* R, int n, const FxPar& P, const FxNode&, int) override {
    namespace q = fxp::thick; const double sr = E->sr, amt = P(q::p_amount), rel = P(q::p_rel), wt = P(q::p_weight), den = P(q::p_density), bd = P(q::p_body), sk = P(q::p_silk), og = dbv(P(q::p_out)); const int ch = P.ix(q::p_char); const ShTab& T = tanhTab();
    char kb[96]; std::snprintf(kb, sizeof kb, "%.3f|%.3f|%g", bd, sk, sr); if (key != kb) { key = kb; for (int c = 0; c < 2; c++) { body[c].set(BT::peak, 220, .6, bd, sr); silk[c].set(BT::lp, 22000 - sk * 13000, .6, 0, sr); } }
    auto c = [sr](double t) { return 1 - std::exp(-1 / (sr * t)); }; const double ca = c(.010), cr = c(.040), cfa = c(.010), cfr = c(.060 * rel), csa = c(.300), csr = c(1.5 * rel), cpa = c(.005), cpr = c(.12), cdc = c(2);
    const double Th = -4 - 26 * amt, kn = 12, mk = .45 * (-Th) * (2.0 / 3), bias = ch == 1 ? .25 : 0, drv = 1 + wt * (ch == 2 ? 2.4 : 1.8), dn = 1 / std::sqrt(drv), T0 = bias != 0 ? std::tanh(bias) : 0; double grs = 0;
    for (int i = 0; i < n; i++) {
      double l = L[i], r = R[i];
      if (amt > 0) { const double pk = std::max(std::fabs(l), std::fabs(r)); env += (pk > env ? ca : cr) * (pk - env); const double db = 20 * std::log10(std::max(env, 1e-9)), ov = db - Th; double gr;
        if (ov <= -kn / 2) gr = 0; else if (ov >= kn / 2) gr = ov * (2.0 / 3); else { const double x = ov + kn / 2; gr = (2.0 / 3) * x * x / (2 * kn); }
        of += (gr > of ? cfa : cfr) * (gr - of); os += (gr > os ? csa : csr) * (gr - os); const double g = dbv(-std::max(of, .8 * os) + mk); l *= g; r *= g; grs = std::max(grs, std::max(of, .8 * os)); }
      if (den > 0) { const double pk = std::max(std::fabs(l), std::fabs(r)); pe += (pk > pe ? cpa : cpr) * (pk - pe); const double lv = 20 * std::log10(std::max(pe, 1e-9)), tg = std::min(12.0, std::max(0.0, (-18 - lv) * .6)), g2 = dbv(tg); pg += (g2 - pg) * .002; const double k = den * .5; l = l * (1 - k) + l * pg * k; r = r * (1 - k) + r * pg * k; }
      if (wt > 0 && ch > 0) { double yl = (T.p(st[0], l * drv + bias) - T0) * dn, yr = (T.p(st[1], r * drv + bias) - T0) * dn; dc[0] += cdc * (yl - dc[0]); dc[1] += cdc * (yr - dc[1]); yl -= dc[0]; yr -= dc[1]; const double m = std::min(1.0, wt * 1.2); l += (yl - l) * m; r += (yr - r) * m; }
      if (bd != 0) { l = body[0].p(0, l); r = body[1].p(0, r); }
      if (sk > 0) { l = silk[0].p(0, l); r = silk[1].p(0, r); }
      L[i] = (float)(l * og); R[i] = (float)(r * og);
    }
    gr = -grs; vb[0] = (float)grs; vb[1] = (float)(20 * std::log10(std::max(pg, 1e-9)));
  }
};
} // namespace whisker
