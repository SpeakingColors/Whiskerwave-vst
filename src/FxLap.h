// FX: LapCat 2A Opto. Wraps the Studio 87 LapCat2A core (LapCat2A.h, same maths as the LapCat2A plugin); JS twin FxLapCat in dsp3h.js.
// The core runs fully wet; the rack's Mix blends with the dry signal delayed by the core's 30 samples (alignDry).
#pragma once
#include "Fx.h"
#include "LapCat2A.h"
namespace whisker {
struct FxLapCatI : FxInst {
  lap::Core core; double sr0 = 0; bool first = true; float ad[2][lap::kLatency] = {}; int aw = 0;
  FxLapCatI() { hasGr = true; nvb = 2; }
  void proc(float* L, float* R, int n, const FxPar& P, const FxNode&, int) override {
    namespace q = fxp::lapcat;
    if (E->sr != sr0) { sr0 = E->sr; core.prepare(sr0); first = true; }
    lap::Params p; p.peak = (float) P(q::p_peak); p.gain = (float) P(q::p_gain); p.limit = (float) P(q::p_mode); p.emph = (float) P(q::p_emph);
    p.mix = 100.f; p.link = P.ix(q::p_link) == 1; p.hq = P.ix(q::p_quality) == 1;
    core.setParams(p); if (first) { core.snap(); first = false; }
    core.process(L, R, n);
    gr = -core.grPeak(); vb[0] = (float) core.grPeak(); vb[1] = (float) core.threshold();
  }
  void alignDry(float* L, float* R, int n) override { for (int i = 0; i < n; i++) { const float l = L[i], r = R[i]; L[i] = ad[0][aw]; R[i] = ad[1][aw]; ad[0][aw] = l; ad[1][aw] = r; aw = (aw + 1) % lap::kLatency; } }
};
} // namespace whisker
