#pragma once
// VA Algo oscillators (engine 9), same as dsp_va.js in the mockup: 40 virtual analog algorithms with two knobs, A and B, whose job changes per algorithm.
// Written from scratch from the published idea of "one algorithm, two controls" (sync, ring mod, chaos, folding, reversing, windowing): own maths, no code or data from any product.
// Everything runs at 4x the sample rate; jumps in the wave are located by bisection and smoothed (polyBLEP), then two half-band filters bring it back to 1x.
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <utility>
namespace whisker {
constexpr int kVaCount = 40;
inline const char* const kVaNames[kVaCount] = { "VA Sweep", "VA Crunch", "Spread Saw", "Spread Square", "Spread Triangle", "PWM", "PWM Dual", "PWM Tri/Square", "PWM Saw Nibbler", "PWM Tri Squeeze", "Sync Saw", "Sync Square", "Sync Triangle",
  "Ring Saw", "Ring Square", "Ring Triangle", "Ring Tri x Square", "Ring Saw x Square", "Ring Saw x Tri", "Feral Saw", "Feral Square", "Feral Triangle", "Fold Triangle", "Filtered Noise", "FM Saw", "FM Square", "FM Triangle",
  "Noise AM Saw", "Noise AM Square", "Noise AM Tri", "Nested Sync Saw", "Nested Sync Square", "Nested Sync Triangle", "Backtrack Saw", "Backtrack Square", "Backtrack Triangle", "Window Sync", "Tin Can Saw", "Tin Can Square", "Tin Can Triangle" };
inline const char* const kVaAB[kVaCount][2] = { { "shape", "spread" }, { "shape", "crush" }, { "blend", "spread" }, { "blend", "spread" }, { "blend", "spread" }, { "width", "spread" }, { "width", "spread" }, { "tri width", "asym" }, { "erase", "pulse width" }, { "pinch", "asym" }, { "sync", "sub" }, { "sync", "sub" }, { "sync", "sub" },
  { "ratio", "fine" }, { "ratio", "fine" }, { "ratio", "fine" }, { "ratio", "fine" }, { "ratio", "fine" }, { "ratio", "fine" }, { "ratio", "random" }, { "ratio", "random" }, { "ratio", "random" }, { "fold", "offset" }, { "cutoff", "LP BP HP" }, { "depth", "ratio" }, { "depth", "ratio" }, { "depth", "ratio" },
  { "depth", "cutoff" }, { "depth", "cutoff" }, { "depth", "cutoff" }, { "ratio", "asym" }, { "ratio", "asym" }, { "ratio", "asym" }, { "rate", "turn" }, { "rate", "turn" }, { "rate", "turn" }, { "ratio", "window" }, { "ratio", "blend" }, { "ratio", "blend" }, { "ratio", "blend" } };
inline constexpr double kVaGain[kVaCount] = { 0.97, 0.8, 1.1, 0.67, 1.16, 0.71, 0.72, 0.62, 0.78, 1.18, 0.9, 0.62, 0.89, 1.5, 0.66, 1.5, 1.06, 1.16, 1.5, 1.5, 0.51, 1.5, 0.87, 1.0, 0.87, 0.5, 0.87, 1.17, 0.67, 1.16, 0.92, 0.52, 0.88, 0.88, 0.51, 0.89, 1.19, 1.3, 0.71, 1.38 };
namespace va {
constexpr double PI_ = 3.141592653589793, TAU_ = 6.283185307179586;
inline double fr(double x) { const double i = (double) (int64_t) x; const double f = x - i; return f < 0 ? f + 1 : f; }
template <int K> inline double W(double f) { if constexpr (K == 0) return 1 - 2 * f; else if constexpr (K == 1) return f < .5 ? 1. : -1.; else return f < .25 ? 4 * f : f < .75 ? 2 - 4 * f : 4 * f - 4; }
inline double pw(double f, double w) { return (f < w ? 1. : -1.) - (2 * w - 1); }
inline double sweep(double f, double a) { const double s = a * 4; if (s < 1) { const double x = std::sin(TAU_ * f); return x + (W<2>(f) - x) * s; } if (s < 2) { const double x = W<2>(f); return x + (W<0>(f) - x) * (s - 1); } if (s < 3) { const double x = W<0>(f); return x + (W<1>(f) - x) * (s - 2); } const double w = .5 + .45 * (s - 3); return pw(f, w); }
struct FirTab { double h1[4], h2[16]; FirTab() { mk(h1, 4, 7); mk(h2, 16, 7); }
  static double i0(double x) { double s = 1, t = 1; for (int k = 1; k < 30; k++) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; }
  static void mk(double* H, int K, double beta) { const double M = 2 * K; double sum = .5; for (int k = 0; k < K; k++) { const double n = 2 * k + 1, w = i0(beta * std::sqrt(1 - (n / M) * (n / M))) / i0(beta); H[k] = std::sin(PI_ * n / 2) / (PI_ * n) * w; sum += 2 * H[k]; } for (int k = 0; k < K; k++) H[k] *= .5 / (sum - .5); } };
inline const FirTab& firs() { static const FirTab t; return t; }
}
struct VaState
{
    double D[4] = {}, DP[4] = {}, d[4] = {}, R[8] = {}, Q[16 * 7] = {}, y1[16] = {}, n0[16] = {}, n1[16] = {}, s1[16] = {}, s2[16] = {}, jr[16] = {}, a[2][16] = {}, b[2][64] = {}, dx1[2] = {}, dy1[2] = {}, dq[7] = {};
    uint8_t par[16] = {}; int ai = 0, bi = 0, alg = -1; bool fresh = true; double offP = 0, offW = 0, nk = 1, ng = 1, fg = .1, na = 0, nd = 0, x0 = 0, o0 = 0, cr = 1, cm = 0, L = 0, R0 = 0; uint32_t rs = 0;
    VaState() { start(60, 0); }
    void start(int note, int o) { fresh = true; alg = -1; std::memset(par, 0, sizeof par); std::memset(y1, 0, sizeof y1); std::memset(n0, 0, sizeof n0); std::memset(n1, 0, sizeof n1); std::memset(s1, 0, sizeof s1); std::memset(s2, 0, sizeof s2); for (auto& v : jr) v = 1;
        std::memset(a, 0, sizeof a); std::memset(b, 0, sizeof b); std::memset(dx1, 0, sizeof dx1); std::memset(dy1, 0, sizeof dy1); ai = bi = 0; offP = 0; rs = (uint32_t) (54321 + note * 977 + o * 131); nk = 1; ng = 1; fg = .1; na = nd = x0 = o0 = 0; cr = 1; cm = 0; L = R0 = 0; }
    double noise() { rs = rs * 1664525u + 1013904223u; return rs / 4294967296.0 * 2 - 1; }
    void spread(double bb, int n)
    {
        static const double DET[7] = { 0, -1, 1, .45, -.62, .7, -.3 }; static const double INT_[8][4] = { { 0, 12, 0, 12 }, { 0, 7, 0, 7 }, { 0, 7, 12, 0 }, { 0, 5, 0, 12 }, { 0, -12, 0, 12 }, { 0, 4, 7, 12 }, { 0, 3, 7, 12 }, { 0, 12, 19, 24 } };
        if (bb <= .5) { const double c = (bb * 2) * (bb * 2) * 60; for (int k = 0; k < n; k++) R[k] = std::pow(2., DET[k] * c / 1200); }
        else { const double* I = INT_[std::min(7, (int) std::floor((bb - .5) * 16))]; for (int k = 0; k < n; k++) R[k] = std::pow(2., I[k & 3] / 12 + DET[k] * 5 / 1200); }
    }
    /* block rate: inc = cycles per sample of the fastest unison voice */
    void ctl(int al, double A, double B, double inc, double sr)
    {
        static const double RR[13] = { .5, 1, 1.5, 2, 2.5, 3, 4, 5, 6, 7, 8, 10, 12 };
        for (int i = 0; i < 4; i++) DP[i] = D[i];
        const double rmax = std::max(1., .4 / std::max(1e-9, inc)), wm = std::min(.45, 4 * inc), fx = std::max(1., (std::sqrt(1 + 8 * rmax) - 1) * .5); /* high notes get gentler ratios and widths, so nothing folds back */ auto rt = [rmax](double x) { return std::min(rmax, x); }; auto wl = [wm](double x) { return std::clamp(x, wm, 1 - wm); };
        if (al <= 1) { D[0] = A; D[1] = B; if (al == 0) { spread(B, 4); D[2] = .25 + .17 * std::min(1., B * 20); } }
        else if (al <= 4) { spread(B, 7); D[0] = 1 - .8 * A; D[1] = .36 * A + .04; }
        else if (al == 5 || al == 6) { spread(B, 4); D[0] = .47 * A; D[2] = .25 + .17 * std::min(1., B * 20); }
        else if (al == 7) { const double w = .05 + .9 * A; D[0] = wl(w + (.95 - w) * .5 * B); D[1] = wl(w - (w - .05) * .9 * B); }
        else if (al == 8) { D[0] = 1 - .95 * A; D[1] = .05 + .9 * B; }
        else if (al == 9) { const double w = 1 - .93 * A; D[0] = std::max(wm, w + (1 - w) * .5 * B); D[1] = std::max(wm, w - (w - .07) * .9 * B); }
        else if (al <= 12) { D[0] = rt(std::pow(2., 4 * A)); D[1] = B; }
        else if (al <= 18) { const int i = std::min(11, (int) std::floor(A * 11 + .5)); R[1] = rt(RR[i]); R[2] = rt(RR[i + 1]); D[1] = B; }
        else if (al <= 21) { R[1] = rt(.5 * std::pow(2., 4 * A)); D[1] = B; }
        else if (al == 22) { D[0] = 1 + 7 * A; D[1] = B; }
        else if (al == 23) { fg = std::tan(va::PI_ * std::min(.45 * sr, 20 * std::pow(900., A)) / sr); D[1] = B; }
        else if (al <= 26) { const double r = rt(.25 * std::pow(2., 5 * B)); R[1] = r; D[0] = std::min(8 * A * A, rmax) / r; }
        else if (al <= 29) { nk = 1 - std::exp(-va::TAU_ * std::min(.45 * sr, 20 * std::pow(600., B)) / sr); ng = std::min(14., 1 / std::sqrt(nk / (2 - nk))); D[0] = A; }
        else if (al <= 32) { D[0] = std::min(fx, std::pow(2., 2.5 * A)); D[1] = std::min(fx, D[0] * std::pow(2., 1.5 * B)); }
        else if (al <= 35) { D[0] = rt(1.5 * std::pow(2., 2.4 * A)); D[1] = .05 + .9 * B; }
        else if (al == 36) { D[0] = rt(std::pow(2., 4 * A)); D[1] = B; }
        else { const double r = rt(std::pow(2., 3 * A)); D[0] = r; R[1] = r; D[1] = B; }
        if (al != alg || fresh) for (int i = 0; i < 4; i++) DP[i] = D[i];
        alg = al;
    }
    /* the wave at fraction t of a 4x step. q: ratio phases of this voice; x: base phase in cycles (two-cycle period) with modulation o already added */
    template <int G> inline double val(const double* q, double t, double x, double o) const
    {
        using namespace va;
        if constexpr (G == 0) { double s = sweep(fr(x), d[0]); for (int k = 1; k < 4; k++) s += sweep(fr(q[k] + t * dq[k] + o), d[0]); return s * d[2]; }
        else if constexpr (G == 1) { const double f = fr(x), s = d[0] * 2; double v; if (s < 1) { v = std::sin(TAU_ * f); v += (W<2>(f) - v) * s; } else { v = W<2>(f); v += (W<0>(f) - v) * (s - 1); } return v + (std::floor(v * cr + .5) / cr - v) * cm; }
        else if constexpr (G <= 4) { double s = 0; for (int k = 1; k < 7; k++) s += W<G - 2>(fr(q[k] + t * dq[k] + o)); return W<G - 2>(fr(x)) * d[0] + s * d[1]; }
        else if constexpr (G == 5) { const double w = .5 + d[0]; double s = pw(fr(x), w); for (int k = 1; k < 4; k++) s += pw(fr(q[k] + t * dq[k] + o), w); return s * d[2]; }
        else if constexpr (G == 6) { const double w = d[0]; double c = std::floor(x), s = pw(x - c, ((int) c & 1) ? .5 - w : .5 + w); for (int k = 1; k < 4; k++) { const double y = q[k] + t * dq[k] + o; c = std::floor(y); s += pw(y - c, ((int) c & 1) ? .5 - w : .5 + w); } return s * d[2]; }
        else if constexpr (G == 7) { const double c = std::floor(x), f = x - c, w = ((int) c & 1) ? d[1] : d[0]; return f < w ? W<2>(f / w) : W<1>((f - w) / (1 - w)); }
        else if constexpr (G == 8) { const double f = fr(x), r = d[0]; return f < r ? 1 - 2 * f : ((f - r) / (1 - r) < d[1] ? 1. : -1.); }
        else if constexpr (G == 9) { const double c = std::floor(x), f = x - c, w = ((int) c & 1) ? d[1] : d[0]; return f < w ? W<2>(f / w) : 0.; }
        else if constexpr (G <= 12) return W<G - 10>(fr(fr(x) * d[0])) * (1 - .5 * d[1]) + W<1>(fr(x * .5)) * d[1] * .6;
        else if constexpr (G <= 18) { constexpr int K = G == 13 ? 0 : G == 14 ? 1 : G <= 16 ? 2 : 0, M = G == 13 ? 0 : G == 14 || G == 16 || G == 17 ? 1 : 2; return W<K>(fr(x)) * (W<M>(fr(q[1] + t * dq[1])) * (1 - d[1]) + W<M>(fr(q[2] + t * dq[2])) * d[1]); }
        else if constexpr (G <= 21) return W<G - 19>(fr(x)) * W<G - 19>(fr(q[1] + t * dq[1]));
        else if constexpr (G == 22) return W<2>(fr((W<2>(fr(x)) * d[0] + d[1]) * .25));
        else if constexpr (G == 23) return 0;
        else if constexpr (G <= 26) { const double g = fr(q[1] + t * dq[1]); return W<G - 24>(fr(x + d[0] * ((g < .5 ? g : 1 - g) - .25))); }
        else if constexpr (G <= 29) return W<G - 27>(fr(x)) * (1 - d[0] + d[0] * (na + t * nd));
        else if constexpr (G <= 32) { const double c = std::floor(x), r = ((int) c & 1) ? d[1] : d[0]; return W<G - 30>(fr(fr((x - c) * r) * (1 + (r - 1) * .5))); }
        else if constexpr (G <= 35) { const double f = fr(x), s = d[1]; return W<G - 33>(fr((f < s ? f : 2 * s - f) * d[0] + 16)); }
        else if constexpr (G == 36) { const double f = fr(x), z = d[1] * 3, w0 = 1 - f, w1 = 1 - std::abs(2 * f - 1), w2 = .5 - .5 * std::cos(TAU_ * f), w3 = std::min(1., std::min(8 * f, 8 * (1 - f))), w = z < 1 ? w0 + (w1 - w0) * z : z < 2 ? w1 + (w2 - w1) * (z - 1) : w2 + (w3 - w2) * (z - 2); return std::sin(TAU_ * fr(f * d[0])) * w; }
        else { const double f = fr(x), y = fr(q[1] + t * dq[1]) / d[0], v = W<G - 37>(f); return v + (W<G - 37>(fr(std::min(f, y) * d[0])) * (.4 + .6 * v) - v) * d[1]; }
    }
    template <int G> void runT(double* ph, const double* inc, int nU, const double* gL, const double* gR, double t, double off, double sr)
    {
        using va::fr;
        if (fresh) { fresh = false; constexpr double sc = (G >= 2 && G <= 4) || G >= 13 ? .61803398875 : 0; for (int u = 0; u < 16; u++) for (int k = 0; k < 7; k++) Q[u * 7 + k] = fr(ph[u] + k * sc); offP = off; offW = off; }
        { double w = off - offW; w -= std::floor(w + .5); offW = off; off = offP + w; } /* follow the modulation without a jump when it wraps round */
        double sl[2][4] = {}; for (int i = 0; i < 4; i++) d[i] = DP[i] + (D[i] - DP[i]) * t;
        const double od = (off - offP) * .25; constexpr int nq = G == 0 || G == 5 || G == 6 ? 4 : G >= 2 && G <= 4 ? 7 : G >= 13 && G <= 18 ? 3 : (G >= 19 && G <= 21) || (G >= 24 && G <= 26) || G >= 37 ? 2 : 0; double nl = 0, nr = 0;
        if constexpr (G == 1) { cr = std::pow(2., 3.6 * (1 - d[1])); cm = std::min(1., d[1] * 20); }
        for (int u = 0; u < nU; u++)
        {
            double* const q = Q + u * 7; const double xd = inc[u] * .25;
            if constexpr (G == 23) { const double n = noise(), g = fg, k = .7, hp = (n - (k + g) * s1[u] - s2[u]) / (1 + k * g + g * g), bp = g * hp + s1[u], lp = g * bp + s2[u]; s1[u] = g * hp + bp; s2[u] = g * bp + lp; const double m = d[1] * 2, v = m < 1 ? lp + (bp - lp) * m : bp + (hp - bp) * (m - 1); nl += v * gL[u]; nr += v * gR[u]; ph[u] = fr(ph[u] + inc[u]); continue; }
            if constexpr (G >= 27 && G <= 29) { n0[u] = n1[u]; s1[u] += (noise() - s1[u]) * nk; n1[u] = std::clamp(s1[u] * ng * 1.4, -2., 2.); nd = (n1[u] - n0[u]) * .25; }
            for (int k = 1; k < nq; k++) dq[k] = xd * R[k];
            if constexpr (G >= 19 && G <= 21) dq[1] = xd * R[1] * jr[u];
            x0 = ph[u] + par[u]; o0 = offP; na = n0[u]; double y0 = val<G>(q, 0, x0 + o0, o0), pv = y1[u];
            for (int j = 0; j < 4; j++)
            {
                const double y = val<G>(q, 1, x0 + xd + o0 + od, o0 + od); double cur = y;
                if (std::abs(y - y0) > .04)
                {
                    double lo = 0, hi = 1, ya = y0, yb = y;
                    for (int z = 0; z < 7; z++) { const double m = (lo + hi) * .5, mo = o0 + m * od, ym = val<G>(q, m, x0 + m * xd + mo, mo), da = std::abs(ym - ya), db = std::abs(yb - ym); if (z == 0 && std::min(da, db) > .3 * std::max(da, db)) { lo = 0; hi = 1; ya = yb; break; } if (da > db) { hi = m; yb = ym; } else { lo = m; ya = ym; } }
                    const double J = yb - ya; if (std::abs(J) > .02) { const double e = 1 - (lo + hi) * .5; cur -= J * (1 - e) * (1 - e) * .5; pv += J * e * e * .5; }
                }
                sl[0][j] += pv * gL[u]; sl[1][j] += pv * gR[u]; pv = cur; y0 = y; x0 += xd; o0 += od; na += nd;
                for (int k = 1; k < nq; k++) { constexpr double per = G == 6 ? 2 : 1; double v = q[k] + dq[k]; if (v >= per) { v -= per; if (v >= 1 && G != 6) v = fr(v); if constexpr (G >= 19 && G <= 21) { jr[u] = std::pow(2., d[1] * std::sqrt(d[1]) * 2.5 * (noise() * .7 + .5)); dq[1] = std::min(.4, xd * R[1] * jr[u]); } } q[k] = v; }
            }
            y1[u] = pv; double p = ph[u] + inc[u]; while (p >= 1) { p -= 1; par[u] ^= 1; } while (p < 0) { p += 1; par[u] ^= 1; } ph[u] = p;
        }
        offP = off >= 2 ? off - 2 : off <= -2 ? off + 2 : off; constexpr double GN = kVaGain[G];
        if constexpr (G == 23) { L = nl * GN; R0 = nr * GN; return; }
        const auto& F = va::firs(); double out[2];
        for (int c = 0; c < 2; c++)
        {
            double* A = a[c]; double* B = b[c]; int i = ai, z = bi;
            for (int h = 0; h < 2; h++) { A[i & 15] = sl[c][h * 2]; A[(i + 1) & 15] = sl[c][h * 2 + 1]; i += 2; double s = .5 * A[(i - 8) & 15]; for (int k = 0; k < 4; k++) s += F.h1[k] * (A[(i - 8 - (2 * k + 1)) & 15] + A[(i - 8 + (2 * k + 1)) & 15]); B[z & 63] = s; z++; }
            double s = .5 * B[(z - 32) & 63]; for (int k = 0; k < 16; k++) s += F.h2[k] * (B[(z - 32 - (2 * k + 1)) & 63] + B[(z - 32 + (2 * k + 1)) & 63]);
            const double y = s - dx1[c] + (1 - 30 / sr) * dy1[c]; dx1[c] = s; dy1[c] = y; out[c] = y; /* DC blocker, about 5 Hz */
        }
        ai = (ai + 4) & 15; bi = (bi + 2) & 63; L = out[0] * GN; R0 = out[1] * GN;
    }
    using Fn = void (VaState::*)(double*, const double*, int, const double*, const double*, double, double, double);
    template <size_t... I> static Fn pick(int g, std::index_sequence<I...>) { static constexpr Fn T[] = { &VaState::runT<(int) I>... }; return T[g]; }
    /* one output sample: ph (advanced here), inc per sample, nU voices with gains, t = place in the block, off = phase modulation in cycles; result in L, R0 */
    void run(double* ph, const double* inc, int nU, const double* gL, const double* gR, double t, double off, double sr) { (this->*pick(alg, std::make_index_sequence<kVaCount>()))(ph, inc, nU, gL, gR, t, off, sr); }
};
}
