// Benchmark: renders factory presets (flat files from tools/preset_parity_js.js) with held chords and reports how much of one core they use.
// Usage: bench data/ww_tables.bin <flat preset> [notes=8] [sr=44100]
#include "../src/FxFactory.h"
#include <chrono>
#include <xmmintrin.h>
#include <pmmintrin.h>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
using namespace whisker;
int main(int argc, char** argv) {
  if (argc < 3) return 1; if (!std::getenv("WW_DENORMALS")) { _MM_SET_FLUSH_ZERO_MODE(_MM_FLUSH_ZERO_ON); _MM_SET_DENORMALS_ZERO_MODE(_MM_DENORMALS_ZERO_ON); } // the plugin runs with denormals off (ScopedNoDenormals)
  const int nNotes = argc > 3 ? std::atoi(argv[3]) : 8; const double sr = argc > 4 ? std::atof(argv[4]) : 44100.0;
  std::ifstream f(argv[1], std::ios::binary); std::vector<char> raw((std::istreambuf_iterator<char>(f)), {}); TableCache cache; cache.setSource(raw.data(), raw.size());
  auto eng = std::make_unique<Engine>(sr); Engine& e = *eng; e.setSampleRate(sr); FxHost host(e); host.setSampleRate(sr);
  std::map<std::string, std::shared_ptr<FxNode>> nodes; std::vector<std::shared_ptr<FxNode>> top[kNChain]; std::vector<FxRouteDesc> routes; int tabs[6] = {}; e.S.nSlots = 0;
  static const char* SRC[kNumSrc] = {"e1", "e2", "e3", "e4", "e5", "e6", "e7", "e8", "e9", "e10", "e11", "e12", "e13", "e14", "e15", "e16", "l1", "l2", "l3", "l4", "m1", "m2", "m3", "m4", "m5", "m6", "m7", "m8", "vel", "key", "wheel", "bend", "at", "rnd", "out", "y1", "y2", "y3", "y4", "y5", "y6", "y7", "y8", "y9", "y10", "y11", "y12", "y13", "y14", "y15", "y16", "q1", "q2", "q3", "q4", "r1", "r2", "ap", "av", "in"}; // every source, in the order of enum Src
  static const char* BUS[kNChain] = {"t0", "t1", "t2", "t3", "t4", "t5", "t6", "t7", "x1", "x2", "mst"};
  std::ifstream in(argv[2]); std::string line;
  while (std::getline(in, line)) { std::istringstream ss(line); std::string tag; ss >> tag;
    if (tag == "P") { std::string k; double v; ss >> k >> v; e.setParam(pidx(k), v); }
    else if (tag == "T") { int o, t; ss >> o >> t; tabs[o] = t; }
    else if (tag == "S") { std::string s, d; double a; int u; ss >> s >> d >> a >> u; int si = -1; for (int i = 0; i < kNumSrc; i++) if (s == SRC[i]) si = i;
      if (d.rfind("fx:", 0) == 0) { const auto rest = d.substr(3); const auto c = rest.find(':'); routes.push_back({si, rest.substr(0, c), rest.substr(c + 1), (float)a, u != 0}); } else { Slot q; q.src = si; q.dst = pidx(d); q.amt = a; q.uni = u != 0; e.S.slots[e.S.nSlots++] = q; } }
    else if (tag == "N") { std::string where, type, id, ps; int on, nb; ss >> where >> type >> id >> on >> nb; std::getline(ss, ps); if (!ps.empty() && ps[0] == ' ') ps = ps.substr(1);
      const int t = fxTypeByName(type); auto n = std::make_shared<FxNode>(*host.newNode(t, id.c_str())); n->st->on = on != 0; n->st->nb = nb; const FxSpec& sp = kFx[t];
      std::istringstream pp(ps); std::string kv; while (std::getline(pp, kv, ',')) { const auto q = kv.find('='); if (q == std::string::npos) continue; const std::string k = kv.substr(0, q); for (int i = 0; i < sp.np; i++) if (k == sp.ps[i].key) n->st->p[i] = (float)std::atof(kv.c_str() + q + 1); }
      nodes[id] = n; int b = -1; for (int i = 0; i < kNChain; i++) if (where == BUS[i]) b = i; if (b >= 0) top[b].push_back(n); else { const auto c = where.find(':'); nodes[where.substr(0, c)]->bands[std::atoi(where.c_str() + c + 1)].push_back(n); } } }
  const Idx& I = idx(); e.setParam(I.poly, 32); e.setParam(I.vmode, 0); e.setParam(I.arpOn, 0);
  for (int o = 0; o < 6; o++) e.S.tab[o] = cache.get(tabs[o], e.pv(I.osc[o].sw), e.pv(I.osc[o].sk));
  std::vector<NodeP> ch[kNChain]; for (int b = 0; b < kNChain; b++) for (auto& n : top[b]) ch[b].push_back(n); host.publish(ch, routes);
  const int B = 512; const double secs = 4; const int N = (int)(secs * sr / B) * B; std::vector<float> L(B), R(B);
  for (int k = 0; k < nNotes; k++) e.noteOn(36 + k * 5, .8);
  const auto t0 = std::chrono::steady_clock::now(); double worst = 0;
  for (int b = 0; b < N / B; b++) { const auto a = std::chrono::steady_clock::now(); e.process(L.data(), R.data(), B); const double d = std::chrono::duration<double>(std::chrono::steady_clock::now() - a).count(); worst = std::max(worst, d / (B / sr)); }
  const double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
  int vo = 0; for (auto& v : e.vs()) if (v->active) vo++;
  std::printf("%5.1f%% avg %5.1f%% worst block, %d voices\n", 100 * el / (N / sr), 100 * worst, vo);
}
