// Voice: full port of the mockup voice (dsp2.js): 6 oscillators (wavetable, sample, granular), sub, noise, 16 modulator
// slots, 4 LFOs, per-source envelopes and filters, analog drift, modulation matrix. Audio thread only.
#pragma once
#include "Tables.h"
#include "Mod.h"
#include "Filters.h"
#include "ParamIdx.h"
#include "Clicks.h"
#include "Alg.h"
#include "VaAlgo.h"
#include "Speech.h"
namespace whisker {
inline double fromNorm(int k, double n) {
  const ParamSpec& p = kParams[k]; n = clampd(n, 0, 1);
  if (p.kind == PK::Exp) return p.mn * std::pow((double)p.mx / p.mn, n);
  const double v = p.mn + n * (p.mx - p.mn);
  return (p.kind == PK::Int || p.kind == PK::List) ? std::floor(v + 0.5) : v;
}
inline double toNorm(int k, double v) {
  const ParamSpec& p = kParams[k];
  if (p.kind == PK::Exp) return std::log(std::max(v, (double)p.mn) / p.mn) / std::log((double)p.mx / p.mn);
  const double d = (double)p.mx - p.mn; return (v - p.mn) / (d == 0 ? 1 : d);
}
// sources: e1..e16, l1..l4, m1..m8, vel, key, wheel, bend, at, rnd
enum Src { S_E1 = 0, S_L1 = 16, S_M1 = 20, S_VEL = 28, S_KEY, S_WHEEL, S_BEND, S_AT, S_RND, S_OUT, S_Y1, S_Q1 = S_Y1 + 16, S_R1 = S_Q1 + 4, S_AP = S_R1 + 2, S_AV, S_IN, kNumSrc = S_IN + 1 }; /* S_IN: Input follower */ /* S_AP, S_AV: Arp step and Arp accent (arp to matrix) */ // S_Q1..: step sequencer lanes 1 to 4; S_R1..: piano roll lanes A and B // S_Y1..: the Y output of modulators in Path mode // S_OUT: Audio Out, the synth's own output level
// mixer: kNTk channels t0..t7 (A, B, C, Sub, D, E, F, Noise); FX chains 0..7 = channels, 8 = FX 1, 9 = FX 2, 10 = master
constexpr int kNTk = 8, kNChain = 11;
struct Slot { int src = 0, dst = -1; double amt = 0; int uni = 0, curve = 0; double sm = 0; int via = -1; }; // via: a second source that scales the amount (-1 none) // uni: 0 both ways, 1 up only, 2 down only
// one matrix route, same maths as mshape() in the mockup: direction, curve (0 linear, 1 exponential, 2 logarithmic, 3 S-curve), smoothing in ms with state y
inline double mcurveV(int c, double x) { return c == 1 ? x * x : c == 2 ? 1 - (1 - x) * (1 - x) : c == 3 ? x * x * (3 - 2 * x) : x; }
inline double mshapeV(int u, int c, double sm, double v, double& y, bool& init, double dt)
{
  if (u) v = (v + 1) * .5; if (c) { const double a = std::min(1.0, std::fabs(v)); v = (v < 0 ? -1.0 : v > 0 ? 1.0 : 0.0) * mcurveV(c, a); } if (u == 2) v = -v;
  if (sm > 0) { if (!init) { y = v; init = true; } y += (v - y) * (1 - std::exp(-dt * 1000 / sm)); return y; } y = v; init = true; return v;
}
struct SZone { std::vector<float> d, sd; double sr = 44100, tune = 0, ls = 0, le = 0, g = 1; int root = 60, lo = 0, hi = 127, vlo = 0, vhi = 127; bool nl = false; }; // nl: a SoundFont or SFZ zone set not to loop; g: its gain
struct Sample { std::vector<SZone> z; std::string name; }; // one or more key zones (a multi-sample instrument or one dropped file)
struct SmpRegion { double st, en, ls, le; bool lp; };
inline SmpRegion smpRegion(const SZone& Z, double sst, double sen, double sls, double sle) { // the playing part (Start to End) and its loop part; a zone with its own loop points uses them while Loop start and Loop end sit at 0 and 1
  const double bl = (double)Z.d.size(), st = clampd(sst, 0, 1) * (bl - 1), en = std::max(st + 16, clampd(sen, 0, 1) * (bl - 1)); double ls, le;
  if (Z.le > Z.ls + 16 && sls <= 0 && sle >= 1) { ls = std::max(st, Z.ls); le = std::min(en, Z.le); } else { ls = st + clampd(sls, 0, 1) * (en - st); le = st + clampd(sle, 0, 1) * (en - st); }
  return {st, std::min(bl - 1, en), ls, le, !Z.nl && le - ls >= 16}; }
inline double smpRead(const std::vector<float>& d, double p) { const int n = (int)d.size(); if (n == 0 || !(p >= 0)) return n ? d[0] : 0; if (p >= n - 1) return d[(size_t)(n - 1)]; const int i0 = (int)p; const double fq = p - i0; return d[(size_t)i0] * (1 - fq) + d[(size_t)(i0 + 1)] * fq; } // never reads past the buffer (a voice can hold a position from a longer sound)
// pitch of a sound (YIN, 40 ms after the attack); same steps as smpDetect in the mockup. Returns a MIDI note with cents, or -1
inline double smpDetect(const float* d, int n, double sr)
{
    double pk = 0; for (int i = 0; i < n; ++i) pk = std::max(pk, (double) std::abs(d[i])); if (pk < 1e-4) return -1;
    int on = 0; while (on < n && std::abs(d[on]) < pk * .1) ++on;
    const int W = (int) std::lround(sr * .04), maxL = (int) std::lround(sr / 40), minL = std::max(2, (int) std::lround(sr / 2000)); int s = on + (int) std::lround(sr * .03);
    if (s + W + maxL > n) s = std::max(0, n - W - maxL); if (s + W + maxL > n) return -1;
    std::vector<double> cm((size_t) maxL + 1, 1.0); double cum = 0;
    for (int t = 1; t <= maxL; ++t) { double df = 0; for (int j = 0; j < W; ++j) { const double x = (double) d[s + j] - d[s + j + t]; df += x * x; } cum += df; cm[(size_t) t] = cum > 0 ? df * t / cum : 1; }
    int T = -1; for (int t = minL; t <= maxL; ++t) if (cm[(size_t) t] < .15) { while (t + 1 <= maxL && cm[(size_t) t + 1] < cm[(size_t) t]) ++t; T = t; break; }
    if (T < 0) { int b = minL; for (int t = minL; t <= maxL; ++t) if (cm[(size_t) t] < cm[(size_t) b]) b = t; if (cm[(size_t) b] > .4) return -1; T = b; }
    double tt = T; if (T > minL && T < maxL) { const double a = cm[(size_t) T - 1], b = cm[(size_t) T], c = cm[(size_t) T + 1], den = a - 2 * b + c; if (std::abs(den) > 1e-12) tt = T + .5 * (a - c) / den; }
    return 69 + 12 * std::log2(sr / tt / 440);
}
// audio to wavetable: finds the pitch, then takes 32 single cycles spread from the attack to the end of the sound (each starts on a rising zero crossing),
// stretches each to 2048 points, makes it loop cleanly, removes DC and normalizes it. Same steps as audioToTable in the mockup. Empty when no pitch is found
inline std::vector<std::vector<double>> wlFromAudio(const float* d, int n, double sr)
{
    std::vector<std::vector<double>> fr; const double p = smpDetect(d, n, sr); if (p < 0) return fr; const double P = sr / (440 * std::pow(2.0, (p - 69) / 12)); const int cP = (int) std::ceil(P);
    double pk = 0; for (int i = 0; i < n; ++i) pk = std::max(pk, (double) std::abs(d[i])); int on = 0; while (on < n && std::abs(d[on]) < pk * .1) ++on; int end = n - 1; while (end > on && std::abs(d[end]) < pk * .01) --end; end = end - cP - 2;
    if (on + 2 * cP + 4 > n) return fr; if (end < on) end = on;
    auto rd = [&](double q) { const int i = (int) std::floor(q); const double t = q - i; return d[i] * (1 - t) + d[std::min(n - 1, i + 1)] * t; };
    for (int f = 0; f < 32; ++f)
    {
        const int c = (int) std::floor(on + (double) (end - on) * f / 31); int s = c; const int lim = std::min(n - cP - 2, c + cP); while (s < lim && !(d[s] <= 0 && d[s + 1] > 0)) ++s; if (s >= lim) s = c;
        const double dd = (double) d[s + 1] - d[s], s0 = s + (dd != 0 && d[s] <= 0 && d[s + 1] > 0 ? -d[s] / dd : 0), a0 = rd(s0), a1 = rd(s0 + P); std::vector<double> y(2048);
        for (int i = 0; i < 2048; ++i) y[(size_t) i] = rd(s0 + P * i / 2048) - (a1 - a0) * i / 2048; double m = 0; for (double v : y) m += v; m /= 2048; double mx = 0; for (auto& v : y) { v -= m; mx = std::max(mx, std::abs(v)); } if (mx > 1e-9) for (auto& v : y) v /= mx;
        fr.push_back(std::move(y));
    }
    return fr;
}
inline int smpZone(const Sample* b, int note, double vel) { // the zone whose key and velocity ranges hold the note, else the nearest root
  if (!b || b->z.size() < 2) return 0; const int v = (int)std::lround(vel * 127); int best = 0; double bd = 1e9;
  for (int i = 0; i < (int)b->z.size(); i++) { const SZone& z = b->z[(size_t)i]; if (note >= z.lo && note <= z.hi && v >= z.vlo && v <= z.vhi) return i;
    const double dd = std::abs(note - z.root) * 4 + (v < z.vlo ? z.vlo - v : v > z.vhi ? v - z.vhi : 0) / 32.0; if (dd < bd) { bd = dd; best = i; } }
  return best; }
struct Track { float l[kBlock] = {}, r[kBlock] = {}; };
inline const double kSyncDiv[13] = {0, 4, 2, 1, .5, .25, .125, 2.0 / 3, 1.0 / 3, 1.0 / 6, 1.5, .75, .375};
inline const double kESyncB[9] = {0, .25, .5, 1, 2, 4, 8, 16, 32}; // beats per drawn-shape length (esync list)
struct Shared {
  const SpProg* sp[6] = {}; int spCnt[6] = {}; double spIdle = 0; // Speech: the words of each oscillator, which word is next, time with no key held
  double sr = 44100; double fph[96] = {}; bool fphSet = false; // Free phase: where each oscillator was, the next note carries on from there
  double pv[kNumParams] = {}, bn[kNumParams] = {};
  Slot slots[64]; int nSlots = 0;
  float custom[20][256] = {}; int customN[20] = {}; float draw[16][512] = {}; int drawN[16] = {};
  double clk = 0; // engine clock in samples (texture noises)
  const Table* cls[3] = {}; // Classic: Spectral Waves 1, 2 and the saw
  const Table* tab[6] = {}; const Sample* smp[6] = {}; const ClickBank* clicks = nullptr;
  double wheel = 0, bend = 0, at = 0, gl[4] = {0, 0, 0, 0}, outLev = 0, qv[4] = {0, 0, 0, 0}, rv[2] = {0, 0}, ap = 0, av = 0, inf = 0; const float* inM = nullptr; /* the audio input of this block (mono, with In gain) and its follower */
  Track tk[kNTk]; int serial = 0; bool hasGlide = false; double glideFrom = 0;
  Shared() {
    for (int k = 0; k < kNumParams; k++) { pv[k] = kParams[k].def; bn[k] = toNorm(k, pv[k]); }
    for (int j = 0; j < 20; j++) { customN[j] = 32; for (int i = 0; i < 32; i++) custom[j][i] = (float)std::sin(i / 32.0 * kTau); }
    for (int j = 0; j < 16; j++) { drawN[j] = 32; for (int i = 0; i < 32; i++) draw[j][i] = (float)(j == 2 ? std::exp(-i / 8.0) : j == 3 ? i / 31.0 : std::exp(-i / 8.0)); }
  }
  void setParam(int k, double v) { pv[k] = v; bn[k] = toNorm(k, v); }
};

constexpr double kSqrt2 = 1.41421356237309504880;
inline const double JPOFF[6] = {-0.11002313, -0.06288439, -0.01952356, 0.01991221, 0.06216538, 0.10745242};
inline const double JPC[12] = {10028.7312891634, -50818.8652045924, 111363.4808729368, -138150.6761080548, 106649.6679158292, -53046.9642751875, 17019.9518580080, -3425.0836591318, 404.2703938388, -24.1878824391, 0.6717417634, 0.0030115596};
inline double jpCurve(double x) { double y = 0; for (double c : JPC) y = y * x + c; return std::max(0.0, y); }
inline double jpCen(double m) { return -0.55366 * m + 0.99785; }
inline double jpSide(double m) { return -0.73764 * m * m + 1.2841 * m + 0.044372; }
inline double pblep(double t, double dt) { if (t < dt) { t /= dt; return t + t - t * t - 1; } if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; } return 0; }
inline double subWave(int w, double p, double dt, double pw) {
  dt = std::min(.45, std::max(1e-6, dt));
  switch (w) {
    case 0: return std::sin(kTau * p);
    case 1: return p < .5 ? 4 * p - 1 : 3 - 4 * p;
    case 2: case 4: return ((p < pw ? 1 : -1) + pblep(p, dt) - pblep(std::fmod(p - pw + 1, 1.0), dt)) * .7;
    case 3: return ((2 * p - 1) - pblep(p, dt)) * .7;
    case 5: { const double s = std::sin(kTau * p); return (s > 0 ? s : 0) * 1.6 - .5; }
    case 6: return std::tanh(std::sin(kTau * p) * 3) * .9;
    case 7: return (std::sin(kTau * p) + .5 * std::sin(kTau * 2 * p) + .25 * std::sin(kTau * 3 * p)) * .62;
    default: return p < .5 ? 1 - 16 * (p - .25) * (p - .25) : -(1 - 16 * (p - .75) * (p - .75));
  }
}
inline const std::array<double, 31>& fir4() {
  static const std::array<double, 31> k = [] {
    std::array<double, 31> a{}; double sm = 0;
    for (int j = 0; j < 31; j++) { const double x = j - 15; const double w = .42 - .5 * std::cos(2 * kPi * j / 30) + .08 * std::cos(4 * kPi * j / 30); a[j] = (x == 0 ? .25 : std::sin(kPi * x * .25) / (kPi * x)) * w; sm += a[j]; }
    for (auto& v : a) v /= sm; return a; }();
  return k;
}
struct NzState { double a = 0, b = 0, c = 0, pw = 0, pd = 0, sh = 0, cnt = 0, gp = 0, lp1 = 0, lp2 = 0, hp1 = 0, hp2 = 0, v1 = 0, v2 = 0, lg = .4, en = 0, sg = 1, th = 0, bf = 0, bp = 0, be = 0; int lf = 1; };
struct Grain { double pos, age, len, pan, rate; };
/* AM and ring mod multipliers, with the average level kept the same as the amount goes up */
inline double amK(double a, double m) { const double u = 1 - .5 * a; return (1 - a + a * (m * .5 + .5)) / std::sqrt(u * u + .075 * a * a); }
inline double rmK(double a, double m) { const double u = 1 - a; return (u + a * m) / std::sqrt(u * u + .3 * a * a); }
struct OscCache {
  bool init = false; double pos = 0, posP = 0, w1a = 0, w1aP = 0, w2a = 0, w2aP = 0, ma = 0, maP = 0, fb = 0, fbP = 0, lvl = 0, lvlP = 0;
  int vin = 0; double ckl = 0, ckk = 1, ckhk = 0; int w1 = 0, w2 = 0, mm = 0, ms = 0, eng = 0, loop = 0, skt = 1, sch = 1; bool wpm = false; bool os = false, jp = false; int mip = 0; double fmax = 0, jg = 0, gp = 0, gs = 0, gd = 0, gj = 0, root = 60, pr = 1, sst = 0, sen = 1, sls = 0, sle = 1, sxf = 0;
  double pi = 0, a1i = 0, a2i = 0, mai = 0, fbi = 0, lvi = 0; int alg = 0; double ash = .5, amd = .3;
  double hsy = 0, hsb = 0, csh = .5, cshP = .5, cpw = .5, cpwP = .5; int cwv = 0; int gns = 1; double gip = 0, gmul1 = 2, grt0 = 1, grt1 = 1; int gm0 = 0, gm1 = 0; // Classic; Grain and Formant Table
};
struct SubNzCache { double sl, nl, sf, sf2, sf3, th, spn, sph, spw, sfm, sdr, npn, nw, lpc, hpc, ntn, ng, tc, nd, nrp, g1 = .7, sw = .7, rp = .5; };

// BPM time mode: snap a time in ms to the nearest 1/64 note (zero stays zero); same as bsnap() in the mockup
inline double bsnap(double ms, double bpm) { if (!(ms > 0)) return ms; const double q = 60000.0 / std::max(20.0, bpm > 0 ? bpm : 120.0) / 16; return std::max(q, std::round(ms / q) * q); }
// Komplex modulator: two step curves from pattern numbers, blended, with entropy per cycle (same as komplex() in the mockup)
inline double khash(double a, double b, double c) { const double x = std::sin(a * 12.9898 + b * 78.233 + c * 37.719) * 43758.5453; return x - std::floor(x); }
inline double kcurveV(double t, int n, double seed, int cv, double en) {
  const double st = t * n; const double i = std::floor(st), f = st - i, cy = std::floor(i / n); const double j = std::fmod(std::fmod(i, n) + n, n), j2 = std::fmod(j + 1, n), cy2 = j2 == 0 ? cy + 1 : cy;
  auto val = [&](double jj, double cc) { const double b = khash(seed, jj, 0); return en > 0 ? std::min(1.0, std::max(0.0, b + (khash(seed, jj, cc + 1) - .5) * en)) : b; };
  const double a = val(j, cy), b = val(j2, cy2);
  switch (cv) { case 1: return a + (b - a) * f; case 2: { const double u = f * f * (3 - 2 * f); return a + (b - a) * u; } case 3: return a * f; case 4: { const double u = f * f; return a + (b - a) * u; } default: return a; }
}
inline double komplexV(double ph, int na, int nb, int sa, int sb, int cv, double bl, double en) { na = std::max(2, na); nb = std::max(2, nb); const double A = kcurveV(ph, na, sa, cv, en), B = kcurveV(ph * nb / na, nb, sb + 100, cv, en); return A * (1 - bl) + B * bl; }
// wave envelope (Travel Env Once / Env Loop): six points spread over one trip q; the loop adds a segment from point 6 back to point 1 (wenv in the mockup)
inline double wenv(const double* pv, const OscIdx& x, double q, bool loop)
{
    double xx; if (loop) xx = (q - std::floor(q)) * 6; else { xx = std::min(1.0, q) * 5; if (xx >= 5) return pv[x.we[5]]; }
    const int i = (int) xx; const double f = xx - i; const double a = pv[x.we[i]], b = pv[x.we[(i + 1) % 6]]; return a + (b - a) * f;
}
// Path modulator: where the point is (x, y in 0..1) at phase q (pathXY in the mockup)
inline void pathXY(int sh, double q, double px, double py, double& x, double& y)
{
    const double f = q - std::floor(q); x = .5; y = .5;
    switch (sh)
    {
        case 0: x = .5 + .5 * std::cos(kTau * f); y = .5 + .5 * std::sin(kTau * f); break;
        case 1: x = .5 + .5 * std::sin(kTau * f); y = .5 + .5 * std::sin(2 * kTau * f); break;
        case 2: x = .5 + .5 * std::sin(3 * kTau * f); y = .5 + .5 * std::sin(2 * kTau * f + kPi / 4); break;
        case 3: case 4: { static const double SQ[4][2] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } }, TR[3][2] = { { .5, 1 }, { 1, 0 }, { 0, 0 } }; const int n = sh == 3 ? 4 : 3; const double (*C)[2] = sh == 3 ? SQ : TR; const double t = f * n; const int i = (int) std::floor(t); const double u = t - i;
            const double* a = C[i % n]; const double* b = C[(i + 1) % n]; x = a[0] + (b[0] - a[0]) * u; y = a[1] + (b[1] - a[1]) * u; break; }
        case 5: { const double t = f * 10; const int i = (int) std::floor(t); const double u = t - i; auto V = [](int j, double& vx, double& vy) { const double an = -kPi / 2 + (j % 10) * kPi / 5, r = (j % 2) ? .38 : 1; vx = .5 + .5 * r * std::cos(an); vy = .5 - .5 * r * std::sin(an); };
            double ax, ay, bx, by; V(i, ax, ay); V(i + 1, bx, by); x = ax + (bx - ax) * u; y = ay + (by - ay) * u; break; }
        case 6: { const double v = q / 4 - std::floor(q / 4), r = .5 * (1 - std::abs(2 * v - 1)); x = .5 + r * std::cos(kTau * f); y = .5 + r * std::sin(kTau * f); break; }
        case 7: x = px; y = py; break;
        default: break;
    }
}
class Voice {
public:
  Shared& E; int vindex;
  double s1[8] = {}, s2[8] = {}, ks;
  bool active = false, gate = false, pfresh = true; int note = 60; double noteCur = 60, vel = 1; int age = 0, serial = 0;
  Env env[16]; Lfo elfo[16], lfo[4]; Env sen[8]; double senV[8] = {}, senP[8] = {};
  double sv[kNumSrc] = {};
  double ph[6][16] = {}, inc[6][16] = {}, gl[6][16] = {}, gr[6][16] = {}, spos[6][16] = {}, sdir[6][16] = {}; int sz[6] = {}; int nU[6] = {1, 1, 1, 1, 1, 1}; bool need[6] = {}, sil[6] = {};
  AlgState alg[6]; VaState va[6]; SpVoice sp[6]; double ckp[6] = {-1, -1, -1, -1, -1, -1}, ckr[6] = {1, 1, 1, 1, 1, 1}, ckz[6] = {}, ckh[6] = {}, trp[6] = {}, kph[16] = {}; const std::vector<float>* ckb[6] = {};
  double wxp[6][16][2] = {}; unsigned char whas[6][16][2] = {}; double lfa[6] = {}, pke = 0, pchA = 0, pkd = 1; // Lin FM phase offset per oscillator
  double satS[64] = {}, fbv = 0, fsdv = .5; // saturation stage memory, balance and drive (set in control())
  double hss[6][16] = {}, hsy1[6][16] = {}; // HyperSaw: sub saw phase and the one-sample delay used by the sync smoothing
  double gst[6][8] = {}; unsigned char gnew[6] = {}; // Grain and Formant Table: per stream master phase, two grain ages, which slot is newest
  double last[8] = {}, mpv[6] = {}, fbs[6] = {}, oh[6][512] = {}, olp[6][16] = {}; int ow[6][16] = {};
  double diveT[6] = {};
  Grain grains[6][24]; int ngr[6] = {}; double gacc[6] = {};
  double subph = 0, subph2 = .31, subph3 = .67, punch = 0, rnd = 0;
  NzState nzS[2];
  VFilt flt[8][3];
  double ev = 0, evP = 0, envV[16] = {}, envP[16] = {};
  double kf = 1, kfd = 0; double fade = 1;
  OscCache pc[6]; SubNzCache pcs{};
  struct Analog { double p[48] = {}, c[2] = {}, e = 0, dr[6] = {}, dt[6] = {}; } an; bool hasAn = false;
  double jps[24] = {};
  double msm[64] = {}; bool msmInit[64] = {}; // smoothing state of each matrix route
  double acc[kNumParams]; bool accSet[kNumParams]; int accList[256]; int nAcc = 0;
  double tmp[2] = {};
  bool srcAct[8] = {}, srcIdle[8] = {true, true, true, true, true, true, true, true}; // a source that is switched off and whose filters have rung out is skipped

  Voice(Shared& e, int i) : E(e), vindex(i) { ks = 1 - std::exp(-1 / (e.sr * .00035)); std::memset(acc, 0, sizeof acc); std::memset(accSet, 0, sizeof accSet); }

  int cOct = 0; int64_t cClk = 0; double stkOff = 0, sc = 1, pgL = 1, pgR = 1, drA = 0, drR = 0, drP = 0, stkT = 0; // voice stack: pitch offset in semitones and left / right gain
  void start(int n, double v, bool retrig) {
    const Idx& I = idx_(); active = true; gate = true; note = n; vel = v; age = 0; if (retrig) pke = 1; serial = ++E.serial; if (retrig) std::fill(std::begin(msmInit), std::end(msmInit), false);
    if (retrig) {
      noteCur = (E.hasGlide && E.pv[I.glide] > 0) ? E.glideFrom : n;
      if (env[0].st == 0) { std::memset(s1, 0, sizeof s1); std::memset(s2, 0, sizeof s2); }
      for (auto& e : env) e.on(); for (auto& e : sen) e.on();
      for (int i = 0; i < 4; i++) lfo[i].start(E.pv[I.lfo[i].ph]);
      for (int i = 0; i < 16; i++) elfo[i].start(E.pv[I.env[i].lph]); for (int i = 0; i < 16; i++) kph[i] = E.pv[I.env[i].lph];
      for (int j = 0; j < 48; j++) an.p[j] = gRng.bi(); an.c[0] = gRng.bi(); an.c[1] = gRng.bi(); an.e = gRng.bi(); for (int j = 0; j < 6; j++) { an.dt[j] = gRng.bi(); an.dr[j] = an.dt[j]; } hasAn = true;
      rnd = gRng.bi(); punch = 1; if (E.pv[I.srs]) { subph = 0; subph2 = .31; subph3 = .67; }
      for (int o = 0; o < 6; o++) {
        const OscIdx& x = I.osc[o]; const double rn = E.pv[x.rnd], p0 = E.pv[x.ph];
        const bool fr = x.frn >= 0 && E.pv[x.frn] == 1 && E.fphSet; const Sample* sb = E.smp[o]; const int zi = smpZone(sb, n, v); sz[o] = zi; const double sp0 = sb && !sb->z.empty() ? clampd(E.pv[x.sst], 0, 1) * ((double)sb->z[(size_t)zi].d.size() - 1) : 0;
        for (int u = 0; u < 16; u++) { ph[o][u] = fr ? E.fph[o * 16 + u] : std::fmod(p0 + gRng.next() * rn, 1.0); spos[o][u] = sp0; sdir[o][u] = 1; }
        for (int u = 0; u < 16; u++) { hss[o][u] = 0; hsy1[o][u] = 0; }
        diveT[o] = 0; ngr[o] = 0; gnew[o] = 1;
        if ((int)E.pv[x.eng] == 3 && (int)E.pv[x.alg] == 7) { const SpProg* P = E.sp[o]; const int md = (int)E.pv[x.spm]; const SpSeg* seg = nullptr; // Speech: pick what this key says
          if (P) { if (md == 0) seg = &P->segA[0]; else { const auto& L = md == 1 ? P->segW : P->segS; if (! L.empty()) { if (E.pv[x.spr] == 1 && E.spIdle > 2 * E.sr) E.spCnt[o] = 0; seg = &L[(size_t)(E.spCnt[o] % (int)L.size())]; E.spCnt[o]++; } } }
          sp[o].start(P, seg, n, o); }
        { alg[o].init(n, o); if ((int)E.pv[x.eng] >= 9) va[o].start(n, o); trp[o] = 0; const int ck = (int)E.pv[x.ck]; ckz[o] = 0; ckh[o] = 0; if (ck > 0 && ck < kClickCount && E.clicks && E.pv[x.on] != 0 && sc > 0 && E.clicks->d[ck].size() > 2) { ckp[o] = 0; ckb[o] = &E.clicks->d[ck]; ckr[o] = clickKeyed(ck) ? std::pow(2.0, (n - 60) / 12.0) : 1; } else ckp[o] = -1; }
      }
    } else { for (auto& e : env) if (e.st == 5) e.on(); }
    fade = 0; pfresh = true; kf = 1; kfd = 0;
  }
  double sg(int q, double x) { double* a = s1; double* b = s2; a[q] += (x - a[q]) * ks; b[q] += (a[q] - b[q]) * ks; return b[q]; }
  void fadeKill(double ms) { if (!active) return; kfd = 1 / std::max(1.0, E.sr * (ms > 0 ? ms : 6) / 1000); if (!kf) kf = 1; }
  void release() { gate = false; for (auto& e : env) e.off(); for (auto& e : sen) e.off(); }
  void kill() {
    std::memset(jps, 0, sizeof jps); active = false; gate = false; kfd = 0; kf = 1;
    for (auto& e : env) { e.st = 0; e.v = 0; e.rf = 0; } for (auto& e : sen) { e.st = 0; e.v = 0; }
    for (auto& f : flt) { f[0].reset(); f[1].reset(); } std::memset(last, 0, sizeof last); std::memset(mpv, 0, sizeof mpv); std::memset(lfa, 0, sizeof lfa); std::memset(whas, 0, sizeof whas); for (auto& b : srcIdle) b = true;
  }
  double oscS(int o, const OscCache& c, double p, double msrc, int u = -1) { // u: the unison voice, for the anti-aliased folds (-1: a one-off read)
    double q = p;
    if (c.mm == 1) q += c.mai * msrc * .8; else if (c.mm == 4) q += lfa[o];
    if (c.fb > 0) q += c.fbi * fbs[o] * .5;
    q -= std::floor(q); const double q0 = q;
    if (wIsPh(c.w1)) q = wph(c.w1, c.a1i, q);
    if (wIsPh(c.w2)) q = wph(c.w2, c.a2i, q);
    double s = tableRead(o, q);
    if (wIsAmp(c.w1)) s = u >= 0 && wAdaa(c.w1) ? wampAdaa(c.w1, c.a1i, s, wxp[o][u][0], whas[o][u][0]) : wamp(c.w1, c.a1i, s, q);
    if (wIsAmp(c.w2)) s = u >= 0 && wAdaa(c.w2) ? wampAdaa(c.w2, c.a2i, s, wxp[o][u][1], whas[o][u][1]) : wamp(c.w2, c.a2i, s, q);
    if (c.w1 == 19 || c.w2 == 19) s *= wwin(c.w1, c.a1i, q0) * wwin(c.w2, c.a2i, q0);
    if (c.mm == 2) s *= amK(c.mai, msrc); else if (c.mm == 3) s *= rmK(c.mai, msrc);
    return s;
  }
  bool control(int n);
  void render(int n);
  double viaV(int src) const { return (src >= S_L1 && src < S_L1 + 4 && E.pv[idx().lfo[src - S_L1].mode] == 1) ? E.gl[src - S_L1] : sv[src]; } // a route's Via source: its current value scales the amount
  double tableRead(int o, double p) { const OscCache& c_ = pc[o]; if (c_.wpm) { double p2 = p + c_.cpw; p2 -= std::floor(p2); return (tableRead1(o, p) - tableRead1(o, p2)) * .6; } return tableRead1(o, p); } /* Wavetable PWM: the wave minus a copy moved by Pulse width */
  double tableRead1(int o, double p) {
    const OscCache& c = pc[o]; const Table* T = E.tab[o]; if (!T) return 0;
    const int vn = c.vin; const int m = (vn == 4 || vn == 6) ? 0 : c.mip; // PPG and Raw read the full table: no band limiting, it aliases like the old machines
    const double fi = c.pi * (kTableFrames - 1); const int f0 = std::min(kTableFrames - 1, (int)fi), f1 = std::min(kTableFrames - 1, f0 + 1); const double ff = fi - f0;
    const double ix = p * 2048; int i0 = (int)ix; double fq = ix - i0;
    if (vn == 3) { i0 = (i0 >> 4) << 4; fq = 0; } // Lo-fi: coarse 128 point wave
    else if (vn == 7) { i0 = (i0 >> 5) << 5; fq = 0; } // Lo-fi 64: coarser still
    else if (vn == 4 || vn == 5) fq = 0; // PPG and 12-bit: no smoothing between samples
    const float* A = T->frame(m, f0); const float* B = T->frame(m, f1);
    const double a = A[i0] + (A[i0 + 1] - A[i0]) * fq, b = B[i0] + (B[i0 + 1] - B[i0]) * fq; double y = (vn && vn != 5 && vn != 6) ? a : a + (b - a) * ff; // Vintage modes step from frame to frame (12-bit and Raw keep the smooth morph)
    if (vn == 1 || vn == 3 || vn == 4 || vn == 7) y = std::round(y * 127) / 127; else if (vn == 5) y = std::round(y * 2047) / 2047; return y;
  }
  double nzGen(NzState& S, int nt, const SubNzCache& c, double sr) { return nzGenR(S, nt, c, sr, gRng); }
  static double nzGenR(NzState& S, int nt, const SubNzCache& c, double sr, Rng& R) { // R: the audio uses gRng, the noise display its own
    const double w = R.bi(); double x = 0;
    switch (nt) {
      case 0: x = w; break;
      case 1: S.a = .97 * S.a + .03 * w; S.b = .9 * S.b + .1 * S.a; x = (S.a + S.b) * 3; break;
      case 2: S.c = (S.c + .02 * w) / 1.02; x = S.c * 14; break;
      case 3: x = R.next() < .002 + .04 * c.nd ? w * 2 : 0; break;
      case 4: x = (w - S.pw) * .7; S.pw = w; break;
      case 5: { const double d = w - S.pw; x = (d - S.pd) * .5; S.pd = d; S.pw = w; break; }
      case 6: x = R.next() < .001 + .03 * c.nd ? (R.next() < .5 ? -1 : 1) * (1 + R.next()) * 1.5 : 0; break;
      case 7: if (--S.cnt <= 0) { S.sh = w; S.cnt = std::max(1.0, c.nrp); } x = S.sh; break;
      case 8: S.a = .97 * S.a + .03 * w; x = S.a * 1.2 + (R.next() < .0008 + .02 * c.nd ? w * 3 : 0); break;
      case 10: { double g = S.lg; if (!(g > 0 && g < 1)) g = .4; g = (3.6 + .39 * c.nd) * g * (1 - g); S.lg = g; x = (g - .5) * 2; break; }
      case 11: if (R.next() < .0005 + .02 * c.nd) S.en = 1; x = w * S.en * 1.5; S.en *= .9; break;
      case 12: if (--S.cnt <= 0) { S.cnt = std::max(1.0, c.nrp); int l = S.lf; if (!l) l = 1; const int b = ((l >> 0) ^ (l >> 1)) & 1; l = (l >> 1) | (b << 14); S.lf = l; S.sh = (l & 1) ? 1 : -1; } x = S.sh * .8; break;
      case 13: if (--S.cnt <= 0) { S.cnt = std::max(1.0, c.nrp); S.sh = std::round(w * 8) / 8; } x = S.sh; break;
      case 14: if (R.next() < .0003) S.sg = S.sg > .5 ? .2 : 1; if (S.sg == 0) S.sg = 1; x = w * S.sg * (R.next() < .3 ? 1 : .35); break;
      case 15: if (R.next() < .003 + .05 * c.nd) S.en = .4 + R.next() * .6; x = (w - S.pw) * S.en * 1.4; S.pw = w; S.en *= .97; break;
      case 16: S.c = (S.c + .02 * w) / 1.02; x = S.c * 9 + (R.next() < .001 + .02 * c.nd ? (R.next() < .5 ? -1 : 1) * (1 + R.next()) : 0); break;
      case 18: { S.a = .97 * S.a + .03 * w; S.b = .9 * S.b + .1 * S.a; S.c = (S.c + .02 * w) / 1.02; const double r1 = R.next(), r2 = R.next(); if (r1 < .00002 + .0002 * c.nd) S.th = 1; // Storm
        const double rt = r2 < .004 + .04 * c.nd ? (w - S.pw) * 1.2 : 0; x = ((S.a + S.b) * 3 * (.25 + .9 * c.g1) + S.c * 10 * S.th + rt) * .5; S.th *= .99996; S.pw = w; break; }
      case 19: { const double d = w - S.pw; S.pw = w; S.a = .97 * S.a + .03 * w; x = d * .35 * (.25 + c.g1) + S.a * 1.5 * c.g1; break; } // Snowstorm
      case 20: { const double r1 = R.next(); if (r1 < .003 + .03 * c.nd) { S.bf = (300 + 1500 * std::fmod(r1 * 1e6, 1.0)) / sr; S.be = 1; } S.bp += S.bf; if (S.bp > 1) S.bp -= 1; S.bf *= 1.00015; S.be *= .9985; S.a = .97 * S.a + .03 * w; S.b = .9 * S.b + .1 * S.a; // Stream
        x = std::sin(kTau * S.bp) * S.be * S.be * .5 + (S.a + S.b) * 1.2 * (.6 + .4 * c.rp); break; }
      case 21: S.a = .97 * S.a + .03 * w; S.b = .9 * S.b + .1 * S.a; S.c = (S.c + .02 * w) / 1.02; x = (((S.a + S.b) * 2.1 + S.c * 6) * (.08 + .92 * c.sw) + w * .12 * c.sw * c.sw) * .6; break; // Ocean
      case 22: { const double d = w - S.pw; S.pw = w; S.a = .97 * S.a + .03 * w; S.b = .9 * S.b + .1 * S.a; x = d * .25 + (S.a + S.b) * 1.2; break; } // Tape Hiss
      case 23: { const double d = w - S.pw; S.pw = w; S.a = .97 * S.a + .03 * w; S.b = .9 * S.b + .1 * S.a; S.gp += kTau * 59.94 / sr; if (S.gp > kTau) S.gp -= kTau; // VHS
        x = (d * .25 + (S.a + S.b) * 1.2) * .8 + .06 * std::sin(S.gp) + .03 * std::sin(3 * S.gp); S.cnt = std::fmod(S.cnt + 1, std::max(1.0, (double) std::lround(sr / 29.97))); if (S.cnt < sr * .00012) x += w * .9; break; }
      case 17: S.gp += kTau * 50 / sr; if (S.gp > kTau) S.gp -= kTau; x = (std::sin(S.gp) + .5 * std::sin(2 * S.gp) + .3 * std::sin(3 * S.gp) + .15 * std::sin(5 * S.gp)) * .55 + .08 * w; break;
      default: S.a = .97 * S.a + .03 * w; S.b = .9 * S.b + .1 * S.a; S.gp += kTau * .31 / sr; if (S.gp > kTau) S.gp -= kTau; x = (S.a + S.b) * 3 * (.45 + .55 * std::sin(S.gp) * std::sin(S.gp * .37 + 1));
    }
    if (c.lpc > 0) { S.lp1 += c.lpc * (x - S.lp1); S.lp2 += c.lpc * (S.lp1 - S.lp2); x = S.lp2; }
    if (c.hpc > 0) { S.hp1 += c.hpc * (x - S.hp1); S.hp2 += c.hpc * (x - S.hp1 - S.hp2); x = x - S.hp1 - S.hp2; }
    if (c.ntn > 0.001) { const double g = c.ng, q = .04; S.v1 += g * S.v2; const double hi = x - S.v1 - q * S.v2; S.v2 += g * hi; if (!std::isfinite(S.v2)) { S.v1 = 0; S.v2 = 0; } x = x * (1 - c.ntn) + S.v2 * c.tc * c.ntn; }
    return x;
  }
private:
  static const Idx& idx_() { return idx(); }
};

inline bool Voice::control(int n) {
  const Idx& I = idx(); const double sr = E.sr, dt = n / sr;
  for (int o = 0; o < 6; o++) if (I.osc[o].frn >= 0 && E.pv[I.osc[o].frn] == 1) { for (int u = 0; u < 16; u++) E.fph[o * 16 + u] = ph[o][u]; E.fphSet = true; }
  // modulation accumulation (sources are the values of the previous block, like the JS engine)
  for (int i = 0; i < nAcc; i++) { accSet[accList[i]] = false; acc[accList[i]] = 0; } nAcc = 0;
  for (int i = 0; i < E.nSlots; i++) {
    const Slot& s = E.slots[i]; if (s.dst < 0) continue;
    double v = (s.src >= S_L1 && s.src < S_L1 + 4 && E.pv[I.lfo[s.src - S_L1].mode] == 1) ? E.gl[s.src - S_L1] : sv[s.src];
    v = mshapeV(s.uni, s.curve, s.sm, v, msm[i], msmInit[i], dt);
    if (!accSet[s.dst]) { accSet[s.dst] = true; acc[s.dst] = 0; if (nAcc < 256) accList[nAcc++] = s.dst; }
    acc[s.dst] += v * s.amt * (s.via >= 0 ? viaV(s.via) : 1.0);
  }
  auto R = [&](int k) -> double { return accSet[k] ? fromNorm(k, E.bn[k] + acc[k]) : E.pv[k]; };
  const double* pv = E.pv;
  const double gld = pv[I.glide];
  if (gld > 0) noteCur += (note - noteCur) * (1 - std::exp(-dt * 1000 / gld)); else noteCur = note;
  double anl = 0; for (int j = 0; j < 6; j++) if (pv[I.osc[j].on] && pv[I.osc[j].anl] > anl) anl = pv[I.osc[j].anl];
  const double aef = hasAn && anl > 0 ? 1 + anl * .05 * an.e : 1;
  if (hasAn && anl > 0) { const double k1 = std::min(1.0, dt / .7), pn = std::min(1.0, dt / 1.1); for (int j = 0; j < 6; j++) { if (gRng.next() < pn) an.dt[j] = gRng.bi(); an.dr[j] += (an.dt[j] - an.dr[j]) * k1; } }
  // envelopes and modulator slots
  for (int i = 0; i < 16; i++) {
    Env& e = env[i]; const EnvIdx& x = I.env[i]; const int md = (int)pv[x.mode];
    if (md == 4 && i > 0) { const int sy = (int)pv[x.lsy]; const double rate = sy > 0 ? pv[I.bpm] / 60 / kSyncDiv[sy] : R(x.lr); kph[i] += rate * dt; // Komplex
      sv[S_Y1 + i] = 0; sv[S_E1 + i] = komplexV(kph[i], (int)pv[x.ka], (int)pv[x.kb], (int)pv[x.ksa], (int)pv[x.ksb], (int)pv[x.kc], R(x.kbl), R(x.ken)); continue; }
    if (md == 5 && i > 0) { const int sy = (int)pv[x.lsy]; const double rate = sy > 0 ? pv[I.bpm] / 60 / kSyncDiv[sy] : R(x.lr); kph[i] += rate * dt; // Path: a point travels on a shape, X here and Y as the second output
      double px, py; pathXY((int)pv[x.pth], kph[i], R(x.px), R(x.py), px, py); sv[S_E1 + i] = px; sv[S_Y1 + i] = py; continue; }
    sv[S_Y1 + i] = 0;
    if (md >= 2 && i > 0) {
      const int sy = (int)pv[x.lsy]; const double rate = sy > 0 ? pv[I.bpm] / 60 / kSyncDiv[sy] : R(x.lr);
      static const int RS[9] = {5, 6, 8, 9, 10, 11, 12, 13, 14};
      const int sh = md == 2 ? (int)pv[x.lsh] : RS[(int)pv[x.rsh]];
      elfo[i].os = x.lmd >= 0 && pv[x.lmd] >= .5; elfo[i].dl = x.ldl >= 0 ? R(x.ldl) : 0;
      sv[S_E1 + i] = (elfo[i].tick(dt, rate, sh, R(x.lsm), R(x.lfd), E.custom[3 + i + 1 < 20 ? 3 + i + 1 : 0], E.customN[3 + i + 1 < 20 ? 3 + i + 1 : 0]) + 1) * .5; continue;
    }
    if (md == 1 && E.drawN[i] > 1)
      sv[S_E1 + i] = e.drawTick(dt, pv[x.sync] >= 1 ? 60000 / std::max(20.0, pv[I.bpm] > 0 ? pv[I.bpm] : 120.0) * kESyncB[(int)pv[x.sync]] : R(x.len), (int)pv[x.loop], R(x.ls), R(x.le), E.draw[i], E.drawN[i], R(x.r), R(x.slew));
    else {
      e.an = x.em >= 0 ? (int)pv[x.em] : 0; e.dly = x.dly >= 0 ? R(x.dly) : 0; e.lp = x.elp >= 0 ? (int)pv[x.elp] : 0;
      if (x.tb >= 0 && pv[x.tb] >= .5) { const double bp = pv[I.bpm]; sv[S_E1 + i] = e.tick(dt, bsnap(R(x.a) * aef, bp), bsnap(R(x.h), bp), bsnap(R(x.d) * aef, bp), R(x.s), bsnap(R(x.r) * aef, bp), R(x.ca), R(x.c)); }
      else sv[S_E1 + i] = e.tick(dt, R(x.a) * aef, R(x.h), R(x.d) * aef, R(x.s), R(x.r) * aef, R(x.ca), R(x.c)); }
  }
  // per-source envelopes
  for (int i = 0; i < 8; i++) { senP[i] = senV[i]; senV[i] = sen[i].tick(dt, R(I.srcEnv[i][0]), 0, R(I.srcEnv[i][1]), R(I.srcEnv[i][2]), R(I.srcEnv[i][3]), 0, -.4); }
  // lfos
  for (int i = 0; i < 4; i++) {
    const LfoIdx& x = I.lfo[i]; const double sync = R(x.sync); double rate = R(x.rate); if (sync > 0) rate = pv[I.bpm] / 60 / kSyncDiv[(int)sync];
    if (pv[x.mode] == 1) sv[S_L1 + i] = E.gl[i]; else { lfo[i].os = pv[x.mode] == 2; lfo[i].dl = x.dly >= 0 ? R(x.dly) : 0; sv[S_L1 + i] = lfo[i].tick(dt, rate, (int)R(x.shape), R(x.sm), R(x.fade), E.custom[i], E.customN[i]); }
  }
  for (int i = 0; i < 8; i++) sv[S_M1 + i] = R(I.m[i]);
  sv[S_VEL] = vel; sv[S_KEY] = clampd((note - 36) / 60.0, 0, 1); sv[S_WHEEL] = E.wheel; sv[S_BEND] = E.bend; sv[S_AT] = E.at; sv[S_RND] = rnd; sv[S_OUT] = E.outLev; for (int k = 0; k < 4; k++) sv[S_Q1 + k] = E.qv[k]; sv[S_AP] = E.ap; sv[S_AV] = E.av; sv[S_IN] = E.inf; sv[S_R1] = E.rv[0]; sv[S_R1 + 1] = E.rv[1];
  evP = ev; ev = env[0].v;
  for (int i = 0; i < 16; i++) { envP[i] = envV[i]; envV[i] = sv[S_E1 + i]; }
  // liveness
  bool alive = false;
  for (int i = 0; i < 8; i++) {
    const bool on = (i < 3 || i > 4) ? (i < 3 ? pv[I.osc[i].on] : pv[I.osc[i].on]) != 0 : (i == 3 ? pv[I.sub] != 0 : pv[I.nz] != 0);
    // sources: a b c sub nz d e f; osc index for d,e,f is 3,4,5
    const int oi = i < 3 ? i : i - 2; const bool on2 = (i == 3) ? pv[I.sub] != 0 : (i == 4) ? pv[I.nz] != 0 : pv[I.osc[oi].on] != 0; (void)on;
    if (!on2) continue;
    if (pv[I.srcEnv[i][5]]) { if (sen[i].st != 0) alive = true; } else if (env[(int)pv[I.srcEnv[i][4]] & 15].st != 0) alive = true;
  }
  if (!alive) { kill(); return false; }
  // oscillator control
  stkT += dt; const double bend = E.bend * pv[I.bendr] + stkOff + (drA != 0 ? drA * std::sin(kTau * (drP + drR * stkT)) : 0); // stacked voices sit a little off the note and drift on their own
  { // an oscillator that is off still runs, silent, when another one uses it for FM, AM or ring mod
    for (int o = 0; o < 6; o++) need[o] = pv[I.osc[o].on] != 0;
    if (pv[I.sub] != 0 && pv[I.sfm] > 0) need[0] = true;
    for (int it = 0; it < 6; it++) { bool ch = false; for (int o = 0; o < 6; o++) { if (!need[o]) continue; const int mm = (int) pv[I.osc[o].mm], ms = (int) pv[I.osc[o].ms]; if (mm > 0) { const int so = ms < 3 ? ms : (ms >= 4 && ms <= 6 ? ms - 1 : -1); if (so >= 0 && !need[so]) { need[so] = true; ch = true; } } } if (!ch) break; }
  }
  for (int o = 0; o < 6; o++) {
    const OscIdx& x = I.osc[o]; sil[o] = need[o] && pv[x.on] == 0; if (!need[o]) { nU[o] = 0; continue; }
    const double dv = R(x.dv), dtm = R(x.dt); diveT[o] += dt * 1000;
    const double diveSt = dv * std::exp(-diveT[o] / dtm * 3);
    const int eng0 = (int)pv[x.eng], eng = eng0 == 7 ? 0 : eng0; /* 7 Wavetable PWM: the wavetable engine reading two copies of the wave */
    const double base = noteCur + R(x.oct) * 12 + R(x.semi) + R(x.fine) / 100 + R(x.pit) + bend + diveSt;
    int nu = (eng >= 2 && eng != 4 && eng != 8 && eng != 9 && eng != 10) ? 1 : (int)pv[x.uv]; nu = std::max(1, nu); nU[o] = nu;
    const double ud = R(x.ud); const int us = (int)pv[x.us]; const double ub = R(x.ub), usp = R(x.usp);
    const double maxc = std::pow(ud, 1.6) * 120;
    double gsum = 0; double gg[16] = {};
    for (int u = 0; u < nu; u++) {
      const double xx = nu > 1 ? ((double)u / (nu - 1)) * 2 - 1 : 0; double cents = 0, semi = 0, gain = 1;
      static const int sm3[8] = {0, -12, 12, 0, 12, -12, 0, 12}, sm4[8] = {0, 7, 12, 0, 7, 12, 0, 7}, sm5[8] = {0, 3, 7, 12, 0, 3, 7, 12};
      if (us == 0) cents = xx * maxc;
      else if (us == 1) { cents = (xx > 0 ? 1 : xx < 0 ? -1 : 0) * std::pow(std::fabs(xx), 1.35) * maxc; const bool side = std::fabs(xx) > .01; gain = side ? .15 + .85 * ub : 1; }
      else if (us == 3) { semi = sm3[u & 7]; cents = (u % 2 ? -1 : 1) * maxc * .12; }
      else if (us == 4) { semi = sm4[u & 7]; cents = (u % 2 ? -1 : 1) * maxc * .12; }
      else if (us == 6) { cents = xx * maxc * 1.15; if (u % 3 == 2) { semi = -12; gain = .2 + .4 * ub; } else gain = std::fabs(xx) > .01 ? .25 + .75 * ub : 1; } // HyperSaw: a wide even fan plus sub saws an octave down (every third voice), Blend sets the side and sub level
      else if (us == 2) {
        if (u > 0 && nu > 1) { const double sx = nu > 2 ? (u - 1.0) / (nu - 2) * 5 : 2.5; const int i = std::min(4, (int)sx); const double f = sx - i, off = JPOFF[i] + (JPOFF[i + 1] - JPOFF[i]) * f;
          cents = 1200 * std::log2(std::max(.5, 1 + jpCurve(ud) * off)); gain = jpSide(ub) / jpCen(ub); }
      } else { semi = sm5[u & 7]; cents = (u % 2 ? -1 : 1) * maxc * .12; }
      { const double oa = pv[x.anl]; if (oa > 0 && hasAn) cents += oa * (5 * an.p[o * 8 + (u & 7)] + 3 * an.dr[o]); }
      inc[o][u] = mtof(base + semi + cents / 100) / sr;
      gg[u] = gain; gsum += gain * gain;
      const double xp = us == 2 ? (u == 0 || nu < 2 ? 0 : (nu > 2 ? ((u - 1.0) / (nu - 2)) * 2 - 1 : 0)) : xx;
      const double pan = clampd(xp * usp, -1, 1) * .5 + .5;
      const double pp = clampd(R(x.pan) * .5 + .5 + (pan - .5) * 0.999, 0, 1);
      gl[o][u] = std::cos(pp * kPi / 2); gr[o][u] = std::sin(pp * kPi / 2);
    }
    const double nrm = 1 / std::sqrt(gsum > 0 ? gsum : 1);
    for (int u = 0; u < nu; u++) { gl[o][u] *= gg[u] * nrm; gr[o][u] *= gg[u] * nrm; }
    OscCache& c = pc[o];
    c.posP = c.pos; c.w1aP = c.w1a; c.w2aP = c.w2a; c.maP = c.ma; c.fbP = c.fb; c.lvlP = c.lvl; c.cshP = c.csh; c.cpwP = c.cpw;
    c.vin = x.vin >= 0 ? (int)pv[x.vin] : 0; c.pos = R(x.pos);
    { const int tr = x.tr >= 0 ? (int)pv[x.tr] : 0; if (tr > 0) { const int ts = (int)pv[x.trs]; const double rate = ts > 0 ? pv[I.bpm] / 60 / kSyncDiv[ts] : R(x.trr); trp[o] += rate * dt; // wave travel
        const double q = trp[o], u = tr >= 4 ? wenv(pv, x, q, tr == 5) : tr == 1 ? q - std::floor(q) : tr == 2 ? std::min(1.0, q) : (std::fmod(q, 2.0) < 1 ? std::fmod(q, 2.0) : 2 - std::fmod(q, 2.0)); c.pos = tr == 1 ? std::fmod(c.pos + u, 1.0) : c.pos + u * (1 - c.pos); } }
    c.w1 = (int)pv[x.w1]; c.w1a = R(x.w1a); c.w2 = (int)pv[x.w2]; c.w2a = R(x.w2a); c.lvl = R(x.lvl);
    c.wpm = eng0 == 7; c.ckl = pv[x.ckl]; c.ckk = 1 - std::exp(-kTau * pv[x.ckt] / sr); c.ckhk = 1 - std::exp(-kTau * (x.ckh >= 0 ? pv[x.ckh] : 20.0) / sr); c.mm = (int)pv[x.mm]; c.ms = (int)pv[x.ms]; c.ma = R(x.ma); if (c.mm == 1 || c.mm == 4) c.ma = c.ma + 2 * c.ma * c.ma * c.ma; /* FM and Lin FM depth: gentle at the bottom, 3 times deeper at 100% (v0.8.2) */ c.fb = R(x.fb); c.eng = eng;
    c.os = eng == 0 && ((c.w1 > 0 && c.w1a > 0) || (c.w2 > 0 && c.w2a > 0) || (c.mm > 0 && c.ma > 0) || c.fb > 0);
    c.hsy = x.hsy >= 0 ? R(x.hsy) : 0; c.hsb = x.hsb >= 0 ? R(x.hsb) : 0; c.csh = R(x.csh); c.cpw = R(x.cpw) / 100; c.cwv = std::max(0, std::min(63, (int)pv[x.cwv] - 1));
    if (!c.init || pfresh) { c.posP = c.pos; c.w1aP = c.w1a; c.w2aP = c.w2a; c.maP = c.ma; c.fbP = c.fb; c.lvlP = c.lvl; c.cshP = c.csh; c.cpwP = c.cpw; c.init = true; }
    double fm = 0; for (int u = 0; u < nu; u++) fm = std::max(fm, inc[o][u] * sr); c.fmax = fm; if (eng == 9) va[o].ctl(std::max(0, std::min(kVaBase - 1, (int) pv[x.vat])), R(x.vaa), R(x.vab), fm / E.sr, E.sr); else if (eng == 10) { const int ar = std::max(0, std::min(9, (int) pv[x.chr])); va[o].arp = ar; va[o].arpS = pv[x.chs]; va[o].ctl(kVaBase + std::max(0, std::min(kChipCount - 1, (int) pv[x.chp])), R(x.cha), R(x.chb), fm / E.sr * chArpMax(ar), E.sr); } if (eng == 8) c.fmax *= 1 + c.hsy * 7; if (eng == 3) { c.alg = (int) pv[x.alg]; c.ash = R(x.ash); c.amd = R(x.amd); alg[o].ctl(c.alg, c.ash, c.amd, c.fmax, E.sr); }
    if (eng == 0) { const double f0 = std::max(fm, 1e-9); auto sy = [](int w, double a, double b) { return w == 1 || w == 19 ? 1 + std::max(a, b) * 7 : 1.0; }; fm *= sy(c.w1, c.w1a, c.w1aP) * sy(c.w2, c.w2a, c.w2aP);
      if (c.mm == 1) { const int so = c.ms < 3 ? c.ms : (c.ms >= 4 && c.ms <= 6) ? c.ms - 1 : c.ms >= 8 ? o : -1; const double fmod = so >= 0 ? inc[so][0] * sr : f0; fm *= 1 + 2 * kPi * .8 * std::max(c.ma, c.maP) * fmod / f0; } // FM: the wave runs up to this much faster at the peak of the deviation, so band-limit for it
      c.fmax = fm; }
    if (c.mm == 4) { fm *= 1 + 4 * std::max(c.ma, c.maP); c.fmax = fm; } // Lin FM: band-limit for the widest swing
    if (eng == 4 && c.mm == 1) { const double f0 = std::max(fm, 1e-9); const int so = c.ms < 3 ? c.ms : (c.ms >= 4 && c.ms <= 6) ? c.ms - 1 : c.ms >= 8 ? o : -1; const double fmod = so >= 0 ? inc[so][0] * sr : f0; fm *= 1 + 2 * kPi * .8 * std::max(c.ma, c.maP) * fmod / f0; c.fmax = fm; } // Classic FM: band-limit for the fastest read
    if (eng == 5 || eng == 6) { // Grain and Formant Table: up to two pitch-synced grain streams
      const bool cx = (int)pv[x.gtm] == 1; const double f0 = inc[o][0] * sr, fsr = std::pow(2.0, R(x.gfs) / 12), sp = cx ? R(x.gsp) : 0, ld = cx ? R(x.gld) : 0;
      c.gns = cx ? 2 : 1; c.gip = R(x.gip); c.gmul1 = 2 * (1 + .03 * ld);
      for (int s2 = 0; s2 < c.gns; ++s2) { const double fS = f0 * (s2 ? c.gmul1 : 1), b_ = eng == 6 ? 261.6256 * fsr / std::max(fS, 1e-9) : fsr, r = b_ * std::pow(2.0, (s2 ? -1 : 1) * sp);
        (s2 ? c.grt1 : c.grt0) = r; const double fr = std::max(fS, r * fS); const int mh = std::max(1, (int)std::floor(sr * .5 / fr)); (s2 ? c.gm1 : c.gm0) = mh < 1024 ? std::min(10, (int)std::ceil(std::log2(1024.0 / mh))) : 0; } }
    // Sync and Formant read the wave up to 8 times faster: pick the table level for that speed so its top harmonics stay under Nyquist
    { const int maxH = std::max(1, (int)std::floor(sr * .5 / fm)); c.mip = maxH < 1024 ? std::min(10, (int)std::ceil(std::log2(1024.0 / maxH))) : 0; }
    c.jp = eng == 0 && us == 2 && nu > 1; if (c.jp) { const double fh = std::min(.45 * sr, mtof(base)); c.jg = std::tan(kPi * fh / sr); }
    c.gp = R(x.gp); c.gs = R(x.gs); c.gd = R(x.gd); c.gj = pv[x.gj]; c.root = pv[x.sroot]; c.loop = (int)pv[x.sloop]; c.sch = x.sch >= 0 ? (int)pv[x.sch] : 1; c.sst = pv[x.sst]; c.sen = pv[x.sen]; c.sls = pv[x.sls]; c.sle = pv[x.sle]; c.sxf = pv[x.sxf]; c.skt = (int)pv[x.skt]; c.pr = std::pow(2.0, (base - c.root) / 12);
  }
  fbv = R(I.fbal); fsdv = R(I.fsd); pchA = R(I.punch) * 1.8; pkd = std::exp(-1 / (.012 * sr));
  // filters
  const double keyOct = (note - 60) / 12.0;
  for (int f = 0; f < 3; f++) {
    const FiltIdx& x = I.filt[f]; const int es = (int)pv[x.es]; const double envv = es ? sv[S_E1 + es - 1] : 0; const int type = (int)pv[x.type];
    const double fc = std::min(20000.0, R(x.cut) * std::pow(2.0, keyOct * pv[x.kt] + 5 * R(x.env) * envv) * (anl > 0 && hasAn ? 1 + anl * .03 * an.c[f & 1] : 1));
    const double res = R(x.res), drv = R(x.drv), mix = R(x.mix), sh = R(x.sh); const int dm = (int)pv[x.dm]; const double hpf = R(x.hpf), lpf = R(x.lpf); const int hps = (int)pv[x.hps], lps = (int)pv[x.lps];
    for (int s = 0; s < 8; s++) { if (f == 0) { const int oi = s < 3 ? s : s - 2; srcAct[s] = s == 3 ? pv[I.sub] != 0 : s == 4 ? pv[I.nz] != 0 : nU[oi] > 0; if (srcAct[s]) srcIdle[s] = false; }
      if (!srcIdle[s]) { flt[s][f].set(type, fc, res, drv, mix, sr, sh, dm, n); flt[s][f].cuts(hpf, hps, lpf, lps, sr); flt[s][f].rcg = x.rc >= 0 && pv[x.rc] >= .5 ? 1 + res * 1.2 : 1; } }
  }
  // sub and noise
  {
    const int kt = (int)pv[I.skt]; const double th = R(I.sth);
    const double f0 = kt ? mtof(noteCur + pv[I.so] * 12 + bend + R(I.sfn) / 100) : R(I.sfh) * std::pow(2.0, R(I.sfn) / 1200);
    const double nlp = R(I.nlp), nhp = R(I.nhp); const double nf = std::min(.45, mtof(noteCur + bend) / sr);
    SubNzCache& p = pcs; p.sl = R(I.sl); p.nl = R(I.nl); p.sf = f0 / sr; p.sf2 = f0 * std::pow(2.0, th * 25 / 1200) / sr; p.sf3 = f0 * std::pow(2.0, -th * 25 / 1200) / sr; p.th = th;
    p.spn = R(I.spn); p.sph = R(I.sph); p.spw = R(I.spw); p.sfm = R(I.sfm); p.sdr = R(I.sdr);
    p.npn = R(I.npn); p.nw = R(I.nw); p.lpc = nlp >= 19000 ? 0 : 1 - std::exp(-kTau * nlp / sr); p.hpc = nhp <= 25 ? 0 : 1 - std::exp(-kTau * nhp / sr);
    p.ntn = R(I.ntn); p.ng = 2 * std::sin(kPi * nf); p.tc = .25 / std::sqrt(std::max(1e-5, 2 * std::sin(kPi * nf) * .04)); p.nd = R(I.nd); p.nrp = sr / R(I.nr); { const double T = E.clk / sr, P2 = 2 * kPi; p.g1 = .5 + .5 * std::sin(P2 * T * .083) * std::sin(P2 * T * .029 + 1.3); p.sw = std::pow(.5 - .5 * std::cos(P2 * T / 8.5 + .8 * std::sin(P2 * T / 21)), 1.5); p.rp = .5 + .5 * std::sin(P2 * T * .6) * std::sin(P2 * T * .23); } // texture noises follow the engine clock
  }
  return true;
}

inline void Voice::render(int n) {
  pfresh = false; if (kfd && kf <= 0) { kill(); return; }
  const Idx& I = idx(); const double* pv = E.pv; const double sr = E.sr; const SubNzCache& P = pcs;
  const double velg = (1 - pv[I.vel]) + pv[I.vel] * vel;
  static const int SLOT[6] = {0, 1, 2, 5, 6, 7}, MSL[8] = {0, 1, 2, 3, 5, 6, 7, 4}, TKOF[8] = {0, 1, 2, 3, 7, 4, 5, 6}; // mixer channel of each source slot: A B C Sub Noise D E F
  int rt[8] = {(int)pv[I.osc[0].rt], (int)pv[I.osc[1].rt], (int)pv[I.osc[2].rt], (int)pv[I.srt_], (int)pv[I.srtn], (int)pv[I.osc[3].rt], (int)pv[I.osc[4].rt], (int)pv[I.osc[5].rt]};
  bool eo[8]; int eIdx[8];
  for (int q = 0; q < 8; q++) { eo[q] = pv[I.srcEnv[q][5]] != 0; eIdx[q] = (int)pv[I.srcEnv[q][4]] & 15; }
  const bool serial_ = pv[I.frt] == 0; double out[2], o2[2]; double evS[8];
  // saturation stage after filter 1, and the filter balance (same maths as the mockup)
  const int st_ = (int)pv[I.fsat]; const double bal = fbv, bg1 = std::cos((bal + 1) * kPi / 4), bg2 = std::sin((bal + 1) * kPi / 4), bs = bal < 0 ? -bal : 0;
  const double sd = fsdv, sg_ = 1 + sd * 15;
  auto sf = [st_](double x) { return st_ == 1 ? .5 * x + .5 * std::tanh(x) : st_ == 2 ? std::tanh(x) : st_ == 3 ? x / (1 + std::fabs(x)) : st_ == 4 ? std::max(-1.0, std::min(1.0, x)) : st_ == 5 ? (std::fabs(x) < 1.5 ? x - x * x * x * 4 / 27 : (x > 0 ? 1.0 : -1.0)) : std::sin(x); };
  const double scomp = st_ == 6 ? std::pow(sg_, -.9) : (st_ >= 1 && st_ <= 5) ? .25 / sf(.25 * sg_) : 1, sq = std::pow(2.0, 15 - 14 * sd); const int sN = 1 + (int)std::lround(sd * 31);
  const double sa = 1 - std::exp(-kTau * std::min(.45 * sr, 20000 * std::pow(2.0, -sd * 9.3)) / sr), sh_ = 1 - std::exp(-kTau * 20 * std::pow(2.0, sd * 9.3) / sr), sdc = 1 - std::exp(-kTau * 5 / sr);
  auto sat = [&](double x, int b) { double* SA = satS; switch (st_) { case 0: return x; case 7: SA[b] += sdc * (std::fabs(x) - SA[b]); return x * (1 - sd) + (std::fabs(x) - SA[b]) * sd;
      case 8: return std::round(x * sq) / sq; case 9: if (++SA[b + 1] >= sN) { SA[b + 1] = 0; SA[b] = x; } return SA[b]; case 10: SA[b] += sa * (x - SA[b]); return SA[b]; case 11: SA[b] += sh_ * (x - SA[b]); return x - SA[b];
      default: return sf(x * sg_) * scomp; } };
  const double e1a = evP, e1b = ev;
  const auto& FIR = fir4();
  double qpk[8] = {};
  for (int i = 0; i < n; i++) {
    const double t = (double)i / n;
    const double evi = (e1a + (e1b - e1a) * t) * velg; (void)evi;
    for (int q = 0; q < 8; q++) { const int ix = eIdx[q]; evS[q] = (envP[ix] + (envV[ix] - envP[ix]) * t) * velg; }
    double outL[8] = {}, outR[8] = {};
    for (int o = 0; o < 6; o++) {
      const int nu = nU[o]; if (nu == 0) continue; const int sl_ = SLOT[o]; OscCache& c = pc[o];
      c.pi = c.posP + (c.pos - c.posP) * t; c.a1i = c.w1aP + (c.w1a - c.w1aP) * t; c.a2i = c.w2aP + (c.w2a - c.w2aP) * t; c.mai = c.maP + (c.ma - c.maP) * t; c.fbi = c.fbP + (c.fb - c.fbP) * t; c.lvi = c.lvlP + (c.lvl - c.lvlP) * t;
      double sumL = 0, sumR = 0; double* phh = ph[o]; double* inc_ = inc[o]; double* gL = gl[o]; double* gR = gr[o];
      const double msrc = c.mm > 0 ? (c.ms == 10 ? (E.inM ? (double) E.inM[i] : 0.0) : c.ms >= 8 ? (c.ms == 8 ? 1 - 4 * std::fabs(phh[0] - .5) : 1 - 2 * std::fabs(phh[0] - .5)) : last[MSL[c.ms]]) : 0, mprev = mpv[o]; mpv[o] = msrc; // 8 Triangle, 9 Pos Triangle: at this oscillator's own pitch
      if (c.mm == 4) { double la = lfa[o] + c.mai * msrc * inc_[0] * 4; la -= std::floor(la); lfa[o] = la; } // Lin FM // the modulator moves smoothly across the 4 sub-samples instead of in steps
      if (c.eng == 0 && c.os) {
        double* H = oh[o]; int* W = ow[o]; double* LP = olp[o]; const bool sy = c.w1 == 1 || c.w2 == 1;
        for (int u = 0; u < nu; u++) {
          double p = phh[u] + inc_[u]; if (p >= 1) p -= 1; phh[u] = p;
          const int b = u * 32; int w = W[u]; double lp = LP[u];
          for (int k = 3; k >= 0; k--) { double pk = p - inc_[u] * k * .25; if (pk < 0) pk += 1; const double mk = mprev + (msrc - mprev) * (1 - k * .25); double s = oscS(o, c, pk, mk, u);
            if (sy && pk < lp && inc_[u] > 0) { const double t = pk / (inc_[u] * .25); if (t < 1) { const double J = oscS(o, c, 0, mk) - oscS(o, c, .999999999, mk); s -= J * (1 - t) * (1 - t) * .5; H[b + ((w - 1) & 31)] += J * t * t * .5; } } // Sync: smooth the restart jump over two samples (polyBLEP)
            H[b + w] = s; w = (w + 1) & 31; lp = pk; }
          LP[u] = lp; W[u] = w; double sm = 0; for (int j = 0; j < 31; j++) sm += FIR[j] * H[b + ((w - 2 - j) & 31)]; // one sub-sample behind, so the correction is always in time
          sumL += sm * gL[u]; sumR += sm * gR[u];
        }
        fbs[o] = (sumL + sumR) * .5;
      } else if (c.eng == 0) {
        for (int u = 0; u < nu; u++) {
          double p = phh[u] + inc_[u]; if (p >= 1) p -= 1; phh[u] = p; double q = p;
          if (c.mm == 1) q += c.mai * msrc * .8; else if (c.mm == 4) q += lfa[o];
          if (c.fb > 0) q += c.fbi * fbs[o] * .5;
          q -= std::floor(q); const double q0 = q;
          if (wIsPh(c.w1)) q = wph(c.w1, c.a1i, q);
          if (wIsPh(c.w2)) q = wph(c.w2, c.a2i, q);
          double s = tableRead(o, q);
          if (wIsAmp(c.w1)) s = wamp(c.w1, c.a1i, s, q);
          if (wIsAmp(c.w2)) s = wamp(c.w2, c.a2i, s, q);
          if (c.w1 == 19 || c.w2 == 19) s *= wwin(c.w1, c.a1i, q0) * wwin(c.w2, c.a2i, q0);
          if (c.mm == 2) s *= amK(c.mai, msrc); else if (c.mm == 3) s *= rmK(c.mai, msrc);
          sumL += s * gL[u]; sumR += s * gR[u];
        }
        fbs[o] = (sumL + sumR) * .5;
      } else if (c.eng == 8) { /* HyperSaw: band-limited saws spread like HyperSaw unison, each with its own sync oscillator (Sync) and a saw one octave down (Sub) */
        const Table* SW = E.cls[2];
        if (SW) {
          const int mh = std::max(1, (int)std::floor(sr * .5 / c.fmax)), m = mh < 1024 ? std::min(10, (int)std::ceil(std::log2(1024.0 / mh))) : 0; const double r = 1 + c.hsy * 7, sub = c.hsb, gN = 1 / (1 + .5 * sub);
          auto rd = [m, SW](double p) { const float* A = SW->frame(m, 31); const double ix = p * 2048; const int i0 = (int)ix; const double fq = ix - i0; return A[i0] + (A[i0 + 1] - A[i0]) * fq; };
          for (int u = 0; u < nu; u++) {
            double p = phh[u] + inc_[u]; const bool wr = p >= 1; if (wr) p -= 1; phh[u] = p; double q = p;
            if (c.mm == 1) q += c.mai * msrc * .8; else if (c.mm == 4) q += lfa[o];
            if (c.fb > 0) q += c.fbi * fbs[o] * .5;
            q -= std::floor(q); double s = rd(std::fmod(q * r, 1.0));
            if (r > 1.0001 && wr && inc_[u] > 0) { const double f = p / inc_[u]; if (f < 1) { const double J = rd(0) - rd(std::fmod(r * (1 - 1e-9), 1.0)); s -= J * (1 - f) * (1 - f) * .5; hsy1[o][u] += J * f * f * .5; } } /* the sync reset, smoothed over two samples (polyBLEP) */
            hss[o][u] += inc_[u] * .5; if (hss[o][u] >= 1) hss[o][u] -= 1; if (sub > 0) s += sub * rd(hss[o][u]); s *= gN;
            if (c.mm == 2) s *= amK(c.mai, msrc); else if (c.mm == 3) s *= rmK(c.mai, msrc);
            const double out = hsy1[o][u]; hsy1[o][u] = s; sumL += out * gL[u]; sumR += out * gR[u]; }
          fbs[o] = (sumL + sumR) * .5;
        }
      } else if (c.eng >= 9) { // VA Algo and Retro Chip: 40 virtual analog algorithms, see VaAlgo.h
        VaState& V = va[o]; V.run(phh, inc_, nu, gL, gR, t, (c.mm == 1 ? c.mai * msrc * .8 : c.mm == 4 ? lfa[o] : 0) + (c.fb > 0 ? c.fbi * fbs[o] * .5 : 0), sr); const double k_ = c.mm == 2 ? amK(c.mai, msrc) : c.mm == 3 ? rmK(c.mai, msrc) : 1;
        sumL += V.L * k_; sumR += V.R0 * k_; fbs[o] = (sumL + sumR) * .5;
      } else if (c.eng == 4) { // Classic: spectral wave to saw to pulse, all read from band-limited tables
        const Table* S1 = E.cls[0]; const Table* S2 = E.cls[1]; const Table* SW = E.cls[2];
        if (S1 && S2 && SW) {
          const int mh = std::max(1, (int)std::floor(sr * .5 / c.fmax)), m = mh < 1024 ? std::min(10, (int)std::ceil(std::log2(1024.0 / mh))) : 0;
          const double sh = c.cshP + (c.csh - c.cshP) * t, pw = c.cpwP + (c.cpw - c.cpwP) * t; const int wv = c.cwv; const Table* TS = wv < 32 ? S1 : S2;
          auto rd = [m](const Table* T, int f, double p) { const float* A = T->frame(m, f); const double ix = p * 2048; const int i0 = (int)ix; const double fq = ix - i0; return A[i0] + (A[i0 + 1] - A[i0]) * fq; };
          for (int u = 0; u < nu; u++) {
            double p = phh[u] + inc_[u]; if (p >= 1) p -= 1; phh[u] = p; double q = p;
            if (c.mm == 1) q += c.mai * msrc * .8; else if (c.mm == 4) q += lfa[o];
            if (c.fb > 0) q += c.fbi * fbs[o] * .5;
            q -= std::floor(q);
            const double sw = rd(SW, 31, q); double s;
            if (sh <= .5) { const double spv = rd(TS, wv & 31, q), x = sh * 2; s = spv + (sw - spv) * x * x * x; } /* the wave holds most of the left half, then turns into the saw */
            else { double q2 = q + pw; q2 -= std::floor(q2); const double pl = (sw - rd(SW, 31, q2)) * .5; s = sw + (pl - sw) * (sh - .5) * 2; }
            if (c.mm == 2) s *= amK(c.mai, msrc); else if (c.mm == 3) s *= rmK(c.mai, msrc);
            sumL += s * gL[u]; sumR += s * gR[u];
          }
        }
        fbs[o] = (sumL + sumR) * .5;
      } else if (c.eng == 5 || c.eng == 6) { // Grain and Formant Table: pitch-synced grains of the current frame, two per stream, sin^2 windows that add up to 1
        const Table* T = E.tab[o];
        if (T) { double* g = gst[o];
          if (gnew[o]) { gnew[o] = 0; g[0] = phh[0]; g[1] = phh[0]; g[2] = 2; g[3] = 0; g[4] = 0; g[5] = 0; g[6] = 2; g[7] = 0; }
          const double fi = c.pi * (kTableFrames - 1); const int fa = std::min(kTableFrames - 1, (int)fi); double ff = fi - fa;
          if (c.gip > 0) ff = c.gip >= 1 ? 0 : std::min(1.0, std::max(0.0, (ff - c.gip * .5) / (1 - c.gip)));
          const int fb_ = std::min(kTableFrames - 1, fa + 1);
          double s = 0; const double fo = c.mm == 1 ? c.mai * msrc * .8 : c.mm == 4 ? lfa[o] : 0;
          for (int s2 = 0; s2 < c.gns; ++s2) { const int b = s2 * 4; const double iS = inc_[0] * (s2 ? c.gmul1 : 1), r = s2 ? c.grt1 : c.grt0; const int m = s2 ? c.gm1 : c.gm0;
            const float* A = T->frame(m, fa); const float* B = T->frame(m, fb_);
            double mp = g[b] + iS; if (mp >= 1) { mp -= 1; g[b + 3] = 1 - g[b + 3]; g[b + 1 + (int)g[b + 3]] = mp; } g[b] = mp; double y = 0;
            for (int j = 0; j < 2; ++j) { const double a = g[b + 1 + j]; if (a < 2) { const double w = std::sin(kPi * a * .5), pq = a * r + fo, pp = pq - std::floor(pq), ix = pp * 2048; const int i0 = (int)ix; const double fq = ix - i0, va = A[i0] + (A[i0 + 1] - A[i0]) * fq, vb = B[i0] + (B[i0 + 1] - B[i0]) * fq; y += w * w * (va + (vb - va) * ff); g[b + 1 + j] = a + iS; } }
            s += y * (c.gns > 1 ? (s2 ? .45 : .75) : 1); }
          if (c.mm == 2) s *= amK(c.mai, msrc); else if (c.mm == 3) s *= rmK(c.mai, msrc);
          sumL += s * gL[0]; sumR += s * gR[0]; fbs[o] = s;
        }
      } else if (c.eng == 1) {
        const Sample* buf = E.smp[o];
        if (buf && sz[o] < (int)buf->z.size() && buf->z[(size_t)sz[o]].d.size() > 32) {
          const SZone& Z = buf->z[(size_t)sz[o]]; const auto& d = Z.d; const std::vector<float>* sdv = c.sch && Z.sd.size() == Z.d.size() ? &Z.sd : nullptr; const int bl = (int)d.size(); const SmpRegion L = smpRegion(Z, c.sst, c.sen, c.sls, c.sle);
          const double rate = Z.sr / sr * std::pow(2.0, -Z.tune / 1200), root = Z.root + c.root - 60; double* dir = sdir[o];
          for (int u = 0; u < nu; u++) {
            const double step = (c.skt ? inc_[u] * sr / mtof(root) : 1.0) * rate; double pos = spos[o][u], s = 0; const double fo = c.mm == 1 ? c.mai * msrc * .8 * step / std::max(inc_[u], 1e-9) : 0;
            auto rd = [&](double x) { return smpRead(d, fo != 0 ? clampd(x + fo, 0, bl - 1) : x); }; /* FM: the read point moves by up to 0.8 cycles, as on a wavetable */
            auto rs = [&](double x) { return sdv ? smpRead(*sdv, fo != 0 ? clampd(x + fo, 0, bl - 1) : x) : 0.0; }; double ss = 0; /* the side (left minus right) of a stereo sample */
            if (c.loop == 2 && L.lp) { pos += step * dir[u]; if (pos >= L.le) { pos = L.le - (pos - L.le); dir[u] = -1; } if (pos < L.ls && dir[u] < 0) { pos = L.ls + (L.ls - pos); dir[u] = 1; } pos = clampd(pos, 0, bl - 1); s = rd(pos); ss = rs(pos); }
            else if (c.loop == 1 && L.lp) { pos += step; if (pos >= L.le) pos = L.ls + std::fmod(pos - L.ls, L.le - L.ls); s = rd(pos); ss = rs(pos); const double xl = c.sxf * .5 * (L.le - L.ls);
              if (xl > 1 && pos > L.le - xl) { const double w = (pos - (L.le - xl)) / xl; s = s * (1 - w) + rd(pos - (L.le - L.ls)) * w; ss = ss * (1 - w) + rs(pos - (L.le - L.ls)) * w; } }
            else { pos += step; if (pos < L.en) { s = rd(pos); ss = rs(pos); } else pos = L.en; }
            if (c.mm == 2) { const double k_ = amK(c.mai, msrc); s *= k_; ss *= k_; } else if (c.mm == 3) { const double k_ = rmK(c.mai, msrc); s *= k_; ss *= k_; } /* AM and ring mod, as on a wavetable */
            spos[o][u] = pos; s *= Z.g; ss *= Z.g; sumL += (s + ss) * gL[u]; sumR += (s - ss) * gR[u];
          }
        }
      } else if (c.eng == 3) {
        const double s = c.alg == 7 ? sp[o].tick(E.sp[o], c.ash, c.amd, inc_[0], E.sr, gate) : alg[o].tick(c.alg, c.ash, c.amd, inc_[0]); sumL += s * gL[0]; sumR += s * gR[0]; fbs[o] = s;
      } else {
        const Sample* buf0 = E.smp[o]; const SZone* buf = buf0 && !buf0->z.empty() ? &buf0->z[0] : nullptr;
        if (buf && buf->d.size() > 2) {
          const int bl = (int)buf->d.size(); Grain* G_ = grains[o]; int& ng = ngr[o]; const float* gsd = c.sch && buf->sd.size() == buf->d.size() ? buf->sd.data() : nullptr; /* stereo grains */
          gacc[o] += c.gd / sr;
          while (gacc[o] >= 1 && ng < 24) { gacc[o] -= 1; G_[ng++] = Grain{clampd(c.gp + gRng.bi() * c.gj * .5, 0, 1) * (bl - 1), 0, c.gs * .001 * sr, gRng.bi(), c.pr * buf->sr / sr}; }
          if (gacc[o] >= 1) gacc[o] = 0;
          for (int g = ng - 1; g >= 0; g--) {
            Grain& gr_ = G_[g]; if (gr_.age >= gr_.len) { G_[g] = G_[--ng]; continue; }
            const double w = .5 - .5 * std::cos(kTau * gr_.age / gr_.len); gr_.pos += gr_.rate; if (gr_.pos >= bl - 1) gr_.pos -= bl - 1;
            const int i0 = (int)gr_.pos; const double fq = gr_.pos - i0, s = (buf->d[i0] * (1 - fq) + buf->d[i0 + 1] * fq) * w * .5, ss = gsd ? (gsd[i0] * (1 - fq) + gsd[i0 + 1] * fq) * w * .5 : 0.0; gr_.age++;
            const double pp = gr_.pan * .5 + .5; sumL += (s + ss) * std::cos(pp * kPi / 2) * 1.4; sumR += (s - ss) * std::sin(pp * kPi / 2) * 1.4;
          }
        }
      }
      if ((c.eng == 3 || c.eng == 2) && c.mm > 1 && c.mm < 4) { const double k_ = c.mm == 2 ? amK(c.mai, msrc) : rmK(c.mai, msrc); sumL *= k_; sumR *= k_; } // Algorithm and Granular: AM and ring mod
      if (c.jp) {
        double* S = jps; const int b = o * 4; const double g = c.jg, dn = 1 / (1 + kSqrt2 * g + g * g);
        double hp = (sumL - (kSqrt2 + g) * S[b] - S[b + 1]) * dn, bp = g * hp + S[b]; S[b] = g * hp + bp; S[b + 1] += 2 * g * bp; sumL = hp;
        hp = (sumR - (kSqrt2 + g) * S[b + 2] - S[b + 3]) * dn; bp = g * hp + S[b + 2]; S[b + 2] = g * hp + bp; S[b + 3] += 2 * g * bp; sumR = hp;
      }
      double ckv = 0; if (ckp[o] >= 0) { const std::vector<float>& d = *ckb[o]; const double p = ckp[o]; const int i0 = (int)p; if (i0 < (int)d.size() - 1) { const double fq = p - i0; ckz[o] += c.ckk * ((d[(size_t)i0] * (1 - fq) + d[(size_t)i0 + 1] * fq) * c.ckl * sc - ckz[o]); ckp[o] = p + ckr[o]; } else { ckz[o] *= 1 - c.ckk; if (std::fabs(ckz[o]) < 1e-6) ckp[o] = -1; } ckh[o] += c.ckhk * (ckz[o] - ckh[o]); ckv = ckz[o] - ckh[o]; }
      double amp = c.lvi * .5; const double own = senP[sl_] + (senV[sl_] - senP[sl_]) * t;
      amp *= sg(sl_, eo[sl_] ? own : own * evS[sl_]);
      if (eo[sl_]) amp *= velg;
      if (sil[o]) { outL[sl_] = 0; outR[sl_] = 0; } else { outL[sl_] = sumL * amp + ckv * c.lvi * .5; outR[sl_] = sumR * amp + ckv * c.lvi * .5; } last[sl_] = (sumL + sumR) * .5; // the attack click starts with the note: level only, not shaped by the amp envelope's attack
    }
    // sub
    if (pv[I.sub]) {
      const double dt1 = P.sf; subph += dt1; if (subph >= 1) subph -= 1;
      const int w = (int)pv[I.sw]; const double th = P.th, fmv = P.sfm * last[0] * .3, pwv = w == 2 ? .5 : P.spw;
      const double s1_ = subWave(w, std::fmod(subph + P.sph + fmv + 4, 1.0), dt1, pwv); double sL = s1_, sR = s1_;
      if (th > 0.001) { subph2 += P.sf2; if (subph2 >= 1) subph2 -= 1; subph3 += P.sf3; if (subph3 >= 1) subph3 -= 1;
        const double g = th * .7, nm = 1 / (1 + g); sL = (s1_ + g * subWave(w, std::fmod(subph2 + P.sph + fmv + 4, 1.0), P.sf2, pwv)) * nm; sR = (s1_ + g * subWave(w, std::fmod(subph3 + P.sph + fmv + 4, 1.0), P.sf3, pwv)) * nm; }
      if (P.sdr > 0.001) { const double k = 1 + P.sdr * 6, nk = 1 / std::tanh(k); sL = std::tanh(sL * k) * nk; sR = std::tanh(sR * k) * nk; }
      const double own = senP[3] + (senV[3] - senP[3]) * t; const double amp = P.sl * sc * .7 * (eo[3] ? own * velg : sg(3, own * evS[3]));
      const double pn = P.spn, gl_ = pn > 0 ? 1 - pn : 1, gr_ = pn < 0 ? 1 + pn : 1;
      outL[3] = sL * amp * gl_; outR[3] = sR * amp * gr_; last[3] = (sL + sR) * .5;
    }
    if (pv[I.nz]) {
      const int nt = (int)pv[I.nt]; double xl = nzGen(nzS[0], nt, P, sr), xr = xl;
      if (P.nw > 0.001) { const double x2 = nzGen(nzS[1], nt, P, sr); xr = xl * (1 - P.nw) + x2 * P.nw; }
      if (punch > 0) { const double pk = std::sin(kTau * punch * 40) * pv[I.pk] * punch * 1.5; xl += pk; xr += pk; punch = std::max(0.0, punch - 1 / (sr * .012)); }
      const double own = senP[4] + (senV[4] - senP[4]) * t; const double amp = P.nl * .5 * (eo[4] ? own * velg : sg(4, own * evS[4]));
      const double pn = P.npn, gl_ = pn > 0 ? 1 - pn : 1, gr_ = pn < 0 ? 1 + pn : 1;
      outL[4] = xl * amp * gl_; outR[4] = xr * amp * gr_; last[4] = (xl + xr) * .5;
    }
    // filters and routing
    double kg = 1; if (kfd) { kf = std::max(0.0, kf - kfd); kg = kf * kf; }
    if (pchA > 0) kg *= 1 + pchA * pke; pke *= pkd; // Punch
    for (int s = 0; s < 8; s++) {
      if (srcIdle[s]) continue;
      double l = outL[s], r = outR[s];
      if (l == 0 && r == 0 && s >= 3) continue;
      const int rr = rt[s];
      if (rr != 0) {
        VFilt& f1 = flt[s][0]; VFilt& f2 = flt[s][1];
        const int r12 = rr < 4 ? rr : rr - 4; // route: 1 F1, 2 F2, 3 F1+F2, 4 F3, 5 F1+F3, 6 F2+F3, 7 F1+F2+F3
        if (r12 == 1) { f1.proc(l, r, out); l = sat(out[0], s * 8); r = sat(out[1], s * 8 + 4); }
        else if (r12 == 2) { f2.proc(l, r, out); l = out[0]; r = out[1]; }
        else if (r12 == 3 && serial_) { f1.proc(l, r, out); const double a = sat(out[0], s * 8), b = sat(out[1], s * 8 + 4); f2.proc(a, b, o2); l = o2[0] + (a - o2[0]) * bs; r = o2[1] + (b - o2[1]) * bs; }
        else if (r12 == 3) { f1.proc(l, r, out); const double a = sat(out[0], s * 8), b = sat(out[1], s * 8 + 4); f2.proc(l, r, out); l = a * bg1 + out[0] * bg2; r = b * bg1 + out[1] * bg2; }
        if (rr >= 4) { flt[s][2].proc(l, r, out); l = out[0]; r = out[1]; } // filter 3 last
      }
      if (!srcAct[s]) { const double a = std::fabs(l) + std::fabs(r); if (a > qpk[s]) qpk[s] = a; }
      Track& T = E.tk[TKOF[s]]; T.l[i] += (float)(l * kg * pgL); T.r[i] += (float)(r * kg * pgR);
    }
  }
  for (int s = 0; s < 8; s++) if (!srcAct[s] && !srcIdle[s] && qpk[s] < 1e-7) { srcIdle[s] = true; flt[s][0].reset(); flt[s][1].reset(); flt[s][2].reset(); }
}
} // namespace whisker
