#pragma once
// Algorithm oscillators (engine 3), same as dsp_alg.js in the mockup. Picked from the Algorithms bank of the wavetable browser; two knobs, Shape and Mod, change job per algorithm.
// FM 2-op, 4-op, 6-op (phase modulation, Kernel FM idea), String (Karplus-Strong), Modal (six struck modes), Vowel (three formants), Additive (24 harmonics).
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>
namespace whisker {
constexpr int kAlgCount = 7;
inline const char* const kAlgNames[kAlgCount] = { "FM 2-op", "FM 4-op", "FM 6-op", "String", "Modal", "Vowel", "Additive" };
struct AlgState
{
    double p[6] = {}; float buf[4096] = {}; int w = 0; double lp = 0, ex = 0, m1[6] = {}, m2[6] = {}, mc[6] = {}, mr[6] = {}, mg[6] = {}, s1[3] = {}, s2[3] = {}, fg[3] = {}, fk[3] = {}, ha[24] = {};
    uint32_t rs = 0; double t = 0, L = 100, d = .5, g = .99, nk = 1; int nh = 1;
    void init(int note, int o) { std::memset(p, 0, sizeof p); std::memset(buf, 0, sizeof buf); w = 0; lp = 0; ex = 0; std::memset(m1, 0, sizeof m1); std::memset(m2, 0, sizeof m2); std::memset(s1, 0, sizeof s1); std::memset(s2, 0, sizeof s2); rs = (uint32_t) (12345 + note * 977 + o * 131); t = 0; }
    double noise() { rs = rs * 1664525u + 1013904223u; return rs / 4294967296.0 * 2 - 1; }
    void ctl(int alg, double sh, double md, double f, double sr)
    {
        static const double BARR[6] = { 1, 2.756, 5.404, 8.933, 13.344, 18.64 }; static const double VOW[5][3] = { { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 270, 2290, 3010 }, { 570, 840, 2410 }, { 300, 870, 2240 } }; static const double VBW[3] = { 80, 90, 120 };
        constexpr double TAU = 6.283185307179586, PI = 3.141592653589793;
        if (alg == 3) { d = .25 + .75 * sh; g = std::exp(-6.9078 / ((.3 + md * md * 10) * std::max(1.0, f))); L = std::min(4090.0, std::max(2.0, sr / std::max(1.0, f) - (1 - d) / d)); }
        else if (alg == 4) { const double T = .1 + md * md * 6; for (int k = 0; k < 6; k++) { const double fk_ = f * ((k + 1) * (1 - sh) + BARR[k] * sh); if (fk_ > sr * .45) { mg[k] = 0; mc[k] = 0; mr[k] = 0; continue; } const double ww = TAU * fk_ / sr, r = std::exp(-1 / ((T / (1 + k * .5)) * sr)); mc[k] = 2 * r * std::cos(ww); mr[k] = r * r; mg[k] = std::sin(ww) / (k + 1); } }
        else if (alg == 5) { const double x = sh * 4; const int i = std::min(3, (int) std::floor(x)); const double fr = x - i; for (int j = 0; j < 3; j++) { const double F = std::min(sr * .45, VOW[i][j] * (1 - fr) + VOW[i + 1][j] * fr); fg[j] = std::tan(PI * F / sr); fk[j] = VBW[j] / F; } }
        else if (alg == 6) { int n = 0; double sa = 0; for (int k = 1; k <= 24; k++) { if (k * f > sr * .45) break; n = k; ha[k - 1] = std::pow((double) k, -(.5 + sh * 2)) * (k % 2 == 0 ? 1 - md : 1); sa += ha[k - 1]; } nh = n; nk = 1 / std::max(1.0, sa * .6); }
    }
    double tick(int alg, double sh, double md, double dt)
    {
        static const double FM2R[9] = { .5, 1, 1.5, 2, 3, 4, 5, 7, 8 }; static const double VGN[3] = { 1, .6, .35 };
        constexpr double TAU = 6.283185307179586, PI = 3.141592653589793; double s = 0;
        switch (alg)
        {
            case 0: { const double r = FM2R[(int) std::lround(sh * 8)], ix = md * 6; s = std::sin(TAU * p[0] + ix * std::sin(TAU * p[1])); p[0] += dt; p[1] += dt * r; break; }
            case 1: { const double ix = md * 2.5; s = std::sin(TAU * p[0] + ix * std::sin(TAU * p[1] + ix * std::sin(TAU * p[2] + ix * std::sin(TAU * p[3])))); p[0] += dt; p[1] += dt * (1 + sh); p[2] += dt * (2 + sh * 2); p[3] += dt * (3 + sh * 4); break; }
            case 2: { const double ix = md * 3, a = std::sin(TAU * p[0] + ix * std::sin(TAU * p[1] + ix * .6 * std::sin(TAU * p[2]))), b = std::sin(TAU * p[3] + ix * .7 * std::sin(TAU * p[4] + ix * .5 * std::sin(TAU * p[5]))); s = .65 * a + .35 * b;
                p[0] += dt; p[1] += dt * (1 + sh * 2); p[2] += dt * (1 + sh * 5); const double d2 = dt * 1.004; p[3] += d2 * 2; p[4] += d2 * (2 + sh * 3); p[5] += d2 * (3 + sh * 6); break; }
            case 3: { const double rp = w - L; const double fi = std::floor(rp); const int i0 = (int) fi; const double fr = rp - fi; const double y = buf[i0 & 4095] * (1 - fr) + buf[(i0 + 1) & 4095] * fr; lp += (y - lp) * d;
                double x = 0; if (t < L) { ex += (noise() - ex) * (.1 + .9 * sh); x = ex * .9; } const double v = x + lp * g; buf[w] = (float) v; w = (w + 1) & 4095; s = v; break; }
            case 4: { const double x = t == 0 ? 1 : 0; for (int k = 0; k < 6; k++) { const double y = mc[k] * m1[k] - mr[k] * m2[k] + x * mg[k]; m2[k] = m1[k]; m1[k] = y; s += y; } s *= .45; break; }
            case 5: { p[0] += dt; p[0] -= std::floor(p[0]); const double q = p[0], gl = q < .4 ? .5 * (1 - std::cos(PI * q / .4)) : q < .56 ? std::cos(PI * (q - .4) / .32) : 0;
                const double src = (gl - .302) * 1.5 + md * noise() * .5 * (.3 + gl);
                for (int j = 0; j < 3; j++) { const double gg = fg[j], k = fk[j], hp = (src - (k + gg) * s1[j] - s2[j]) / (1 + k * gg + gg * gg), bp = gg * hp + s1[j]; s1[j] = gg * hp + bp; const double l = gg * bp + s2[j]; s2[j] = gg * bp + l; s += k * bp * VGN[j]; } s *= 2.5; break; }
            case 6: { const double th = TAU * p[0], c2 = 2 * std::cos(th); double a = 0, b = std::sin(th); for (int k = 1; k <= nh; k++) { s += b * ha[k - 1]; const double nb = c2 * b - a; a = b; b = nb; } s *= nk; p[0] += dt; break; }
            default: break;
        }
        if (alg <= 2 || alg == 6) for (int j = 0; j < 6; j++) p[j] -= std::floor(p[j]);
        t += 1; return s;
    }
};
}
