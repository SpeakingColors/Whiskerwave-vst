// Shared DSP helpers (JUCE free): biquad, delay line, 2x and 4x oversampling around a nonlinearity.
#pragma once
#include <cmath>
#include <cstring>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <memory>
namespace whisker {
constexpr double kPi = 3.14159265358979323846, kTau = 2.0 * kPi;
inline double clampd(double x, double a, double b) { return x < a ? a : (x > b ? b : x); }
// Half-band low-pass for the High sound quality: the synth runs at twice the rate and this brings it back down.
// 49 taps, Kaiser window (beta 7); delay 24 samples at the high rate = 12 at the host rate. Only every other tap is not zero.
struct HalfbandDown {
  static constexpr int T = 49; double h[T]; float buf[2][2 * T] = {}; int p = 0;
  HalfbandDown() { auto I0 = [](double x) { double s = 1, t = 1; for (int k = 1; k < 30; k++) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; }; const double b = 7.0; double sum = 0;
    for (int i = 0; i < T; i++) { const int n = i - T / 2; const double r = (double)n / (T / 2), w = I0(b * std::sqrt(std::max(0.0, 1 - r * r))) / I0(b); h[i] = (n == 0 ? .5 : (n % 2 ? std::sin(kPi * n / 2) / (kPi * n) : 0)) * w; sum += h[i]; }
    for (double& x : h) x /= sum; }
  void reset() { std::memset(buf, 0, sizeof buf); p = 0; }
  // in: 2n samples per channel at the high rate; out: n samples
  void process(const float* inL, const float* inR, float* outL, float* outR, int n) {
    for (int m = 0; m < n; m++) {
      for (int j = 0; j < 2; j++) { p = (p + 1) % T; buf[0][p] = buf[0][p + T] = inL[2 * m + j]; buf[1][p] = buf[1][p + T] = inR[2 * m + j]; }
      double a = 0, b = 0; const float* l = &buf[0][p + 1]; const float* r = &buf[1][p + 1]; for (int k = 0; k < T; k++) { a += h[k] * l[k]; b += h[k] * r[k]; } outL[m] = (float)a; outR[m] = (float)b; } }
};
inline double fastTanh(double x) {
  if (x > 3) return 1; if (x < -3) return -1;
  const double x2 = x * x; return x * (27 + x2) / (27 + 9 * x2);
}
inline double dbv(double d) { return std::pow(10.0, d / 20.0); }
inline double mtof(double n) { return 440.0 * std::pow(2.0, (n - 69.0) / 12.0); }

enum class BT { lp, hp, bp, notch, ap, peak, ls, hs };
struct BiS {
  double s[4] = {0, 0, 0, 0}, b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
  void set(BT type, double f, double q, double gdb, double sr) {
    f = clampd(f, 10, sr * .49); q = std::max(q, .05);
    const double w = kTau * f / sr, c = std::cos(w), sn = std::sin(w), al = sn / (2 * q), A = std::pow(10.0, gdb / 40);
    double B0 = 1, B1 = 0, B2 = 0, a0 = 1, A1 = 0, A2 = 0;
    switch (type) {
      case BT::lp: B0 = (1 - c) / 2; B1 = 1 - c; B2 = B0; a0 = 1 + al; A1 = -2 * c; A2 = 1 - al; break;
      case BT::hp: B0 = (1 + c) / 2; B1 = -(1 + c); B2 = B0; a0 = 1 + al; A1 = -2 * c; A2 = 1 - al; break;
      case BT::bp: B0 = al; B1 = 0; B2 = -al; a0 = 1 + al; A1 = -2 * c; A2 = 1 - al; break;
      case BT::notch: B0 = 1; B1 = -2 * c; B2 = 1; a0 = 1 + al; A1 = -2 * c; A2 = 1 - al; break;
      case BT::ap: B0 = 1 - al; B1 = -2 * c; B2 = 1 + al; a0 = 1 + al; A1 = -2 * c; A2 = 1 - al; break;
      case BT::peak: B0 = 1 + al * A; B1 = -2 * c; B2 = 1 - al * A; a0 = 1 + al / A; A1 = -2 * c; A2 = 1 - al / A; break;
      case BT::ls: { const double sq = 2 * std::sqrt(A) * al; B0 = A * ((A + 1) - (A - 1) * c + sq); B1 = 2 * A * ((A - 1) - (A + 1) * c); B2 = A * ((A + 1) - (A - 1) * c - sq); a0 = (A + 1) + (A - 1) * c + sq; A1 = -2 * ((A - 1) + (A + 1) * c); A2 = (A + 1) + (A - 1) * c - sq; break; }
      case BT::hs: { const double sq = 2 * std::sqrt(A) * al; B0 = A * ((A + 1) + (A - 1) * c + sq); B1 = -2 * A * ((A - 1) + (A + 1) * c); B2 = A * ((A + 1) + (A - 1) * c - sq); a0 = (A + 1) - (A - 1) * c + sq; A1 = 2 * ((A - 1) - (A + 1) * c); A2 = (A + 1) - (A - 1) * c - sq; break; }
    }
    b0 = B0 / a0; b1 = B1 / a0; b2 = B2 / a0; a1 = A1 / a0; a2 = A2 / a0;
  }
  double p(int ch, double x) { double* st = s + ch * 2; const double y = b0 * x + st[0]; st[0] = b1 * x - a1 * y + st[1]; st[1] = b2 * x - a2 * y; return y; }
  void reset() { s[0] = s[1] = s[2] = s[3] = 0; }
};

struct DelayLine {
  std::vector<float> b; int m = 1, w = 0;
  DelayLine() {}
  explicit DelayLine(int mx) { init(mx); }
  void init(int mx) { int n = 2; while (n < mx + 8) n <<= 1; b.assign(n, 0.f); m = n - 1; w = 0; }
  void write(double x) { b[w] = (float)x; w = (w + 1) & m; }
  double read(double d) const {
    const double p = w - 1 - d; const int i = (int)std::floor(p); const double f = p - i;
    const double xm = b[(i - 1) & m], x0 = b[i & m], x1 = b[(i + 1) & m], x2 = b[(i + 2) & m];
    const double c1 = .5 * (x1 - xm), c2 = xm - 2.5 * x0 + 2 * x1 - .5 * x2, c3 = .5 * (x2 - xm) + 1.5 * (x0 - x1);
    return ((c3 * f + c2) * f + c1) * f + x0;
  }
  void clear() { std::fill(b.begin(), b.end(), 0.f); }
};

struct OS2 {
  BiS u1, u2, d1, d2; double sr = 0; std::unique_ptr<struct OS2> tw;
  void prep(double s) { if (sr != s) { sr = s; u1.set(BT::lp, s * .46, .5412, 0, s * 2); d1 = u1; u2.set(BT::lp, s * .46, 1.3066, 0, s * 2); d2 = u2; } }
  template <class F> double p(int ch, double x, F fn, double a, double b) {
    const double ya = fn(u2.p(ch, u1.p(ch, x * 2)), a, b), yb = fn(u2.p(ch, u1.p(ch, 0)), a, b);
    const double o = d2.p(ch, d1.p(ch, ya)); d2.p(ch, d1.p(ch, yb)); return o;
  }
  double lin(int ch, double x);
  void warm() { if (!tw) tw.reset(new OS2()); } // call off the audio thread before lin() is used
};
inline double OS2::lin(int ch, double x) { if (!tw) return x; tw->prep(sr); return tw->p(ch, x, [](double v, double, double) { return v; }, 0, 0); }
inline const double OS4C[5][5] = {{0.00026000016422421862, 0.00035970605427461925, 0.00026000016422421862, -1.510402736507739, 0.58533362714654935}, {1, -0.33272726345019515, 0.99999999999999989, -1.49596813049709, 0.67490137750001511}, {1, -0.98739672516438948, 1, -1.4804812904749551, 0.79287245548307661}, {1, -1.2177490818032131, 1.0000000000000002, -1.4768812156355668, 0.89218439530409421}, {1, -1.2964707096911294, 0.99999999999999978, -1.4943179708173511, 0.96692050659365281}};
struct OS4 {
  BiS u[5], d[5]; double sr = 0; std::unique_ptr<struct OS4> tw;
  OS4() { for (int i = 0; i < 5; i++) { u[i].b0 = d[i].b0 = OS4C[i][0]; u[i].b1 = d[i].b1 = OS4C[i][1]; u[i].b2 = d[i].b2 = OS4C[i][2]; u[i].a1 = d[i].a1 = OS4C[i][3]; u[i].a2 = d[i].a2 = OS4C[i][4]; } }
  void prep(double s) { sr = s; }
  template <class F> double p(int ch, double x, F fn, double a, double b) {
    double o = 0;
    for (int k = 0; k < 4; k++) { double v = k ? 0 : x * 4; for (int i = 0; i < 5; i++) v = u[i].p(ch, v); v = fn(v, a, b); for (int i = 0; i < 5; i++) v = d[i].p(ch, v); if (!k) o = v; }
    return o;
  }
  double lin(int ch, double x);
  void warm() { if (!tw) tw.reset(new OS4()); }
};
inline double OS4::lin(int ch, double x) { if (!tw) return x; return tw->p(ch, x, [](double v, double, double) { return v; }, 0, 0); }
// 16 times oversampling (4 times inside 4 times) for the curves with hard corners: hard clip, fold and the wavefolder.
struct OS16 {
  OS4 a, b, ta, tb;
  template <class F> double p(int ch, double x, F fn, double pa, double pb) { OS4& in = b; return a.p(ch, x, [&in, ch, &fn](double v, double qa, double qb) { return in.p(ch, v, fn, qa, qb); }, pa, pb); }
  double lin(int ch, double x) { OS4& in = tb; auto id = [](double v, double, double) { return v; }; return ta.p(ch, x, [&in, ch, &id](double v, double, double) { return in.p(ch, v, id, 0, 0); }, 0, 0); }
};
// Shaper as a table with first order antiderivative anti-aliasing (ADAA). The nodes follow the bits of a float, so the grid is
// 32 points per octave from 1/4096 up: fine where saturation curves bend (near zero), coarse where they are flat.
// Each node keeps the antiderivative and the curve; between nodes a cubic Hermite is used, so the two always agree.
struct ShTab {
  enum { K = 5, NOCT = 16, N = NOCT << K }; static constexpr double C = 1.0 / 4096;
  double G[2][N + 2] = {}, g[2][N + 2] = {};
  static double pos(int i) { return std::ldexp(1.0 + (i & 31) / 32.0, -12 + (i >> K)) - C; }
  template <class F> void build(F fn) {
    for (int s = 0; s < 2; s++) { const double sg = s ? -1 : 1; G[s][0] = 0; g[s][0] = sg * fn(0.0);
      for (int i = 0; i <= N; i++) { const double a = pos(i), b = pos(i + 1), h = b - a, fb = sg * fn(sg * b), fm = sg * fn(sg * (a + h * .5)); g[s][i + 1] = fb; G[s][i + 1] = G[s][i] + h / 6 * (g[s][i] + 4 * fm + fb); } }
  }
  struct St { double v = 0, F = 0; };
  double p(St& st, double v) const {
    const int s = v < 0; const double a0 = s ? -v : v; const float x = (float)((a0 > 8 ? 8 : a0) + C); uint32_t u; std::memcpy(&u, &x, 4);
    const int e = (int)(u >> 23) - 115, i = (e << K) + (int)((u >> 18) & 31); const double t = (u & 0x3FFFF) * (1.0 / 262144), h = std::ldexp(1.0, e - 12) * (1.0 / 32);
    const double G0 = G[s][i], G1 = G[s][i + 1], d0 = g[s][i] * h, d1 = g[s][i + 1] * h, t2 = t * t, t3 = t2 * t;
    const double F = (2 * t3 - 3 * t2 + 1) * G0 + (t3 - 2 * t2 + t) * d0 + (3 * t2 - 2 * t3) * G1 + (t3 - t2) * d1, vq = s ? C - (double)x : (double)x - C, dv = vq - st.v;
    double y;
    if (dv > 1e-6 || dv < -1e-6) y = (F - st.F) / dv;
    else { const double dG = (6 * t2 - 6 * t) * (G0 - G1) / h + (3 * t2 - 4 * t + 1) * g[s][i] + (3 * t2 - 2 * t) * g[s][i + 1]; y = s ? -dG : dG; }
    st.v = vq; st.F = F; return y;
  }
};
inline const ShTab& tanhTab() { static const std::unique_ptr<ShTab> T = [] { auto t = std::make_unique<ShTab>(); t->build([](double v) { return std::tanh(v); }); return t; }(); return *T; }
} // namespace whisker
