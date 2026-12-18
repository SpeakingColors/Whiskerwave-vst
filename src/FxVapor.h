// FX: Character and Retro Deck (v0.8). JS twins FxChar and FxDeck in mockup dsp3k.js, same maths.
// Retro Deck draws its random numbers from its own xorshift32 so both engines play the very same crackles and dropouts.
#pragma once
#include "Fx.h"
#include "FxTime.h"
namespace whisker {

struct CharBand { BT t; double f, q, g; };
struct CharType { int nb; CharBand b[4]; double d, w; bool lp, hpS; };
inline const CharType& charType(int i)
{
    static const CharType T[9] = {
        {2, {{BT::ls, 100, .7, 6}, {BT::hs, 9000, .7, -1.5}}, .6, 0, false, false},                              // Warm Boost
        {2, {{BT::ls, 120, .7, 3}, {BT::hs, 6000, .7, -6}}, .5, 0, false, false},                                // Vintage 1
        {2, {{BT::peak, 300, .8, 3}, {BT::lp, 9000, .7, 0}}, .8, 0, true, false},                                // Vintage 2
        {3, {{BT::hp, 80, .7, 0}, {BT::peak, 1000, .9, 4}, {BT::lp, 7000, .7, 0}}, 1.2, 0, true, false},        // Vintage 3
        {2, {{BT::hs, 8000, .7, 8}, {BT::peak, 300, .9, -3}}, 0, .5, false, false},                              // Pad Opener
        {2, {{BT::peak, 2500, .8, 6}, {BT::peak, 250, .9, -3}}, .4, 0, false, false},                            // Lead Enhancer
        {2, {{BT::ls, 60, .7, 6}, {BT::peak, 180, 1, 3}}, .5, 0, false, false},                                  // Bass Enhancer
        {0, {}, 0, 1.5, false, true},                                                                             // Stereo Widener
        {4, {{BT::hp, 90, .7, 0}, {BT::peak, 600, .9, -2}, {BT::peak, 2000, 1, 3}, {BT::lp, 5000, .7, 0}}, .5, -.6, true, false} // Speaker Cab
    };
    return T[std::max(0, std::min(8, i))];
}

struct FxCharI : FxInst {
  BiS bq[4], sh;
  void proc(float* L, float* R, int n, const FxPar& P, const FxNode&, int) override {
    namespace q = fxp::charfx; const double sr = E->sr; const CharType& T = charType(P.ix(q::p_type)); const double a = P(q::p_amount), tn = std::pow(2.0, P(q::p_tune)), og = dbv(P(q::p_out));
    for (int j = 0; j < T.nb; ++j) { const auto& b = T.b[j]; double f = b.f * tn; if (T.lp && b.t == BT::lp) f = b.f * std::pow(2.0, -a * 1.3) * tn; bq[j].set(b.t, f, b.q, b.g * a, sr); }
    if (T.hpS) sh.set(BT::hp, 200 * tn, .7, 0, sr);
    const double dr = 1 + T.d * a * 3, dc = 1 / std::tanh(dr * .25) * .25, sw = 1 + T.w * a;
    for (int i = 0; i < n; ++i) { double l = L[i], r = R[i];
      for (int j = 0; j < T.nb; ++j) { l = bq[j].p(0, l); r = bq[j].p(1, r); }
      if (T.d > 0 && a > 0) { l = std::tanh(l * dr) * dc; r = std::tanh(r * dr) * dc; }
      if (T.w != 0) { const double m = (l + r) * .5; double s = (l - r) * .5; if (T.hpS) s = sh.p(0, s); s *= sw; l = m + s; r = m - s; }
      L[i] = (float) (l * og); R[i] = (float) (r * og); }
  }
  void reset() override { for (auto& b : bq) b.reset(); sh.reset(); }
};

struct FxDeckI : FxInst {
  DelayLine d[2], ad[2]; BiS lp[2], hp[2]; uint32_t rs = 2463534242u; double t = 0, dw = 0, dz = 0, dg = 1, dt = 1, ck[2] = {0, 0}, hs[2] = {0, 0}, rb[2] = {0, 0}; int dl = 0, base = 64;
  double xs() { uint32_t x = rs; x ^= x << 13; x ^= x >> 17; x ^= x << 5; rs = x; return x / 4294967296.0; }
  void prepare(double sr) override { const int m = (int) std::floor(sr * .05) + 16; for (int c = 0; c < 2; c++) { d[c].init(m); ad[c].init(m); } }
  void proc(float* L, float* R, int n, const FxPar& P, const FxNode&, int) override {
    namespace q = fxp::deck; const double sr = E->sr; const int md = P.ix(q::p_mode); const double age = P(q::p_age), drift = P(q::p_drift), wow = P(q::p_wow), fl = P(q::p_flutter), drop = P(q::p_drop), nz = P(q::p_noise), cr = P(q::p_crackle);
    for (int c = 0; c < 2; c++) { lp[c].set(BT::lp, 18000 * std::pow(2.0, -age * 2.3), .6, 0, sr); hp[c].set(BT::hp, 20 * std::pow(2.0, age * 2.6), .6, 0, sr); }
    base = (int) std::lround(sr * .01); const double dd = drift * sr * .0025, wd = wow * sr * .0016, fd = fl * sr * .00016, nw = 1 - .7 * age, dgn = md == 1 ? 1.6 : md == 0 ? 1.25 : 1, dgc = 1 / std::tanh(dgn * .3) * .3;
    const double crp = cr * cr * (md == 2 ? .0016 : .0004), drp = drop * .6 / sr, hiss = nz * (md == 2 ? .004 : .012), hum = md == 1 ? nz * .004 : 0, rum = md == 2 ? nz * .03 : 0;
    for (int i = 0; i < n; ++i) {
      const double r1 = xs(), r2 = xs(), r3 = xs(), r4 = xs(), r5 = xs();
      dw = (dw + (r1 * 2 - 1) * .02) * .9995; dz += .0004 * (dw - dz);
      const double tt = t / sr; const double mod = dd * dz * 4 + wd * std::sin(kTau * .55 * tt) + fd * (std::sin(kTau * 6.7 * tt) + .4 * std::sin(kTau * 13.1 * tt + 1)); t += 1; if (t >= sr * 1000) t = 0;
      if (dl > 0) { dl--; if (dl == 0) dt = 1; } else if (r2 < drp) { dt = .3 + .3 * r3; dl = (int) std::lround(sr * (.04 + .08 * r3)); }
      dg += .004 * (dt - dg);
      double ckv = 0; if (r3 < crp) ckv = (r4 * 2 - 1) * .35 * cr;
      const double ph = kTau * 59.94 * tt, hm = hum * (std::sin(ph) + .5 * std::sin(3 * ph));
      for (int c = 0; c < 2; c++) { float* X = c ? R : L; double y = X[i];
        y = std::tanh(y * dgn) * dgc;
        y = hp[c].p(c, lp[c].p(c, y));
        const double w = c ? r5 : r4; const double hn = w * 2 - 1; hs[c] += .5 * (hn - hs[c]); y += (hn - hs[c]) * hiss * 2 + hm;
        if (rum > 0) { rb[c] += .002 * (hn - rb[c]); y += rb[c] * rum; }
        ck[c] += .6 * (ckv - ck[c]); y += ck[c];
        d[c].write(y * dg); }
      const double l = d[0].read(base + mod - 1), r = d[1].read(base + mod * 1.01 - 1); const double m = (l + r) * .5, s = (l - r) * .5 * nw; L[i] = (float) (m + s); R[i] = (float) (m - s);
    }
  }
  void alignDry(float* L, float* R, int n) override { for (int i = 0; i < n; i++) { ad[0].write(L[i]); ad[1].write(R[i]); L[i] = (float) ad[0].read(base - 1); R[i] = (float) ad[1].read(base - 1); } }
  void reset() override { for (int c = 0; c < 2; c++) { d[c].clear(); ad[c].clear(); lp[c].reset(); hp[c].reset(); ck[c] = hs[c] = rb[c] = 0; } dw = dz = 0; dg = dt = 1; dl = 0; }
};
} // namespace whisker
