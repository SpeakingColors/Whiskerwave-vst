// Engine: voices, mono/legato/poly, arp, global LFOs, tracks, buses and master limiter (port of Engine in dsp3d.js).
// Audio thread only; the processor feeds it through Engine::noteOn/noteOff/setSmooth and friends.
#pragma once
#include <atomic>
#include "Voice.h"
#include "Limiter.h"
#include <memory>
namespace whisker {
// step sequencer: up to 64 steps (on, velocity, semitones, ratchet) plus 4 lanes of values 0..1 that are modulation sources (Seq lane 1 to 4)
struct ArpSeq { int len = 16; double on[64], vel[64], semi[64], rat[64], lane[4][64]; ArpSeq() { for (int i = 0; i < 64; i++) { on[i] = 1; vel[i] = 1; semi[i] = 0; rat[i] = 1; for (auto& l : lane) l[i] = 0; } } };
// arp rhythms over 16 steps (same table as the mockup) and the extra note orders
inline const char* const kArpRhy[19] = {"1111111111111111", "1010101010101010", "0101010101010101", "1001001001001001", "1001001001001000", "1001001010010010", "1001001000101000", "0010100010010010", "1011101110111011", "1101110111011101", "1110111011101110", "1011011010110110", "1101101101101101", "1100110011001100", "0111011101110111", "1111000011110000", "1000100010001000", "1010010100101001", "0110011001100110"};
inline int arpRhy(int r, int64_t i) { i &= 15; if (r <= 0) return 1; if (r < 19) return kArpRhy[r][i] == '1' ? 1 : 0; static const int K[5] = {5, 7, 9, 11, 13}; const int k = K[std::min(4, r - 19)]; return (i * k) % 16 < k ? 1 : 0; }
inline int arpIdx(int mode, int64_t idx, int len) {
  if (len <= 1) return 0; if (mode == 6) { const int per = 2 * len; const int p = (int)(idx % per); return p < len ? p : per - 1 - p; }
  if (mode == 7 || mode == 8) { int p = (int)(idx % len); if (mode == 8) p = len - 1 - p; return p % 2 == 0 ? p / 2 : len - 1 - (p - 1) / 2; }
  if (mode == 10 || mode == 11) { const int p = (int)(idx % (2 * (len - 1))); if (mode == 10) return p % 2 == 0 ? 0 : 1 + (p - 1) / 2; return p % 2 == 0 ? len - 1 : (p - 1) / 2; }
  return (int)(idx % len); }
using ChainFn = void (*)(void* ctx, int chain, float* L, float* R, int n, int depth);

// the built-in test beat for the audio input: a kick on each beat and a short hat between (same maths as the mockup)
inline double testBeat(double b, double spb) { const double t = (b - std::floor(b)) * spb, b2 = b + .5, t2 = (b2 - std::floor(b2)) * spb; return std::sin(2 * kPi * (50 * t + 6 * (1 - std::exp(-25 * t)))) * std::exp(-6 * t) * .8 + std::sin(2 * kPi * 3000 * t2) * std::exp(-60 * t2) * .3; }
class Engine {
public:
  Shared S; std::unique_ptr<Voice> voices[kMaxVoices];
  std::atomic<int> nv { kStartVoices }; struct VRange { std::unique_ptr<Voice>* b; std::unique_ptr<Voice>* e; std::unique_ptr<Voice>* begin() const { return b; } std::unique_ptr<Voice>* end() const { return e; } };
  VRange vs() { return { voices, voices + nv.load(std::memory_order_acquire) }; }
  // message thread only: make more voices before the audio thread may use them
  void ensureVoices(int n) { n = std::min(kMaxVoices, n); const int have = nv.load(); if (n <= have) return; for (int i = have; i < n; i++) { voices[i] = std::make_unique<Voice>(S, i); voices[i]->ks = 1 - std::exp(-1 / (S.sr * .00035)); } nv.store(n, std::memory_order_release); }
  Lfo glfo[4]; ArpSeq seq;
  double beat = 0; int64_t clk = 0; int nHeldDown = 0;
  struct Note { int n; double v; };
  Note held[64]; int nHeld = 0; Note mstack[64]; int nMstack = 0;
  struct Ev { double t; int on; int n; double v; };
  Ev evq[256]; int nEv = 0;
  struct OutEv { int n; bool on; double v; int pos; }; OutEv outEv[512]; int nOut = 0, blkPos = 0, outBase = 0; // arp notes as they fire, for MIDI out (pos: sample in the process() call)
  int64_t nextStepI = 0; double nextStep = 0; int64_t si = 0; bool arpWas = false;
  double lastVel = .6, lastKey = .5, lastRnd = 0, lastNote = 60, curPitch = 60;
  struct Sm { int k = -1; double n = 0, d = 0, v = 0; int left = 0; }; Sm psm[64];
  float ml[kBlock], mr[kBlock]; Track aux[2], mst, fxo;
  struct Meter { double l = 0, r = 0; }; Meter meter[12]; double limGR = 0; // meters: t0..t7 (A, B, C, Sub, D, E, F, Noise), x1, x2, fx, mst
  float scope[2048] = {}, scL[2048] = {}, scR[2048] = {}; int sp = 0; // scope = mid for the spectrum; scL and scR for the oscilloscope
  double bgL[12] = {}, bgR[12] = {}; bool bgInit[12] = {}; double wdP[12] = {}; bool wdInit[12] = {};
  std::unique_ptr<LookLim> mlim; std::unique_ptr<ClickBank> clickBank;
  ChainFn chainFn = nullptr; void* chainCtx = nullptr; void (*preFn)(void*) = nullptr; int curM = 32; // samples in the block being processed
  double wheelT = 0, bendT = 0, atT = 0; double rvT[2] = {0, 0}; int qStep = 0; // rvT: roll lanes A and B, set by the piano roll player

  SpProg spDef[6]; // the default words ("hello world") until the plugin sets its own
  explicit Engine(double sr) { S.sr = sr; for (int o = 0; o < 6; ++o) { spDef[o] = spCompile("hello world"); S.sp[o] = &spDef[o]; } for (int i = 0; i < kStartVoices; i++) voices[i] = std::make_unique<Voice>(S, i); mlim = std::make_unique<LookLim>(sr); clickBank = makeClicks(sr); S.clicks = clickBank.get(); }
  void setSampleRate(double sr) { S.sr = sr; for (auto& v : vs()) v->ks = 1 - std::exp(-1 / (sr * .00035)); mlim = std::make_unique<LookLim>(sr); }
  const Idx& I() const { return idx(); }
  double pv(int k) const { return S.pv[k]; }
  int gmN = 0, gmK[64] = {}; double gmV[64] = {}; // matrix modulation of mixer and master values, set each block by the FX host
  double pvm(int k) const { for (int j = 0; j < gmN; j++) if (gmK[j] == k) return fromNorm(k, S.bn[k] + gmV[j]); return S.pv[k]; }
  void setParam(int k, double v) { S.setParam(k, v); }
  void setSmooth(int k, double v) {
    const ParamSpec& p = kParams[k];
    if (p.kind == PK::List || p.kind == PK::Int) { for (auto& m : psm) if (m.k == k) m.k = -1; setParam(k, v); return; }
    const double n0 = S.bn[k], n1 = toNorm(k, v); const int steps = std::max(1, (int)std::lround(S.sr * .015 / kBlock));
    if (std::fabs(n1 - n0) < 1e-9) { setParam(k, v); for (auto& m : psm) if (m.k == k) m.k = -1; return; }
    Sm* slot = nullptr; for (auto& m : psm) if (m.k == k) { slot = &m; break; } if (!slot) for (auto& m : psm) if (m.k < 0) { slot = &m; break; }
    if (!slot) { setParam(k, v); return; }
    slot->k = k; slot->n = n1; slot->d = (n1 - n0) / steps; slot->left = steps; slot->v = v;
  }
  // ---- voices
  Voice* alloc(int poly) {
    int live = 0; for (auto& v : vs()) if (v->active && !v->kfd) live++;
    auto freeV = [&]() -> Voice* { for (auto& v : vs()) if (!v->active) return v.get(); return nullptr; };
    if (live < poly) { if (Voice* f = freeV()) return f; }
    Voice* best = nullptr;
    for (auto& v : vs()) { if (!v->active || v->kfd) continue; if (!v->gate && (!best || v->serial < best->serial)) best = v.get(); }
    if (!best) for (auto& v : vs()) { if (!v->active || v->kfd) continue; if (!best || v->serial < best->serial) best = v.get(); }
    if (best) best->fadeKill(6);
    if (Voice* f = freeV()) return f;
    Voice* o = nullptr; for (auto& v : vs()) if (v->kfd && (!o || v->kf < o->kf)) o = v.get();
    if (o) { o->kill(); return o; }
    if (best) { best->kill(); return best; }
    return voices[0].get();
  }
  void trigger(int note, double vel) {
    const Idx& ix = I(); const int mode = (int)pv(ix.vmode);
    lastVel = vel; lastKey = clampd((note - 36) / 60.0, 0, 1); lastNote = note; lastRnd = gRng.bi();
    if (mode == 0) {
      for (auto& x : vs()) if (x->active && !x->kfd && x->note == note) { x->fadeKill(x->gate ? 6 : 40); x->gate = false; } // same note again: the old one (held or ringing out) fades, so repeated notes do not pile up
      const int k = std::max(1, std::min(16, (int)std::lround(pv(ix.stk)))); const int ser = S.serial;
      for (int j = 0; j < k; j++) { Voice* v = alloc(std::min(256, (int)pv(ix.poly) * k)); if (v->active) v->kill(); S.hasGlide = false; // a stack of whole voices per note
        stackSet(*v, j, k, ser); v->start(note, vel, true); v->cClk = clk; }
      if (ix.cinv >= 0 && (int)pv(ix.cinv) > 0) applyCinv();
    } else {
      const int k = std::max(1, std::min({16, (int)std::lround(pv(ix.stk)), nv.load()})); Voice* v = voices[0].get(); const bool leg = mode == 2 && v->active && v->gate;
      S.hasGlide = v->active; S.glideFrom = v->noteCur; const int ser = S.serial;
      for (int j = k; j < 16 && j < nv.load(); j++) { Voice* w = voices[j].get(); if (w->active && !w->kfd) w->fadeKill(6); } // mono and legato stack too: voices 1 to k-1 follow voice 0
      for (int j = 0; j < k; j++) { Voice* w = voices[j].get(); stackSet(*w, j, k, ser); if (j > 0 && !leg && w->active) w->kill(); if (j > 0) w->noteCur = v->active ? v->noteCur : note; }
      int jj = 0; for (int i = 0; i < nMstack; i++) if (mstack[i].n != note) mstack[jj++] = mstack[i]; nMstack = jj; if (nMstack < 64) mstack[nMstack++] = {note, vel};
      for (int j = k - 1; j >= 0; j--) { Voice* w = voices[j].get(); w->start(note, vel, !(leg && w->active && w->gate)); }
    }
  }
  // voice stack: same maths as stackSet() in the mockup (dsp3d.js): intervals, detune curve, alternating pan, vintage offsets from a hash of the voice and the note count
  static double shash(double a, double b) { const double x = std::sin(a * 12.9898 + b * 78.233) * 43758.5453; return x - std::floor(x); }
  void stackSet(Voice& v, int j, int k, int ser) {
    static const int IV[11][5] = {{0}, {0, 12}, {0, 7}, {0, 12, 7, 19}, {0, -12}, {0, 12, 24, 36}, {0, 7, 12, 19, 24}, {0, -12, 12}, {0, 7, -12}, {0, 5, 12, 17}, {0, 12, -12, 24}};
    static const int IN[11] = {1, 2, 2, 4, 2, 4, 5, 3, 3, 4, 4};
    const Idx& ix = I(); const int si = std::clamp((int)pv(ix.stki), 0, 10); const double sd = pv(ix.stkd), sw = pv(ix.stkw), vin = pv(ix.stkv);
    const double u = k > 1 ? (double)j / (k - 1) * 2 - 1 : 0, cu = (u > 0 ? 1 : u < 0 ? -1 : 0) * std::pow(std::fabs(u), .8);
    const double r1 = shash(j + 1, ser) * 2 - 1, r2 = shash(j + 7, ser) * 2 - 1, r3 = shash(j + 13, ser) * 2 - 1;
    const double p = clampd(cu * sw * (j % 2 ? -1 : 1) + r3 * vin * .25, -1, 1), g = std::pow((double)k, -.35) * std::pow(10.0, r2 * vin * 1.5 / 20); // more voices = louder and thicker, not quieter
    v.sc = j == (k >> 1) ? 1 / g : 0; // sub and attack sounds: one stacked voice plays them, at the level of an unstacked note
    v.stkOff = cu * sd / 100 + IV[si][j % IN[si]] + r1 * vin * .15; v.cOct = 0; v.pgL = g * (p > 0 ? 1 - p : 1); v.pgR = g * (p < 0 ? 1 + p : 1);
    const double dr = k > 1 ? pv(ix.stkdr) : 0; v.drA = dr * .12; v.drR = .12 + .55 * shash(j + 19, ser); v.drP = shash(j + 23, ser); v.stkT = 0; // drift per stacked voice
  }
  // chord invert (same as cinvOct / applyCinv in the mockup): the chord = keys held now; only notes started in the last 30 ms move
  static int cinvOct(int c, int r) { static const int SH[4][3] = {{1, 2, 3}, {2, 1, 3}, {3, 1, 2}, {1, 3, 2}}; if (c <= 0) return 0; if (c <= 7) return r < c ? 1 : 0; if (c <= 14) return r < c - 7 ? 2 : 1; const int i = r + 1;
    if (c <= 18) return (i % 2 == 0 && i / 2 <= c - 14) ? 1 : 0; if (c <= 22) return (i % 2 == 1 && (i + 1) / 2 <= c - 18) ? 1 : 0; return r == 0 ? 0 : SH[(c - 23) & 3][(r - 1) % 3]; }
  void applyCinv() {
    const int c = (int)pv(I().cinv); const double win = .03 * S.sr; int keys[256]; int nk = 0;
    for (auto& v : vs()) if (v->active && v->gate && !v->kfd) { bool f = false; for (int q = 0; q < nk; q++) if (keys[q] == v->note) f = true; if (!f && nk < 256) keys[nk++] = v->note; }
    std::sort(keys, keys + nk);
    for (auto& v : vs()) if (v->active && v->gate && !v->kfd && (double)(clk - v->cClk) <= win) { int r = 0; while (r < nk && keys[r] != v->note) r++; const int o = cinvOct(c, r); v->stkOff += 12 * (o - v->cOct); v->cOct = o; }
  }
  void untrigger(int note) {
    const Idx& ix = I();
    if ((int)pv(ix.vmode) == 0) { for (auto& v : vs()) if (v->active && v->gate && v->note == note) v->release(); return; }
    int j = 0; for (int i = 0; i < nMstack; i++) if (mstack[i].n != note) mstack[j++] = mstack[i]; nMstack = j;
    Voice* v = voices[0].get(); if (!v->active || !v->gate || v->note != note) return;
    const int k = std::max(1, std::min({16, (int)std::lround(pv(ix.stk)), nv.load()}));
    if (nMstack) { const Note b = mstack[nMstack - 1]; S.hasGlide = true; S.glideFrom = v->noteCur; for (int j = k - 1; j >= 0; j--) voices[j]->start(b.n, b.v, (int)pv(ix.vmode) == 1); } else for (int j = 0; j < k; j++) { Voice* w = voices[j].get(); if (w->active && w->gate) w->release(); }
  }
  void noteOn(int note, double vel = .8) {
    const Idx& ix = I();
    if (pv(ix.arpOn) != 0) {
      if (pv(ix.arpHold) != 0 && nHeldDown == 0) nHeld = 0; nHeldDown++;
      int j = 0; for (int i = 0; i < nHeld; i++) if (held[i].n != note) held[j++] = held[i]; nHeld = j; if (nHeld < 64) held[nHeld++] = {note, vel}; return;
    }
    trigger(note, vel);
  }
  void noteOff(int note) {
    const Idx& ix = I();
    if (pv(ix.arpOn) != 0) { nHeldDown = std::max(0, nHeldDown - 1); if (pv(ix.arpHold) == 0) { int j = 0; for (int i = 0; i < nHeld; i++) if (held[i].n != note) held[j++] = held[i]; nHeld = j; } return; }
    untrigger(note);
  }
  int uiStep() const { return arpWas ? (int)(si % std::max(1, seq.len)) : -1; }
  void panic() { for (auto& v : vs()) v->kill(); nHeld = 0; nMstack = 0; nEv = 0; nHeldDown = 0; }
  // ---- arp
  double apT = 0, avT = 0; // Arp step and Arp accent targets
  void tickArp(double bb) {
    const Idx& ix = I(); static const double DIV[6] = {1, .5, .25, .125, 1.0 / 3, 1.0 / 6}; const double div = DIV[(int)pv(ix.arpRate) % 6]; const double end = beat + bb;
    if (!arpWas) { arpWas = true; si = (int64_t)std::ceil(beat / div); nextStep = si * div; }
    while (nextStep < end) {
      const double t = nextStep;
      Note list[256]; int ln = 0; { Note base[64]; int bn = nHeld; for (int i = 0; i < nHeld; i++) base[i] = held[i];
        if ((int)pv(ix.arpMode) == 9) std::stable_sort(base, base + bn, [](const Note& a, const Note& b) { return a.v > b.v || (a.v == b.v && a.n < b.n); }); else if ((int)pv(ix.arpMode) != 4) std::sort(base, base + bn, [](const Note& a, const Note& b) { return a.n < b.n; });
        const int oc = std::max(1, (int)pv(ix.arpOct)); for (int o = 0; o < oc; o++) for (int i = 0; i < bn && ln < 256; i++) list[ln++] = {base[i].n + 12 * o, base[i].v}; }
      if (ln) {
        const int L = seq.len, i = (int)(si % L), mode = (int)pv(ix.arpMode), ty = ix.arpType >= 0 ? (int)pv(ix.arpType) : 2; // Plays: 0 Arp (grid ignored), 1 Sequencer (grid from the lowest key), 2 Both
        const bool son = (ty == 0 ? true : seq.on[i] != 0) && (ix.arpRhy < 0 || arpRhy((int)pv(ix.arpRhy), si) != 0); const double svel = ty == 0 ? 1 : seq.vel[i], ssemi = ty == 0 ? 0 : seq.semi[i], srat = ty == 0 ? 1 : (seq.rat[i] ? seq.rat[i] : 1); apT = (double)(si % 16) / 15; avT = 0;
        if (son) {
          const double swing = (si % 2) ? pv(ix.arpSwing) * div : 0; Note notes[256]; int nn = 0;
          if (ty == 1) { Note lo = list[0]; for (int k = 1; k < ln; k++) if (list[k].n < lo.n) lo = list[k]; notes[nn++] = lo; }
          else if (mode == 5) { for (int k = 0; k < ln; k++) notes[nn++] = list[k]; }
          else { int idxn = (int)(si % ln);
            if (mode == 0 || mode == 4) idxn = (int)(si % ln); else if (mode == 1) idxn = ln - 1 - (int)(si % ln);
            else if (mode == 2) { const int per = std::max(1, 2 * ln - 2), p = (int)(si % per); idxn = p < ln ? p : per - p; } else if (mode == 3) idxn = (int)std::floor(gRng.next() * ln); else idxn = arpIdx(mode, si, ln);
            notes[nn++] = list[idxn]; }
          if (nn > 0) avT = clampd(notes[0].v * svel, .05, 1);
          const double r = srat; const double sub = div / r, gl_ = sub * pv(ix.arpGate);
          for (int k = 0; k < (int)r; k++) for (int q = 0; q < nn; q++) {
            const int nnn = notes[q].n + (int)ssemi; const double v = clampd(notes[q].v * svel, .05, 1), t0 = t + swing + k * sub;
            if (nEv < 254) { evq[nEv++] = {t0, 1, nnn, v}; evq[nEv++] = {t0 + gl_, 0, nnn, 0}; }
          }
        }
      }
      si++; nextStep = si * div;
    }
    std::stable_sort(evq, evq + nEv, [](const Ev& a, const Ev& b) { return a.t < b.t; });
    int k = 0; while (k < nEv && evq[k].t < end) { if (evq[k].on) trigger(evq[k].n, evq[k].v); else untrigger(evq[k].n); if (nOut < 512) outEv[nOut++] = {evq[k].n, evq[k].on != 0, evq[k].v, outBase + blkPos}; k++; }
    for (int i = k; i < nEv; i++) evq[i - k] = evq[i]; nEv -= k;
  }
  // ---- blocks
  void block(int m) {
    const Idx& ix = I(); const double sr = S.sr, dt = m / sr, bpm = pv(ix.bpm), bb = m * bpm / 60 / sr;
    { const double g = std::pow(10.0, (ix.infGain >= 0 ? pv(ix.infGain) : 0) / 20), ka = 1 - std::exp(-1 / ((ix.infAtt >= 0 ? pv(ix.infAtt) : 10) * .001 * sr)), kr = 1 - std::exp(-1 / ((ix.infRel >= 0 ? pv(ix.infRel) : 200) * .001 * sr)); double e = infE; const bool tb = ix.infSrc >= 0 && (int) pv(ix.infSrc) == 1; const double spb = 60 / std::max(20.0, bpm); /* Input follower and the input signal for this block */
      for (int i = 0; i < m; i++) { const double x = tb ? testBeat(beat + i / sr / spb, spb) * g : inL ? (inL[blkPos + i] + (inR ? inR[blkPos + i] : inL[blkPos + i])) * .5 * g : 0; inMb[i] = (float) x; const double a = std::fabs(x); e += (a - e) * (a > e ? ka : kr); } infE = e; S.inf = std::min(1.0, e); S.inM = inMb; }
    for (auto& q : psm) { if (q.k < 0) continue; if (--q.left <= 0) { setParam(q.k, q.v); q.k = -1; } else { const double nn = S.bn[q.k] + q.d; S.bn[q.k] = nn; S.pv[q.k] = fromNorm(q.k, nn); } }
    { const double kk = 1 - std::exp(-dt / .008); S.wheel += (wheelT - S.wheel) * kk; S.bend += (bendT - S.bend) * kk; S.at += (atT - S.at) * kk; }
    { static const double DIVQ[6] = {1, .5, .25, .125, 1.0 / 3, 1.0 / 6}; const double dq = DIVQ[std::clamp((int)pv(I().arpRate), 0, 5)]; const int L = std::max(1, std::min(64, seq.len)); int st = (int)(((int64_t)std::floor(beat / dq)) % L); if (st < 0) st += L; qStep = st; // sequencer lanes: one value per step at the arp rate, always running with the tempo; 5 ms glide so steps never click
      const double kk = 1 - std::exp(-dt / .005); for (int k = 0; k < 4; k++) S.qv[k] += (seq.lane[k][st] - S.qv[k]) * kk; for (int k = 0; k < 2; k++) S.rv[k] += (rvT[k] - S.rv[k]) * kk; if (pv(I().arpOn) == 0) { apT = 0; avT = 0; } S.ap += (apT - S.ap) * kk; S.av += (avT - S.av) * kk; } /* Arp step and Arp accent (arp to matrix) */
    if (pv(ix.arpOn) != 0) tickArp(bb);
    else if (arpWas) { arpWas = false; for (int i = 0; i < nEv; i++) if (!evq[i].on) { untrigger(evq[i].n); if (nOut < 512) outEv[nOut++] = {evq[i].n, false, 0, outBase + blkPos}; } nEv = 0; for (auto& v : vs()) if (v->active && v->gate) v->release(); nHeld = 0; nHeldDown = 0; }
    for (int i = 0; i < 4; i++) { const LfoIdx& x = ix.lfo[i]; const int sy = (int)pv(x.sync); const double rate = sy > 0 ? bpm / 60 / kSyncDiv[sy] : pv(x.rate);
      S.gl[i] = glfo[i].tick(dt, rate, (int)pv(x.shape), pv(x.sm), pv(x.fade), S.custom[i], S.customN[i]); }
    { const Voice* b = nullptr; for (auto& v : vs()) if (v->active && !v->kfd && (!b || v->serial > b->serial)) b = v.get(); curPitch = (b ? b->noteCur : lastNote) + S.bend * pv(ix.bendr); } // pitch of the newest voice, for the Autotune and Vocoder FX
    curM = m; if (preFn) preFn(chainCtx);
    for (int t = 0; t < kNTk; t++) { std::fill(S.tk[t].l, S.tk[t].l + m, 0.f); std::fill(S.tk[t].r, S.tk[t].r + m, 0.f); }
    { bool g = false; for (auto& v : vs()) if (v->active && v->gate) { g = true; break; } S.spIdle = g ? 0 : S.spIdle + m; } // Speech restart after a pause
    for (auto& v : vs()) if (v->active) { if (v->control(m)) v->render(m); }
    mixdown(m); beat += bb; clk += m; S.clk = (double) clk; // the voices read the engine clock (texture noises)
  }
  void swapW(int b, double v, double& p) { if (!wdInit[b]) { wdP[b] = v; wdInit[b] = true; } p = wdP[b]; wdP[b] = v; } // width of a channel, ramped over the block
  static void widen(double& l, double& r, double wd) { if (wd != 1) { const double md = (l + r) * .5, sd = (l - r) * .5 * wd; l = md + sd; r = md - sd; } }
  void swapG(int b, double tl, double tr, double& pl, double& pr) { if (!bgInit[b]) { bgL[b] = tl; bgR[b] = tr; bgInit[b] = true; } pl = bgL[b]; pr = bgR[b]; bgL[b] = tl; bgR[b] = tr; }
  void peak(int b, const float* L, const float* R, int m) { double pl = 0, pr = 0; for (int i = 0; i < m; i++) { pl = std::max(pl, (double)std::fabs(L[i])); pr = std::max(pr, (double)std::fabs(R[i])); } meter[b].l = std::max(meter[b].l * .92, pl); meter[b].r = std::max(meter[b].r * .92, pr); }
  void runChain(int c, float* L, float* R, int m) { if (chainFn) chainFn(chainCtx, c, L, R, m, 0); }
  void mixdown(int m) {
    const Idx& ix = I();
    std::fill(mst.l, mst.l + m, 0.f); std::fill(mst.r, mst.r + m, 0.f); std::fill(fxo.l, fxo.l + m, 0.f); std::fill(fxo.r, fxo.r + m, 0.f);
    for (auto& a : aux) { std::fill(a.l, a.l + m, 0.f); std::fill(a.r, a.r + m, 0.f); }
    auto gains = [&](int vi, int pi, double& tl, double& tr) { const double v = pvm(vi), pn = pvm(pi), tv = v <= -59.9 ? 0 : dbv(v); tl = tv * std::cos((pn * .5 + .5) * kPi / 2) * 1.414; tr = tv * std::sin((pn * .5 + .5) * kPi / 2) * 1.414; };
    for (int t = 0; t < kNTk; t++) {
      Track& tk = S.tk[t]; runChain(t, tk.l, tk.r, m); double w0; const double w1 = pvm(ix.busWid[t]); swapW(t, w1, w0);
      const double s1 = pvm(ix.busS1[t]), s2 = pvm(ix.busS2[t]); double tl, tr, pl, pr; gains(ix.busVol[t], ix.busPan[t], tl, tr); swapG(t, tl, tr, pl, pr);
      int dest = (int)pv(ix.busDest[t]); Track* target = nullptr; if (dest >= 3) { const int tt = dest - 2; if (tt > t) target = &S.tk[tt]; else dest = 0; }
      Track& a1 = aux[0]; Track& a2 = aux[1];
      for (int i = 0; i < m; i++) {
        const double w = (i + 1.0) / m, gl_ = pl + (tl - pl) * w, gr_ = pr + (tr - pr) * w; double l = tk.l[i] * gl_, r = tk.r[i] * gr_; widen(l, r, w0 + (w1 - w0) * w); tk.l[i] = (float)l; tk.r[i] = (float)r;
        if (s1 > 0) { a1.l[i] += (float)(l * s1); a1.r[i] += (float)(r * s1); } if (s2 > 0) { a2.l[i] += (float)(l * s2); a2.r[i] += (float)(r * s2); }
        if (target) { target->l[i] += (float)l; target->r[i] += (float)r; } else if (dest == 1) { a1.l[i] += (float)l; a1.r[i] += (float)r; } else if (dest == 2) { a2.l[i] += (float)l; a2.r[i] += (float)r; } else { mst.l[i] += (float)l; mst.r[i] += (float)r; }
      }
      peak(t, tk.l, tk.r, m);
    }
    for (int x = 0; x < 2; x++) {
      Track& a = aux[x]; runChain(kNTk + x, a.l, a.r, m); double tl, tr, pl, pr; gains(ix.busVol[kNTk + x], ix.busPan[kNTk + x], tl, tr); swapG(kNTk + x, tl, tr, pl, pr); double w0; const double w1 = pvm(ix.busWid[kNTk + x]); swapW(kNTk + x, w1, w0);
      static const int x1dest = pidx("bus.x1.dest"), x2dest = pidx("bus.x2.dest"); const int xd = x == 0 ? (int)pv(x1dest) : ((int)pv(x2dest) == 1 ? 2 : 0);
      for (int i = 0; i < m; i++) { const double w = (i + 1.0) / m; double l = a.l[i] * (pl + (tl - pl) * w), r = a.r[i] * (pr + (tr - pr) * w); widen(l, r, w0 + (w1 - w0) * w); a.l[i] = (float)l; a.r[i] = (float)r;
        if (xd == 1) { aux[1].l[i] += (float)l; aux[1].r[i] += (float)r; } else if (xd == 2) { mst.l[i] += (float)l; mst.r[i] += (float)r; } else { fxo.l[i] += (float)l; fxo.r[i] += (float)r; } }
      peak(kNTk + x, a.l, a.r, m);
    }
    const bool fxDirect = (int)pv(ix.fxDest) == 1; // FX out on Direct: joins after the master chain and fader
    { double tl, tr, pl, pr; gains(ix.busVol[10], ix.busPan[10], tl, tr); swapG(10, tl, tr, pl, pr); double w0; const double w1 = pvm(ix.busWid[10]); swapW(10, w1, w0);
      for (int i = 0; i < m; i++) { const double w = (i + 1.0) / m; double l = fxo.l[i] * (pl + (tl - pl) * w), r = fxo.r[i] * (pr + (tr - pr) * w); widen(l, r, w0 + (w1 - w0) * w); fxo.l[i] = (float)l; fxo.r[i] = (float)r; if (!fxDirect) { mst.l[i] += (float)l; mst.r[i] += (float)r; } }
      peak(10, fxo.l, fxo.r, m); }
    runChain(kNTk + 2, mst.l, mst.r, m);
    { static const int mv = pidx("bus.mst.vol"), mp = pidx("bus.mst.pan"); double tv = pvm(mv) + pvm(ix.master), pn = pvm(mp); tv = tv <= -59.9 ? 0 : dbv(tv);
      const double tl = tv * std::cos((pn * .5 + .5) * kPi / 2) * 1.414, tr = tv * std::sin((pn * .5 + .5) * kPi / 2) * 1.414; double pl, pr; swapG(11, tl, tr, pl, pr); double w0; const double w1 = pvm(ix.busWid[11]); swapW(11, w1, w0);
      const bool lim = pv(ix.lim) != 0; const double ce = dbv(pv(ix.ceil));
      for (int i = 0; i < m; i++) { const double w = (i + 1.0) / m; double l = mst.l[i] * (pl + (tl - pl) * w), r = mst.r[i] * (pr + (tr - pr) * w); widen(l, r, w0 + (w1 - w0) * w); if (fxDirect) { l += fxo.l[i]; r += fxo.r[i]; } if (!(l > -40 && l < 40)) l = 0; if (!(r > -40 && r < 40)) r = 0; mst.l[i] = (float)l; mst.r[i] = (float)r; }
      if (lim) mlim->proc(mst.l, mst.r, m, ce, 140); limGR = mlim->gr;
      for (int i = 0; i < m; i++) { double l = mst.l[i], r = mst.r[i]; if (l > ce) l = ce; else if (l < -ce) l = -ce; if (r > ce) r = ce; else if (r < -ce) r = -ce;
        if (!lim) { if (l > 1) l = 1; else if (l < -1) l = -1; if (r > 1) r = 1; else if (r < -1) r = -1; }
        mst.l[i] = (float)l; mst.r[i] = (float)r; ml[i] = (float)l; mr[i] = (float)r; scope[sp] = (float)((l + r) * .5); scL[sp] = (float)l; scR[sp] = (float)r; sp = (sp + 1) & 2047; }
      peak(11, mst.l, mst.r, m); { const double pk = std::max(meter[11].l, meter[11].r); S.outLev = pk > 1e-6 ? std::min(1.0, std::max(0.0, (20 * std::log10(pk) + 48) / 48)) : 0; } } // Audio Out source
  }
  const float* inL = nullptr; const float* inR = nullptr; float inMb[kBlock] = {}; double infE = 0; // audio input (the track the plugin sits on)
  void setInput(const float* l, const float* r) { inL = l; inR = r; }
  void process(float* oL, float* oR, int n) { int pos = 0; while (pos < n) { const int m = std::min(kBlock, n - pos); blkPos = pos; block(m); for (int i = 0; i < m; i++) { oL[pos + i] = ml[i]; oR[pos + i] = mr[i]; } pos += m; } }
};
} // namespace whisker
