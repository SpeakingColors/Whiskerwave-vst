// Measures aliasing of a patch: renders one held note at 48 kHz (os=1) or inside the engine at 96 kHz and
// filters back down to 48 kHz (os=2, what a High quality mode would do), then reports how much energy sits
// between the harmonics of the note (aliases and noise) against the harmonics, in dB.
// Build: g++ -O2 -std=c++17 tests/alias_measure.cpp -o /tmp/alias_measure
// Use:   /tmp/alias_measure data/ww_tables.bin "note=96;a.w1=1;a.w1a=.6" 2
#include "../src/Engine.h"
#include "../src/Tables.h"
#include "../src/ParamIdx.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <complex>
using namespace whisker;
static void fft(std::vector<std::complex<double>>& a) { const size_t n = a.size(); for (size_t i = 1, j = 0; i < n; i++) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
  for (size_t len = 2; len <= n; len <<= 1) { const double ang = -2 * kPi / (double)len; const std::complex<double> wl(std::cos(ang), std::sin(ang)); for (size_t i = 0; i < n; i += len) { std::complex<double> w(1); for (size_t j = 0; j < len / 2; j++) { auto u = a[i + j], v = a[i + j + len / 2] * w; a[i + j] = u + v; a[i + j + len / 2] = u - v; w *= wl; } } } }
int main(int argc, char** argv) {
  const char* bin = argv[1]; const std::string ov = argv[2]; const int os = argc > 3 && std::atoi(argv[3]) == 2 ? 2 : 1; const double base = 48000, R = base * os;
  std::ifstream f(bin, std::ios::binary); std::vector<char> raw((std::istreambuf_iterator<char>(f)), {}); if (raw.empty()) { std::puts("no tables"); return 1; }
  TableCache cache; cache.setSource(raw.data(), raw.size());
  Engine e(R); e.setParam(pidx("master"), 3); e.setParam(pidx("lim"), 0);
  for (const char* k : {"a.anl", "b.anl", "c.anl", "a.rnd", "b.rnd", "c.rnd"}) e.setParam(pidx(k), 0);
  int note = 96; std::stringstream ss(ov); std::string it;
  while (std::getline(ss, it, ';')) { if (it.empty()) continue; const auto eq = it.find('='); const std::string k = it.substr(0, eq); const double v = std::atof(it.c_str() + eq + 1);
    if (k == "note") { note = (int)v; continue; } const int p = pidx(k); if (p < 0) { std::printf("unknown param %s\n", k.c_str()); return 1; } e.setParam(p, v); }
  const Table* t0 = cache.get(0); for (int o = 0; o < 6; o++) e.S.tab[o] = t0;
  e.noteOn(note, .8);
  const int N = (int)(R * 2.0); std::vector<float> L((size_t)N), Rr((size_t)N); for (int b = 0; b + 512 <= N; b += 512) e.process(&L[(size_t)b], &Rr[(size_t)b], 512);
  std::vector<double> y; // at 48 kHz
  if (os == 1) y.assign(L.begin(), L.end());
  else { HalfbandDown dc; const int n2 = N / 2; std::vector<float> oL((size_t)n2), oR((size_t)n2); dc.process(L.data(), Rr.data(), oL.data(), oR.data(), n2); y.assign(oL.begin(), oL.end()); } // the plugin's own High path
  const size_t W = 65536, st = 24000; if (y.size() < st + W) { std::puts("too short"); return 1; }
  std::vector<std::complex<double>> X(W); for (size_t i = 0; i < W; i++) { const double w = .35875 - .48829 * std::cos(2 * kPi * i / (W - 1)) + .14128 * std::cos(4 * kPi * i / (W - 1)) - .01168 * std::cos(6 * kPi * i / (W - 1)); X[i] = y[st + i] * w; }
  fft(X); const double bw = base / W; double f0 = 440 * std::pow(2.0, (note - 69) / 12.0);
  { const size_t a = (size_t)(f0 * .97 / bw), b = (size_t)(f0 * 1.03 / bw); size_t pk = a; for (size_t k = a; k <= b; k++) if (std::norm(X[k]) > std::norm(X[pk])) pk = k; // the real fundamental (fine tune, drift)
    const double l = std::log(std::norm(X[pk - 1]) + 1e-300), c = std::log(std::norm(X[pk]) + 1e-300), r = std::log(std::norm(X[pk + 1]) + 1e-300); f0 = (pk + .5 * (l - r) / (l - 2 * c + r)) * bw; } double hE = 0, aE = 0, aLow = 0;
  for (size_t k = (size_t)(20 / bw); k < (size_t)(20000 / bw); k++) { const double fr = k * bw, m = std::norm(X[k]), hn = std::round(fr / f0); const bool harm = hn >= 1 && std::abs(fr - hn * f0) < 6 * bw; if (harm) hE += m; else { aE += m; if (fr < 5000) aLow += m; } }
  { size_t pk = 1; for (size_t k = 1; k < W / 2; k++) if (std::norm(X[k]) > std::norm(X[pk])) pk = k; if (std::getenv("PEAK")) std::printf("peak %.2f Hz (note %.2f Hz) ", pk * bw, f0); }
  std::printf("between harmonics %.1f dB (below 5 kHz %.1f dB)\n", 10 * std::log10(aE / hE + 1e-30), 10 * std::log10(aLow / hE + 1e-30));
}
