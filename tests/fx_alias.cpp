// Alias check for the drive effects: a 2793 Hz sine goes in, everything that is not on a harmonic of it counts as aliasing.
// Usage: fx_alias <type> "key=value;..."   prints the alias level relative to the whole output in dB (lower is cleaner).
#include "../src/FxFactory.h"
#include <cstdio>
#include <cstdlib>
using namespace whisker;
int main(int argc, char** argv) {
  if (argc < 2) return 1; const double sr = 44100, f0 = 2793.0;
  auto eng = std::make_unique<Engine>(sr); FxHost host(*eng); host.env.sr = sr; const int type = fxTypeByName(argv[1]); if (type < 0) return 2;
  NodeP node = host.newNode(type); const FxSpec& sp = kFx[type]; std::string s = argc > 2 ? argv[2] : ""; size_t pos = 0;
  while (pos < s.size()) { size_t e = s.find(';', pos); if (e == std::string::npos) e = s.size(); const std::string kv = s.substr(pos, e - pos); pos = e + 1; const size_t q = kv.find('='); if (q == std::string::npos) continue; for (int i = 0; i < sp.np; i++) if (kv.substr(0, q) == sp.ps[i].key) node->st->p[i] = (float)std::atof(kv.c_str() + q + 1); }
  if (sp.mixIdx >= 0) node->st->p[sp.mixIdx] = 1.f;
  const int N = 32768, pre = 22016; std::vector<NodeP> list{node}; std::vector<double> re(N), im(N, 0.0); float L[kBlock], R[kBlock];
  for (int t = 0; t < pre + N; t += kBlock) { for (int i = 0; i < kBlock; i++) L[i] = R[i] = (float)(.5 * std::sin(kTau * f0 * (t + i) / sr)); host.runList(list, L, R, kBlock, 0); for (int i = 0; i < kBlock; i++) if (t + i >= pre) { const int k = t + i - pre; re[k] = L[i] * (.5 - .5 * std::cos(kTau * k / N)); } }
  fftInPlace(re, im, false); double tot = 0, al = 0;
  for (int k = 8; k < N / 2; k++) { const double f = k * sr / N, m = re[k] * re[k] + im[k] * im[k]; tot += m; const double h = f / f0, d = std::fabs(h - std::round(h)) * f0; if (d > 12) al += m; }
  std::printf("%-8s %-44s alias %6.1f dB\n", argv[1], s.c_str(), 10 * std::log10(al / tot + 1e-14));
}
