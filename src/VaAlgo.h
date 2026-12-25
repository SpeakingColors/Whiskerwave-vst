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
constexpr int kVaBase = 40, kChipCount = 22, kVaCount = kVaBase + kChipCount; /* 0 to 39 VA Algo, 40 and up Retro Chip (engine 10): old console and home computer sound chips, rebuilt from how they are documented to work; own code, no ROM data, no samples from any game */
inline const char* const kVaNames[kVaCount] = { "VA Sweep", "VA Crunch", "Spread Saw", "Spread Square", "Spread Triangle", "PWM", "PWM Dual", "PWM Tri/Square", "PWM Saw Nibbler", "PWM Tri Squeeze", "Sync Saw", "Sync Square", "Sync Triangle",
  "Ring Saw", "Ring Square", "Ring Triangle", "Ring Tri x Square", "Ring Saw x Square", "Ring Saw x Tri", "Feral Saw", "Feral Square", "Feral Triangle", "Fold Triangle", "Filtered Noise", "FM Saw", "FM Square", "FM Triangle",
  "Noise AM Saw", "Noise AM Square", "Noise AM Tri", "Nested Sync Saw", "Nested Sync Square", "Nested Sync Triangle", "Backtrack Saw", "Backtrack Square", "Backtrack Triangle", "Window Sync", "Tin Can Saw", "Tin Can Square", "Tin Can Triangle",
  "2A03 Pulse","2A03 Triangle","2A03 Noise","2A03 Delta","VRC6 Saw","DMG Wave","DMG Noise","SN76489 Squares","SN76489 Noise","HuC6280 Wave","SID Pulse","SID Combined","SID Ring","SID Sync","YM2612 Two Op","YM2612 Brass","YM2612 Bell","YM2612 Bass","OPL2 Two Op","SPC700 Sample","Paula Sample","AY Buzzer" };
inline const char* const kChipCon[kChipCount] = { "NES","NES","NES","NES sample channel","NES cartridge","Game Boy","Game Boy","Master System, Genesis","Master System, Genesis","PC Engine","C64","C64","C64","C64","Genesis","Genesis","Genesis","Genesis","AdLib","SNES","Amiga","Atari ST" };
inline const char* const kVaAB[kVaCount][2] = { { "shape", "spread" }, { "shape", "crush" }, { "blend", "spread" }, { "blend", "spread" }, { "blend", "spread" }, { "width", "spread" }, { "width", "spread" }, { "tri width", "asym" }, { "erase", "pulse width" }, { "pinch", "asym" }, { "sync", "sub" }, { "sync", "sub" }, { "sync", "sub" },
  { "ratio", "fine" }, { "ratio", "fine" }, { "ratio", "fine" }, { "ratio", "fine" }, { "ratio", "fine" }, { "ratio", "fine" }, { "ratio", "random" }, { "ratio", "random" }, { "ratio", "random" }, { "fold", "offset" }, { "cutoff", "LP BP HP" }, { "depth", "ratio" }, { "depth", "ratio" }, { "depth", "ratio" },
  { "depth", "cutoff" }, { "depth", "cutoff" }, { "depth", "cutoff" }, { "ratio", "asym" }, { "ratio", "asym" }, { "ratio", "asym" }, { "rate", "turn" }, { "rate", "turn" }, { "rate", "turn" }, { "ratio", "window" }, { "ratio", "blend" }, { "ratio", "blend" }, { "ratio", "blend" },
  { "duty", "2nd pulse" },{ "grit", "pulse" },{ "long, short", "speed" },{ "sine, saw", "rate" },{ "drive", "pulse" },{ "wave", "coarse" },{ "long, short", "speed" },{ "detune", "interval" },{ "buzz, white", "speed" },{ "wave", "FM" },{ "width", "sweep" },{ "mix", "gate" },{ "ratio", "ring" },{ "sync", "saw, pulse" },{ "depth", "ratio" },{ "depth", "feedback" },{ "depth", "ratio" },{ "depth", "feedback" },{ "depth", "wave, ratio" },{ "wave", "dull" },{ "wave", "crunch" },{ "ratio", "buzz" } };
inline constexpr double kVaGain[kVaCount] = { 0.97, 0.8, 1.1, 0.67, 1.16, 0.71, 0.72, 0.62, 0.78, 1.18, 0.9, 0.62, 0.89, 1.5, 0.66, 1.5, 1.06, 1.16, 1.5, 1.5, 0.51, 1.5, 0.87, 1.0, 0.87, 0.5, 0.87, 1.17, 0.67, 1.16, 0.92, 0.52, 0.88, 0.88, 0.51, 0.89, 1.19, 1.3, 0.71, 1.38,
  0.52,0.70,0.73,1.36,0.96,0.64,0.60,0.46,0.71,0.82,0.59,0.82,0.88,0.64,0.64,0.85,0.84,0.62,1.07,0.83,0.78,0.59 };
struct ChArp { int n; int st[4]; };
inline constexpr ChArp kChArp[10] = { { 1, { 0 } }, { 2, { 0, 12 } }, { 2, { 0, 7 } }, { 3, { 0, 4, 7 } }, { 3, { 0, 3, 7 } }, { 3, { 0, 5, 7 } }, { 4, { 0, 4, 7, 11 } }, { 4, { 0, 3, 7, 10 } }, { 3, { 0, 3, 6 } }, { 3, { 0, 7, 12 } } };
inline double chArpMax(int a) { const auto& A = kChArp[a < 0 ? 0 : a > 9 ? 9 : a]; return std::pow(2., A.st[A.n - 1] / 12.); }
namespace va {
constexpr double PI_ = 3.141592653589793, TAU_ = 6.283185307179586;
inline double fr(double x) { const double i = (double) (int64_t) x; const double f = x - i; return f < 0 ? f + 1 : f; }
template <int K> inline double W(double f) { if constexpr (K == 0) return 1 - 2 * f; else if constexpr (K == 1) return f < .5 ? 1. : -1.; else return f < .25 ? 4 * f : f < .75 ? 2 - 4 * f : 4 * f - 4; }
inline double pw(double f, double w) { return (f < w ? 1. : -1.) - (2 * w - 1); }
inline double sweep(double f, double a) { const double s = a * 4; if (s < 1) { const double x = std::sin(TAU_ * f); return x + (W<2>(f) - x) * s; } if (s < 2) { const double x = W<2>(f); return x + (W<0>(f) - x) * (s - 1); } if (s < 3) { const double x = W<0>(f); return x + (W<1>(f) - x) * (s - 2); } const double w = .5 + .45 * (s - 3); return pw(f, w); }
struct FirTab { double h1[4], h2[16]; FirTab() { mk(h1, 4, 7); mk(h2, 16, 7); }
  static double i0(double x) { double s = 1, t = 1; for (int k = 1; k < 30; k++) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; }
  static void mk(double* H, int K, double beta) { const double M = 2 * K; double sum = .5; for (int k = 0; k < K; k++) { const double n = 2 * k + 1, w = i0(beta * std::sqrt(1 - (n / M) * (n / M))) / i0(beta); H[k] = std::sin(PI_ * n / 2) / (PI_ * n) * w; sum += 2 * H[k]; } for (int k = 0; k < K; k++) H[k] *= .5 / (sum - .5); } };
struct ChipTab { double w[9][128]; ChipTab() { for (int g = 0; g < 8; g++) { double m = 0; for (int i = 0; i < 128; i++) { w[g][i] = f(g, (i + .5) / 128); m = std::max(m, std::abs(w[g][i])); } for (int i = 0; i < 128; i++) w[g][i] /= m; } for (int i = 0; i < 128; i++) w[8][i] = w[7][i]; }
  static double f(int g, double x) { auto sn = [x](double k, double p = 0) { return std::sin(TAU_ * k * x + p); };
    switch (g) { case 0: return sn(1); case 1: return x < .25 ? 4 * x : x < .75 ? 2 - 4 * x : 4 * x - 4; case 2: return 1 - 2 * x; case 3: return x < .25 ? 1. : -.7; case 4: return sn(1) + .5 * sn(2) + .4 * sn(4); case 5: return sn(1) + .6 * sn(5) + .3 * sn(9); case 6: return .5 * sn(1) + .9 * sn(3) + .7 * sn(4) + .25 * sn(7); default: return sn(1) + .7 * sn(6, 1) + .6 * sn(11, 2); } } }; // 8 loop waves: sine, triangle, saw, pulse, organ, bell, vocal, metal
inline const ChipTab chipTab;
inline double chW(double a, int i) { const double m = a * 7; const int k = std::min(6, (int) std::floor(m)); const double z = m - k; return chipTab.w[k][i] + (chipTab.w[k + 1][i] - chipTab.w[k][i]) * z; }
inline double chQ(double v, double L) { return std::floor((v * .5 + .5) * L + .5 + 1e-9) / L * 2 - 1; }
inline double sq(double f) { return f < .5 ? 1. : -1.; }
inline double sn(double x) { return std::sin(TAU_ * x); }
inline double dac(double v) { v = chQ(v, 510); return v > .002 ? v + .012 : v < -.002 ? v - .012 : v; } // 9 bit steps and the small gap at zero of the console's converter
inline const FirTab& firs() { static const FirTab t; return t; }
}
struct VaState
{
    double D[4] = {}, DP[4] = {}, d[4] = {}, R[8] = {}, Q[16 * 7] = {}, y1[16] = {}, n0[16] = {}, n1[16] = {}, s1[16] = {}, s2[16] = {}, jr[16] = {}, a[2][16] = {}, b[2][64] = {}, dx1[2] = {}, dy1[2] = {}, dq[7] = {};
    uint8_t par[16] = {}; int ai = 0, bi = 0, alg = -1; bool fresh = true; double offP = 0, offW = 0, nk = 1, ng = 1, fg = .1, na = 0, nd = 0, x0 = 0, o0 = 0, cr = 1, cm = 0, L = 0, R0 = 0; uint32_t rs = 0;
    int K[2] = { 1, 1 }, lf[16] = {}, arp = 0; double np[16] = {}, nv[16] = {}, fbv[16] = {}, nm = 1, fb = 0, sw = .5, tm = 0, arpS = 50, at = 0; /* Retro Chip */
    VaState() { start(60, 0); }
    void start(int note, int o) { fresh = true; alg = -1; std::memset(par, 0, sizeof par); std::memset(y1, 0, sizeof y1); std::memset(n0, 0, sizeof n0); std::memset(n1, 0, sizeof n1); std::memset(s1, 0, sizeof s1); std::memset(s2, 0, sizeof s2); for (auto& v : jr) v = 1;
        std::memset(a, 0, sizeof a); std::memset(b, 0, sizeof b); std::memset(dx1, 0, sizeof dx1); std::memset(dy1, 0, sizeof dy1); ai = bi = 0; offP = 0; rs = (uint32_t) (54321 + note * 977 + o * 131); nk = 1; ng = 1; fg = .1; na = nd = x0 = o0 = 0; cr = 1; cm = 0; L = R0 = 0;
        K[0] = K[1] = 1; nm = 1; fb = 0; sw = .5; tm = 0; arp = 0; arpS = 50; at = 0; std::memset(fbv, 0, sizeof fbv); std::memset(np, 0, sizeof np); std::memset(nv, 0, sizeof nv); for (int u = 0; u < 16; u++) lf[u] = 1 + u * 1171; }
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
        else if (al < kVaBase) { const double r = rt(std::pow(2., 3 * A)); D[0] = r; R[1] = r; D[1] = B; }
        else chip(al - kVaBase, A, B, rmax, wm);
        if (al != alg || fresh) for (int i = 0; i < 4; i++) DP[i] = D[i];
        alg = al;
    }
    void chip(int g, double A, double B, double rmax, double wm)
    {
        static const double DU[4] = { .125, .25, .5, .75 }, IV[8] = { 0, 12, 7, 19, 5, 4, 3, -12 }, BM[8] = { 3, 5, 7, 9, 11, 13, 14, 15 }; static const int CO[4] = { 15, 7, 3, 1 };
        auto rt = [rmax](double x) { return std::min(rmax, x); }; auto sa = [A](int n) { return std::min(n - 1, (int) std::floor(A * n)); }; auto sb = [B](int n) { return std::min(n - 1, (int) std::floor(B * n)); };
        auto dm = [A, rmax](double r) { return std::min(2 * A * A, std::max(0., (1.5 * rmax / r - 1) / va::TAU_)); }; /* FM depth, gentler on high notes */
        switch (g)
        {
            case 0: D[0] = std::max(wm, DU[sa(4)]); R[1] = std::pow(2., B * 20 / 1200); D[1] = std::min(1., B * 10) * .85; D[2] = 1 / (1 + .4 * D[1]); break;
            case 1: K[0] = std::max(2, (int) std::floor(15 * std::pow(2., -2.9 * A) + .5)); D[1] = B; break;
            case 2: case 6: case 8: { const int m = A >= .5 ? 1 : 0; const double o = (B - .5) * 8; const bool tuned = g == 8 ? !m : m; if (g == 8 && K[1] != 2 + m) for (int& l : lf) l = 32768; K[1] = 2 + m; nm = (g == 2 ? 93 : g == 6 ? 127 : 16) * std::pow(2., tuned ? std::floor(o + .5) : o) * (g == 8 && m ? 4 : 1); break; }
            case 3: D[0] = A; nm = 4181.71 * std::pow(2., B * 3); break;
            case 4: K[0] = 20 + (int) std::floor(43 * A); D[1] = B; break;
            case 5: D[0] = A; K[0] = CO[sb(4)]; break;
            case 7: R[1] = std::pow(2., A * 25 / 1200); R[2] = rt(std::pow(2., IV[sb(8)] / 12 - A * 14 / 1200)); break;
            case 9: D[0] = A; D[1] = B * B * .5; R[1] = 1; break;
            case 10: D[0] = A; D[1] = B; break;
            case 11: D[0] = A; D[1] = 1 - .9 * B; break;
            case 12: R[1] = rt(.5 * std::pow(16., A)); D[1] = B; break;
            case 13: D[0] = rt(std::pow(2., 3.5 * A)); D[1] = B; break;
            case 14: { const int i = (int) std::floor(B * 15 + .5); R[1] = rt(i == 0 ? .5 : (double) i); D[0] = dm(R[1]); break; }
            case 15: R[1] = 1.0018; D[0] = dm(1) * .6; D[1] = B * .3; break;
            case 16: R[1] = rt(BM[sb(8)]); R[2] = rt(2); R[3] = rt(7); D[0] = std::min(dm(R[1]), dm(R[3])) * .6; break;
            case 17: D[0] = dm(1) * .55; D[1] = B * .3; break;
            case 18: { const int i = sb(12); K[0] = i & 3; R[1] = rt(1 + (i >> 2)); D[0] = dm(R[1]); break; }
            case 19: D[0] = A; K[0] = 128 >> sb(4); break;
            case 20: D[0] = A; K[0] = 64 >> sb(4); break;
            default: R[1] = rt(.25 * std::pow(16., A)); D[1] = B; break;
        }
    }
    /* one clock of a noise or delta channel */
    void clk(int g, int u, double f)
    {
        int l = lf[u]; if (g == 3) { const double s = std::sin(va::TAU_ * f), w = (s + (1 - 2 * f - s) * d[0]) * 56 + 63, c = nv[u] * 63 + 63; nv[u] = std::clamp(std::floor(c + .5) + (w > c ? 6 : -6), 0., 126.) / 63 - 1; return; }
        const bool m = K[1] == 3; int k; if (g == 2) { k = (l ^ (l >> (m ? 6 : 1))) & 1; l = (l >> 1) | (k << 14); } else if (g == 6) { k = (l ^ (l >> 1)) & 1; l = (l >> 1) | (k << 14); if (m) l = (l & ~64) | (k << 6); } else { k = (m ? l ^ (l >> 3) : l) & 1; l = (l >> 1) | (k << 15); }
        lf[u] = l; nv[u] = (l & 1) ? 1 : -1;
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
        else if constexpr (G == 40) return (pw(fr(x), d[0]) + pw(fr(q[1] + t * dq[1] + o), d[0]) * d[1]) * d[2];
        else if constexpr (G == 41) { const double f = fr(x); const int L_ = K[0], i = (int) std::floor(f * 2 * (L_ + 1)); return (double) (i <= L_ ? i : 2 * L_ + 1 - i) / L_ * 2 - 1 + pw(f, .25) * d[1] * .6; }
        else if constexpr (G == 42 || G == 43 || G == 46 || G == 48) return 0;
        else if constexpr (G == 44) { const double f = fr(x); return (((K[0] * (int) std::floor(f * 7)) & 255) >> 3) / 15.5 - 1 + pw(f, .25) * d[1] * .7; }
        else if constexpr (G == 45) return chQ(chW(d[0], (int) std::floor(fr(x) * 32) * 4), K[0]);
        else if constexpr (G == 47) return (sq(fr(x)) + sq(fr(q[1] + t * dq[1] + o)) + sq(fr(q[2] + t * dq[2] + o))) * .5;
        else if constexpr (G == 49) return chQ(chW(d[0], (int) std::floor(fr(x + d[1] * sn(q[1] + t * dq[1])) * 32) * 4), 31);
        else if constexpr (G == 50) return pw(fr(x), sw);
        else if constexpr (G == 51) { const double f = fr(x), y = W<2>(f), v = (((int) std::floor((y * .5 + .5) * 63)) & ((int) std::floor((1 - f) * 63))) / 31.5 - 1, m = y + (v - y) * d[0]; return f > d[1] ? -1 : m; }
        else if constexpr (G == 52) return W<2>(fr(x)) * (1 - d[1] + d[1] * sq(fr(q[1] + t * dq[1])));
        else if constexpr (G == 53) { const double f = fr(fr(x) * d[0]); return W<0>(f) * (1 - d[1]) + sq(f) * d[1]; }
        else if constexpr (G == 54) return dac(sn(x + d[0] * sn(q[1] + t * dq[1])));
        else if constexpr (G == 55) { const double y = q[1] + t * dq[1] + o; return dac((sn(x + d[0] * sn(x + fb)) + sn(y + d[0] * sn(y + fb))) * .5); }
        else if constexpr (G == 56) return dac(sn(x + d[0] * sn(q[1] + t * dq[1])) * .6 + sn(q[2] + t * dq[2] + o + d[0] * .6 * sn(q[3] + t * dq[3])) * .4);
        else if constexpr (G == 57) return dac(sn(x + d[0] * sn(x + d[0] * .6 * sn(x * .5 + fb))));
        else if constexpr (G == 58) { const double p = fr(x + d[0] * sn(q[1] + t * dq[1])), v = sn(p); const int w = K[0]; return w == 0 ? v : w == 1 ? std::max(0., v) : w == 2 ? std::abs(v) : ((int) (p * 4) & 1) ? 0. : std::abs(v); }
        else if constexpr (G == 59) { const int N = K[0], h = 128 / N; const double p = fr(x) * N; const int i = (int) std::floor(p); const double r = p - i, A = d[0], g0 = std::exp(-1.27 * (1 + r) * (1 + r)), g1 = std::exp(-1.27 * r * r), g2 = std::exp(-1.27 * (1 - r) * (1 - r)), g3 = std::exp(-1.27 * (2 - r) * (2 - r));
            return (chW(A, ((i + N - 1) % N) * h) * g0 + chW(A, (i % N) * h) * g1 + chW(A, ((i + 1) % N) * h) * g2 + chW(A, ((i + 2) % N) * h) * g3) / (g0 + g1 + g2 + g3); } /* the console's soft four point sample interpolation */
        else if constexpr (G == 60) { const int N = K[0]; return chQ(chW(d[0], (int) std::floor(fr(x) * N) * (128 / N)), 255); }
        else if constexpr (G == 61) { const double n = fr(x) < .5 ? 1 : 0; const int l = (int) std::floor(fr(q[1] + t * dq[1]) * 16); const double v = l >= 15 ? 0 : std::pow(2., -l * .5); return (n * (1 - d[1]) + v * (n * .5 + .5) * d[1]) * 2 - 1; }
        else { const double f = fr(x), y = fr(q[1] + t * dq[1]) / d[0], v = W<G - 37>(f); return v + (W<G - 37>(fr(std::min(f, y) * d[0])) * (.4 + .6 * v) - v) * d[1]; }
    }
    template <int G> void runT(double* ph, const double* inc, int nU, const double* gL, const double* gR, double t, double off, double sr)
    {
        using va::fr;
        if (fresh) { fresh = false; constexpr double sc = (G >= 2 && G <= 4) || (G >= 13 && G < 40) ? .61803398875 : 0; for (int u = 0; u < 16; u++) for (int k = 0; k < 7; k++) Q[u * 7 + k] = fr(ph[u] + k * sc); offP = off; offW = off; }
        { double w = off - offW; w -= std::floor(w + .5); offW = off; off = offP + w; } /* follow the modulation without a jump when it wraps round */
        double sl[2][4] = {}; for (int i = 0; i < 4; i++) d[i] = DP[i] + (D[i] - DP[i]) * t;
        const double od = (off - offP) * .25; constexpr int cg = G - kVaBase, chNq[kChipCount] = { 2, 0, 0, 0, 0, 0, 0, 3, 0, 2, 0, 0, 2, 0, 2, 2, 4, 0, 2, 0, 0, 2 }; constexpr int nq = G >= 40 ? chNq[std::max(0, cg)] : G == 0 || G == 5 || G == 6 ? 4 : G >= 2 && G <= 4 ? 7 : G >= 13 && G <= 18 ? 3 : (G >= 19 && G <= 21) || (G >= 24 && G <= 26) || G >= 37 ? 2 : 0; double nl = 0, nr = 0;
        if constexpr (G == 1) { cr = std::pow(2., 3.6 * (1 - d[1])); cm = std::min(1., d[1] * 20); }
        double am = 1;
        if constexpr (cg >= 0) { if (arp) { const auto& A = kChArp[arp]; const int64_t k = (int64_t) std::floor(at * arpS / sr); at++; am = std::pow(2., A.st[k % A.n] / 12.); }
            if constexpr (cg == 10) { tm += .7 / sr; if (tm >= 1) tm -= 1; sw = std::clamp(.5 - .46 * std::clamp(d[0] + d[1] * .45 * va::W<2>(tm), 0., 1.), .04, .5); } }
        for (int u = 0; u < nU; u++)
        {
            double* const q = Q + u * 7; const double xd = inc[u] * .25 * am;
            if constexpr (cg == 2 || cg == 3 || cg == 6 || cg == 8)
            {
                const double ck = std::min(8., cg == 3 ? nm / (4 * sr) : xd * nm); double f = ph[u];
                for (int j = 0; j < 4; j++) { double rem = 1, acc = 0; for (;;) { const double need = 1 - np[u]; if (ck * rem < need) { acc += nv[u] * rem; np[u] += ck * rem; break; } const double dt = need / ck; acc += nv[u] * dt; rem -= dt; np[u] = 0; clk(cg, u, fr(f + off)); } sl[0][j] += acc * gL[u]; sl[1][j] += acc * gR[u]; f = fr(f + xd); }
                ph[u] = f; continue;
            }
            fb = fbv[u];
            if constexpr (G == 23) { const double n = noise(), g = fg, k = .7, hp = (n - (k + g) * s1[u] - s2[u]) / (1 + k * g + g * g), bp = g * hp + s1[u], lp = g * bp + s2[u]; s1[u] = g * hp + bp; s2[u] = g * bp + lp; const double m = d[1] * 2, v = m < 1 ? lp + (bp - lp) * m : bp + (hp - bp) * (m - 1); nl += v * gL[u]; nr += v * gR[u]; ph[u] = fr(ph[u] + inc[u]); continue; }
            if constexpr (G >= 27 && G <= 29) { n0[u] = n1[u]; s1[u] += (noise() - s1[u]) * nk; n1[u] = std::clamp(s1[u] * ng * 1.4, -2., 2.); nd = (n1[u] - n0[u]) * .25; }
            for (int k = 1; k < nq; k++) dq[k] = xd * R[k];
            if constexpr (G >= 19 && G <= 21) dq[1] = xd * R[1] * jr[u];
            x0 = ph[u] + par[u]; o0 = offP; na = n0[u]; double y0 = val<G>(q, 0, x0 + o0, o0), pv = y1[u];
            for (int j = 0; j < 4; j++)
            {
                const double y = val<G>(q, 1, x0 + xd + o0 + od, o0 + od); double cur = y;
                if ((cg < 14 || cg > 17) && std::abs(y - y0) > .04)
                {
                    double lo = 0, hi = 1, ya = y0, yb = y;
                    for (int z = 0; z < 7; z++) { const double m = (lo + hi) * .5, mo = o0 + m * od, ym = val<G>(q, m, x0 + m * xd + mo, mo), da = std::abs(ym - ya), db = std::abs(yb - ym); if (z == 0 && std::min(da, db) > .3 * std::max(da, db)) { lo = 0; hi = 1; ya = yb; break; } if (da > db) { hi = m; yb = ym; } else { lo = m; ya = ym; } }
                    const double J = yb - ya; if (std::abs(J) > .02) { const double e = 1 - (lo + hi) * .5; cur -= J * (1 - e) * (1 - e) * .5; pv += J * e * e * .5; }
                }
                sl[0][j] += pv * gL[u]; sl[1][j] += pv * gR[u]; pv = cur; y0 = y; x0 += xd; o0 += od; na += nd; if constexpr (cg == 15) fb = (fb + d[1] * std::sin(va::TAU_ * (x0 + o0 + fb))) * .5; else if constexpr (cg == 17) fb = (fb + d[1] * std::sin(va::TAU_ * ((x0 + o0) * .5 + fb))) * .5;
                for (int k = 1; k < nq; k++) { constexpr double per = G == 6 ? 2 : 1; double v = q[k] + dq[k]; if (v >= per) { v -= per; if (v >= 1 && G != 6) v = fr(v); if constexpr (G >= 19 && G <= 21) { jr[u] = std::pow(2., d[1] * std::sqrt(d[1]) * 2.5 * (noise() * .7 + .5)); dq[1] = std::min(.4, xd * R[1] * jr[u]); } } q[k] = v; }
            }
            y1[u] = pv; fbv[u] = fb; double p = ph[u] + inc[u] * am; while (p >= 1) { p -= 1; par[u] ^= 1; } while (p < 0) { p += 1; par[u] ^= 1; } ph[u] = p;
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
