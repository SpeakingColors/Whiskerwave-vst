// Built-in attack sounds (clicks, plucks, thumps) made from maths when the sample rate is set: no recorded audio.
// Same generator as the SupurrSaw sample bank (Studio 87, AGPL) and as makeClicks() in the mockup engine.
#pragma once
#include <cmath>
#include <cstdint>
#include <vector>
#include <memory>
namespace whisker {
constexpr int kClickCount = 40;
inline bool clickKeyed(int i) { return (i >= 13 && i <= 17) || i == 21 || i == 26 || i == 28 || i == 33 || i == 34 || i == 37; } // plucks and chimes follow the key
struct ClickBank { std::vector<float> d[kClickCount]; };
inline std::unique_ptr<ClickBank> makeClicks(double sr) {
  auto bank = std::make_unique<ClickBank>();
  uint32_t seed = 987654321u;
  auto rnd = [&]() { seed = seed * 1664525u + 1013904223u; return (double)(seed >> 8) / 16777216.0 * 2.0 - 1.0; };
  const double TP = 6.283185307179586, PI_ = 3.141592653589793;
  auto N = [&](double sec) { return (int)std::floor(sec * sr); };
  auto sgn = [](double x) { return x > 0 ? 1.0 : (x < 0 ? -1.0 : 0.0); };
  typedef std::vector<float> Buf;
  auto fin = [&](int id, Buf a) { double pk = 1e-9; for (float v : a) pk = std::max(pk, (double)std::fabs(v)); const double g = 0.9 / pk; const int n = std::min(64, (int)a.size() >> 2);
    for (int i = 0; i < n; ++i) { float& v = a[a.size() - 1 - i]; v = (float)(v * ((double)i / n)); } for (float& v : a) v = (float)(v * g); bank->d[id] = std::move(a); };
  auto lpn = [&](Buf& a, double c) -> Buf& { double y = 0; for (float& v : a) { y += c * (v - y); v = (float)y; } return a; };
  auto hpn = [&](Buf& a, double c) -> Buf& { double y = 0; for (float& v : a) { y += c * (v - y); v = (float)(v - y); } return a; };
  auto bpn = [&](Buf& a, double f0, double f1) -> Buf& { lpn(a, 1 - std::exp(-TP * f1 / sr)); return hpn(a, 1 - std::exp(-TP * f0 / sr)); };
  auto sweep = [&](double len, double f0, double f1, double tau, double dec, double sat) { Buf a(N(len), 0.f); double ph = 0; for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr, f = f1 + (f0 - f1) * std::exp(-t / tau); ph += f / sr; const double v = std::sin(TP * ph) * std::exp(-t / dec); a[i] = (float)(sat != 0 ? std::tanh(v * sat) : v); } return a; };
  auto ks = [&](double len, double f, double damp, double bright) { const int D = std::max(2, (int)std::floor(sr / f + 0.5)); Buf buf(D, 0.f), a(N(len), 0.f); double lp = 0;
    for (int i = 0; i < D; ++i) { lp += bright * (rnd() - lp); const double r2 = rnd(); buf[i] = (float)(lp * 1.5 + r2 * 0.3 * bright); }
    int p = 0; double prev = 0; for (size_t i = 0; i < a.size(); ++i) { const double x = buf[p], y = (x + prev) * 0.5 * (1 - damp) + x * damp; prev = x; buf[p] = (float)(y * 0.9995); a[i] = (float)x; if (++p >= D) p = 0; } return a; };
  { Buf a(N(0.012), 0.f); for (size_t i = 0; i < a.size(); ++i) a[i] = (float)(rnd() * std::exp(-(double)i / sr / 0.0012)); fin(1, lpn(a, 0.25)); }
  { Buf a(N(0.01), 0.f); for (size_t i = 0; i < a.size(); ++i) a[i] = (float)(rnd() * std::exp(-(double)i / sr / 0.0007)); a[0] = 1.f; fin(2, hpn(a, 0.06)); }
  { Buf a(N(0.02), 0.f); for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr; const double r = rnd(); a[i] = (float)((std::sin(TP * 1900 * t) * 0.8 + r * 0.4) * std::exp(-t / 0.0022)); } fin(3, a); }
  { Buf a = sweep(0.4, 240, 48, 0.035, 0.12, 0); for (int i = 0; i < N(0.004); ++i) { const double r = rnd(); a[i] = (float)(a[i] + r * 0.3 * (1 - (double)i / N(0.004))); } fin(4, a); }
  fin(5, sweep(0.45, 520, 52, 0.022, 0.16, 3.2));
  fin(6, sweep(0.6, 70, 38, 0.06, 0.22, 0));
  { Buf a(N(0.35), 0.f), t1 = sweep(0.2, 260, 185, 0.02, 0.05, 0), nz(a.size(), 0.f); for (size_t i = 0; i < nz.size(); ++i) nz[i] = (float)(rnd() * std::exp(-(double)i / sr / 0.07)); bpn(nz, 900, 9000); for (size_t i = 0; i < a.size(); ++i) a[i] = (float)(nz[i] * 1.1 + (i < t1.size() ? t1[i] * 0.7 : 0.0)); fin(7, a); }
  { Buf a(N(0.2), 0.f), t1 = sweep(0.1, 300, 210, 0.012, 0.03, 0), nz(a.size(), 0.f); for (size_t i = 0; i < nz.size(); ++i) nz[i] = (float)(rnd() * std::exp(-(double)i / sr / 0.035)); bpn(nz, 1200, 8000); for (size_t i = 0; i < a.size(); ++i) a[i] = (float)(nz[i] * 1.2 + (i < t1.size() ? t1[i] * 0.5 : 0.0)); fin(8, a); }
  { Buf a(N(0.32), 0.f); for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr; double e = 0; for (int k = 0; k < 4; ++k) { const double tk = t - k * 0.011; if (tk >= 0) e += (k < 3 ? std::exp(-tk / 0.003) : std::exp(-tk / 0.09)); } a[i] = (float)(rnd() * e); } fin(9, bpn(a, 800, 3500)); }
  { Buf a(N(0.08), 0.f); for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr; const double r = rnd(); a[i] = (float)((std::sin(TP * 1750 * t) * 0.7 + std::sin(TP * 480 * t) * 0.6 + r * 0.3) * std::exp(-t / 0.012)); } fin(10, a); }
  { Buf a(N(0.12), 0.f); for (size_t i = 0; i < a.size(); ++i) a[i] = (float)(rnd() * std::exp(-(double)i / sr / 0.016)); hpn(a, 0.55); fin(11, hpn(a, 0.5)); }
  { Buf a(N(0.6), 0.f); const double r6[6] = {1, 1.4471, 1.6170, 1.9265, 2.5028, 2.6637}; for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr; double v = 0; for (double q : r6) v += sgn(std::sin(TP * 330 * q * t)); const double r = rnd(); a[i] = (float)((v / 6 * 0.7 + r * 0.5) * std::exp(-t / 0.11)); } hpn(a, 0.5); fin(12, hpn(a, 0.45)); }
  fin(13, ks(1.4, 261.63, 0.55, 0.35));
  fin(14, ks(1.6, 261.63, 0.12, 1.0));
  { Buf a = ks(0.5, 261.63, 0.7, 0.8); for (size_t i = 0; i < a.size(); ++i) a[i] = (float)(a[i] * std::exp(-(double)i / sr / 0.14)); fin(15, a); }
  { Buf a(N(1.8), 0.f); const double f = 261.63; for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr, m = std::sin(TP * f * 3.5 * t) * 2.6 * std::exp(-t / 0.18); a[i] = (float)(std::sin(TP * f * t + m) * std::exp(-t / 0.5)); } fin(16, a); }
  { Buf a(N(2.4), 0.f); const double f = 523.25, pr[5] = {1, 2.76, 5.4, 8.93, 11.34}, am[5] = {1, 0.55, 0.3, 0.18, 0.1}, dc[5] = {1.4, 0.7, 0.4, 0.25, 0.15}; for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr; double v = 0; for (int k = 0; k < 5; ++k) v += am[k] * std::sin(TP * f * pr[k] * t) * std::exp(-t / dc[k]); a[i] = (float)v; } fin(17, a); }
  { Buf a(N(0.22), 0.f); double ph = 0; for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr, f = 160 + 4200 * std::exp(-t / 0.03); ph += f / sr; a[i] = (float)(sgn(std::sin(TP * ph)) * 0.6 * std::exp(-t / 0.07) + std::sin(TP * ph) * 0.4 * std::exp(-t / 0.07)); } fin(18, a); }
  { Buf a(N(0.5), 0.f); for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr; a[i] = (float)(rnd() * std::pow(std::sin(PI_ * std::min(1.0, t / 0.5)), 1.5) * std::exp(-t / 0.3)); } fin(19, bpn(a, 500, 6500)); }
  auto saw = [](double f, double t) { return 2.0 * std::fmod(f * t, 1.0) - 1.0; };
  { Buf a(N(0.05), 0.f); for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr; const double r = rnd(); a[i] = (float)(r * 0.5 * std::exp(-t / 0.004) + std::sin(TP * 180 * t) * std::exp(-t / 0.012)); } fin(20, lpn(a, 0.35)); }
  { Buf a = ks(0.15, 523.25, 0.3, 1.0); for (size_t i = 0; i < a.size(); ++i) a[i] = (float)(a[i] * std::exp(-(double)i / sr / 0.03)); fin(21, a); }
  { Buf a(N(0.006), 0.f); for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr; const double r = rnd(); a[i] = (float)((r * 0.5 + std::sin(TP * 3200 * t)) * std::exp(-t / 0.0005)); } fin(22, hpn(a, 0.2)); }
  fin(23, sweep(0.03, 1800, 300, 0.006, 0.012, 1.5));
  fin(24, sweep(0.08, 900, 120, 0.012, 0.04, 2));
  { Buf a(N(0.09), 0.f); for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr, env = (1 - std::exp(-t / 0.004)) * std::exp(-t / 0.035); const double r = rnd(); a[i] = (float)((saw(440, t) * 0.6 + r * 0.7) * env); } fin(25, bpn(a, 1500, 7000)); }
  { Buf a(N(0.14), 0.f); for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr, env = (1 - std::exp(-t / 0.01)) * std::exp(-t / 0.06); const double r = rnd(); a[i] = (float)((std::sin(TP * 261.63 * t) * 0.5 + std::sin(TP * 523.25 * t) * 0.35 + std::sin(TP * 785 * t) * 0.25 + r * 0.5) * env); } fin(26, a); }
  { Buf a(N(0.15), 0.f); for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr, env = (1 - std::exp(-t / 0.006)) * std::exp(-t / 0.05); const double r = rnd(); a[i] = (float)(r * env); } fin(27, bpn(a, 2500, 7000)); }
  { Buf a = ks(0.06, 261.63, 0.4, 1.0); for (size_t i = 0; i < a.size(); ++i) a[i] = (float)(a[i] * std::exp(-(double)i / sr / 0.02)); fin(28, a); }
  { Buf a(N(0.04), 0.f); for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr; const double r = rnd(); a[i] = (float)((std::sin(TP * 900 * t) * 0.8 + std::sin(TP * 2400 * t) * 0.5 + r * 0.15) * std::exp(-t / 0.006)); } fin(29, a); }
  { Buf a(N(0.06), 0.f); for (size_t i = 0; i < a.size(); ++i) a[i] = (float)(rnd() * std::exp(-(double)i / sr / 0.006)); lpn(a, 0.12); for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr; a[i] = (float)(a[i] + std::sin(TP * 110 * t) * std::exp(-t / 0.02) * 0.8); } fin(30, a); }
  { Buf a(N(0.12), 0.f); for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr, env = (1 - std::exp(-t / 0.01)) * std::exp(-t / 0.04); const double r = rnd(); a[i] = (float)((saw(233, t) * 0.5 + r * 0.6) * env); } fin(31, bpn(a, 500, 5000)); }
  { Buf a(N(0.03), 0.f); for (size_t i = 0; i < a.size(); ++i) a[i] = (float)(rnd() * std::exp(-(double)i / sr / 0.002)); fin(32, lpn(a, 0.4)); }
  { Buf a(N(0.2), 0.f); const double f = 1046.5; for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr; a[i] = (float)(std::sin(TP * f * t) * std::exp(-t / 0.03) + 0.5 * std::sin(TP * f * 5.4 * t) * std::exp(-t / 0.008)); } fin(33, a); }
  { Buf a = ks(0.3, 261.63, 0.45, 0.6); for (size_t i = 0; i < a.size(); ++i) a[i] = (float)(a[i] * std::exp(-(double)i / sr / 0.07)); fin(34, lpn(a, 0.5)); }
  { Buf a = ks(0.14, 196, 0.5, 0.5); for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr; a[i] = (float)(a[i] * std::exp(-t / 0.03) * 0.8 + std::sin(TP * 130 * t) * std::exp(-t / 0.022) * 0.6); } fin(35, a); } // short and snappy
  { Buf a(N(0.14), 0.f); for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr; const double r = rnd(); a[i] = (float)((r * 0.8 + std::sin(TP * 220 * t) * 0.9) * std::exp(-t / 0.03) * std::min(1.0, t / 0.001)); } fin(36, lpn(a, 0.15)); }
  { Buf a = ks(0.25, 329.63, 0.5, 0.45); for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr; a[i] = (float)(a[i] * std::exp(-t / 0.07) + 0.7 * std::sin(TP * (180 * t + 3 * (1 - std::exp(-t / 0.02)))) * std::exp(-t / 0.05)); } fin(37, a); }
  { Buf a(N(0.08), 0.f); for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr; const double r = rnd(); a[i] = (float)(r * std::exp(-t / 0.012) + 0.8 * std::sin(TP * 150 * t) * std::exp(-t / 0.03)); } fin(38, lpn(a, 0.3)); }
  { Buf a(N(0.15), 0.f); for (size_t i = 0; i < a.size(); ++i) { const double t = (double)i / sr; const double r = rnd(); a[i] = (float)(std::sin(TP * (55 * t + 0.875 * (1 - std::exp(-t / 0.025)))) * std::exp(-t / 0.05) + 0.3 * r * std::exp(-t / 0.004)); } fin(39, lpn(a, 0.35)); }
  return bank;
}
} // namespace whisker
