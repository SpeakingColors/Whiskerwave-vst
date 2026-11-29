// Envelopes, LFO and random sources (port of Env and Lfo in dsp2.js). Audio thread only.
#pragma once
#include "Dsp.h"
#include <cstdint>
namespace whisker {
struct Rng {
  uint64_t s = 0x9E3779B97F4A7C15ull;
  double next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (double)(s >> 11) * (1.0 / 9007199254740992.0); } // [0,1)
  double bi() { return next() * 2 - 1; }
};
inline Rng gRng;
inline double curveG(double x, double k) { return std::fabs(k) < 1e-3 ? x : (1 - std::exp(-k * x)) / (1 - std::exp(-k)); }

struct Env {
  int st = 0; double v = 0, x = 0, v0 = 0, t = 0, a0 = 0, y = 0, u = 1; int rf = 0, an = 0, lp = 0; double dly = 0, dlt = 0; // an: 0 digital, 1 analog, 2 PPG; lp: 0 off, 1 AD loop, 2 ADSR loop; dly: Delay stage in ms
  void on() { a0 = st == 0 ? 0 : v; st = 1; x = 0; t = 0; dlt = 0; }
  void off() { if (st != 0 && st != 5) { st = 5; x = 0; v0 = v; } }
  double tickP(double dt, double a, double h, double d, double s, double r) { // PPG character: straight segments; same as tickP() in the mockup
    switch (st) {
      case 1: x += dt * 1000 / a; if (x >= 1) { x = 0; v = 1; st = h > 0 ? 2 : 3; } else v = a0 + (1 - a0) * x; break;
      case 2: x += dt * 1000 / h; v = 1; if (x >= 1) { x = 0; st = 3; } break;
      case 3: x += dt * 1000 / d; if (x >= 1) { x = 1; st = 4; v = s; if (lp == 1) { st = 1; x = 0; a0 = s; } else if (lp == 2) { st = 6; x = 0; v0 = s; } } else v = 1 - (1 - s) * x; break;
      case 4: v = s; break;
      case 5: x += dt * 1000 / r; if (x >= 1) { v = 0; st = 0; } else v = v0 * (1 - x); break;
      case 6: x += dt * 1000 / r; if (x >= 1) { v = 0; st = 1; x = 0; a0 = 0; } else v = v0 * (1 - x); break;
      default: v = 0;
    }
    return v;
  }
  double tickA(double dt, double a, double h, double d, double s, double r) { // analog character: RC charge attack, exponential decay and release; same as tickA() in the mockup
    const double KA = 1.2, KD = 5, ra = 1 / (1 - std::exp(-KA)), rd = 1 / (1 - std::exp(-KD)), ed = std::exp(-KD);
    switch (st) {
      case 1: x += dt * 1000 / a; if (x >= 1) { x = 0; v = 1; st = h > 0 ? 2 : 3; } else v = a0 + (1 - a0) * (1 - std::exp(-KA * x)) * ra; break;
      case 2: x += dt * 1000 / h; v = 1; if (x >= 1) { x = 0; st = 3; } break;
      case 3: x += dt * 1000 / d; if (x >= 1) { x = 1; st = 4; v = s; if (lp == 1) { st = 1; x = 0; a0 = s; } else if (lp == 2) { st = 6; x = 0; v0 = s; } } else v = s + (1 - s) * (std::exp(-KD * x) - ed) * rd; break;
      case 6: x += dt * 1000 / r; if (x >= 1) { v = 0; st = 1; x = 0; a0 = 0; } else v = v0 * (std::exp(-KD * x) - ed) * rd; break;
      case 4: v = s; break;
      case 5: x += dt * 1000 / r; if (x >= 1) { v = 0; st = 0; } else v = v0 * (std::exp(-KD * x) - ed) * rd; break;
      default: v = 0;
    }
    return v;
  }
  double tick(double dt, double a, double h, double d, double s, double r, double ca, double c) {
    if (dly > 0 && st == 1 && dlt < dly) { dlt += dt * 1000; v = a0; return v; } // Delay stage (DADSR)
    if (an == 2) return tickP(dt, a, h, d, s, r);
    if (an) return tickA(dt, a, h, d, s, r);
    switch (st) {
      case 1: x += dt * 1000 / a; if (x >= 1) { x = 0; v = 1; st = h > 0 ? 2 : 3; } else v = a0 + (1 - a0) * curveG(x, ca * 5); break;
      case 2: x += dt * 1000 / h; v = 1; if (x >= 1) { x = 0; st = 3; } break;
      case 3: x += dt * 1000 / d; if (x >= 1) { x = 1; st = 4; v = s; if (lp == 1) { st = 1; x = 0; a0 = s; } else if (lp == 2) { st = 6; x = 0; v0 = s; } } else v = s + (1 - s) * (1 - curveG(x, -c * 5)); break;
      case 6: x += dt * 1000 / r; if (x >= 1) { v = 0; st = 1; x = 0; a0 = 0; } else v = v0 * (1 - curveG(x, -c * 5)); break; // ADSR loop: release, then attack again while the key is held
      case 4: v = s; break;
      case 5: x += dt * 1000 / r; if (x >= 1) { v = 0; st = 0; } else v = v0 * (1 - curveG(x, -c * 5)); break;
      default: v = 0;
    }
    return v;
  }
  // drawn shape; lm 0 off, 1 loop all, 2 hold at end marker, 3 loop markers
  double drawTick(double dt, double len, int lm, double ls, double le, const float* pts, int n, double rel, double slew) {
    auto at = [&](double u_) { const double p = clampd(u_, 0, 1) * (n - 1); const int i = std::min(n - 2, (int)std::floor(p)); const double f = p - i; return pts[i] * (1 - f) + pts[i + 1] * f; };
    if (le < ls + .001) std::swap(ls, le);
    double yy;
    if (st >= 1 && st <= 4) {
      t += dt * 1000; double uu = t / len;
      if (lm == 1) { if (uu >= 1) { t = std::fmod(t, len); uu = t / len; } }
      else if (lm == 2) { if (uu >= le) { uu = le; t = le * len; } }
      else if (lm == 3 && le - ls > .002) { if (uu >= le) { uu = ls + std::fmod(uu - ls, le - ls); t = uu * len; } }
      else if (uu >= 1) { uu = 1; st = 4; }
      u = uu; yy = at(uu); y = yy;
    } else if (st == 5) {
      if ((lm == 2 || lm == 3) && u < 1 && !rf) { t += dt * 1000; u = t / len; if (u >= 1) { u = 1; rf = 1; x = 0; v0 = v; } yy = at(u); }
      else { if (!rf) { rf = 1; x = 0; v0 = v; } x += dt * 1000 / std::max(1.0, rel); if (x >= 1) { st = 0; v = 0; rf = 0; return 0; } yy = v0 * (1 - x); }
    } else { v = 0; rf = 0; return 0; }
    if (st == 1 && x == 0 && t <= dt * 1000 + 1e-9 && a0 == 0) v = yy;
    const double k = 1 - std::exp(-dt * 1000 / std::max(.05, slew)); v += (yy - v) * k;
    if (st != 5) rf = 0;
    return v;
  }
};

struct Lfo {
  double ph = 0, sh = 0, sh2 = 0, sm = 0, fade = 0; int si = -1; double sv = 0, sa = 0, wk = 0; int dir = 1; double amp = 1;
  bool os = false, done = false; double dl = 0, el = 0, cx = 1, cy = 1, cz = 20, lg = .4; // os: Envelope (once) mode; dl: Delay in ms; c*: chaos state
  void start(double p) { el = 0; done = false; cx = 1; cy = 1; cz = 20; lg = .4; ph = p; si = -1; wk = 0; dir = 1; amp = 1; fade = 0; sh2 = gRng.bi(); sh = gRng.bi(); sm = 0; }
  double tick(double dt, double rate, int shape, double smooth, double fadeMs, const float* custom, int cn) {
    if (dl > 0) { el += dt * 1000; if (el < dl) return 0; }
    if (os) { if (done) return sm; if (ph + rate * dt >= 1) { ph = .999999; done = true; } }
    ph += rate * dt; bool wrapped = false; if (ph >= 1) { ph -= std::floor(ph); wrapped = true; }
    if (wrapped) { sh = sh2; sh2 = gRng.bi(); dir = gRng.next() < .5 ? 1 : -1; amp = .4 + gRng.next() * .6; }
    const double p = ph; double v = 0;
    switch (shape) {
      case 0: v = std::sin(kTau * p); break;
      case 1: v = p < .5 ? 4 * p - 1 : 3 - 4 * p; break;
      case 2: v = 2 * p - 1; break;
      case 3: v = 1 - 2 * p; break;
      case 4: v = p < .5 ? 1 : -1; break;
      case 5: v = sh; break;
      case 6: { const double t = (1 - std::cos(kPi * p)) * .5; v = sh * (1 - t) + sh2 * t; break; }
      case 7: { const double q = p * cn; const int i = (int)std::floor(q) % cn; const double f = q - std::floor(q); v = custom[i] * (1 - f) + custom[(i + 1) % cn] * f; break; }
      case 8: case 9: case 13: { const int nn = shape == 8 ? 4 : 8; const int idx = (int)std::floor(p * nn); if (idx != si) { si = idx; sv = shape == 13 ? (gRng.next() < .5 ? 1 : -1) : gRng.bi(); } v = sv; break; }
      case 10: { const double q = p * 4; const int idx = (int)std::floor(q); if (idx != si) { si = idx; sa = sv; sv = gRng.bi(); } const double f = q - idx; v = sa * (1 - f) + sv * f; break; }
      case 11: { wk += gRng.bi() * std::sqrt(std::max(rate, .05) * dt) * 1.6; if (wk > 1) wk = 2 - wk; if (wk < -1) wk = -2 - wk; wk = clampd(wk, -1, 1); v = wk; break; }
      case 12: v = gRng.bi(); break;
      case 14: v = (dir > 0 ? 2 * p - 1 : 1 - 2 * p) * amp; break;
      case 15: case 16: { const double h = rate * dt * (shape == 15 ? 1.5 : 6); const int ns = std::max(1, (int)std::ceil(h / .005)); const double st = h / ns; double x = cx, y = cy, z = cz; // chaos: Lorenz or Rossler
        for (int k = 0; k < ns; k++) { double dx, dy, dz; if (shape == 15) { dx = 10 * (y - x); dy = x * (28 - z) - y; dz = x * y - 8.0 / 3 * z; } else { dx = -y - z; dy = x + .2 * y; dz = .2 + z * (x - 5.7); } x += dx * st; y += dy * st; z += dz * st; }
        if (!std::isfinite(x + y + z)) { x = 1; y = 1; z = 20; } cx = x; cy = y; cz = z; v = clampd(shape == 15 ? x / 20 : x / 11, -1, 1); break; }
      case 17: { const int idx = (int)std::floor(p * 8); if (idx != si) { si = idx; lg = 3.9 * lg * (1 - lg); if (!(lg > 0 && lg < 1)) lg = .4; } v = lg * 2 - 1; break; }
    }
    if (smooth > 0) { const double a = 1 - std::exp(-dt / (0.0005 + smooth * 0.2)); sm += (v - sm) * a; v = sm; }
    if (fadeMs > 0) { fade = std::min(1.0, fade + dt * 1000 / fadeMs); v *= fade; }
    if (os) sm = v;
    return v;
  }
};
} // namespace whisker
