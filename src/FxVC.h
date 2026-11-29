// Purrr Voice Channel module: the engine of our Purrr Voice Channel plugin (src/purrvc/VoiceDsp.h, copied unchanged), driven by the module's knobs. Same mapping as FxPurrVC in the mockup (dsp3i.js).
#pragma once
#include "Fx.h"
#include "purrvc/VoiceDsp.h"
namespace whisker {
struct FxPurrVCI : FxInst {
  std::unique_ptr<purrvc::VoiceDsp> d; std::vector<float> oL, oR; double ei = 0, eo = 0, ag = 1; bool started = false;
  void prepare(double sr) override { d = std::make_unique<purrvc::VoiceDsp>(sr); oL.assign(8192, 0.f); oR.assign(8192, 0.f); }
  void reset() override { if (d) d->prepare(E->sr); }
  void proc(float* L, float* R, int n, const FxPar& P, const FxNode&, int) override {
    namespace q = fxp::purrvc; if (!d) return; auto& T = d->T;
    T = purrvc::Params(); T.gpos = 20; T.tcol = 50; T.tvoice = 100; T.tvar = 30; T.lim = false; T.schp = 80; T.ethr = -80; T.eatt = 1; T.ekhp = 80; T.ratio = 1; // the module's base settings (VC_BASE in the mockup)
    T.tube = std::clamp(P.ix(q::p_tube), 0, purrvc::kNumTubes - 1); T.gpos = P(q::p_gain); T.tcol = P(q::p_colour); T.tvoice = P(q::p_voicing); T.tvar = P(q::p_variation); T.tvoltHigh = P.ix(q::p_volt) == 1;
    T.lg = P(q::p_low); T.m1g = P(q::p_lmid); T.m2g = P(q::p_hmid); T.hg = P(q::p_high); T.thr = P(q::p_thr); T.ratio = P(q::p_ratio); const bool match = P.ix(q::p_match) == 1; T.out = P(q::p_out) - (match ? 0.0 : .6 * P(q::p_gain));
    if ((int)oL.size() < n) return; d->process(L, R, oL.data(), oR.data(), n); if (!match) { std::copy(oL.begin(), oL.begin() + n, L); std::copy(oR.begin(), oR.begin() + n, R); return; }
    if (!started) { started = true; ag = std::pow(10.0, -.03 * P(q::p_gain)); } // start near the right level so the first note is not loud
    const double k = 1 - std::exp(-1 / (E->sr * .3)); // level match: the output follows the input loudness (slow RMS)
    for (int i = 0; i < n; i++) { ei += k * (((double)L[i] * L[i] + (double)R[i] * R[i]) * .5 - ei); eo += k * (((double)oL[i] * oL[i] + (double)oR[i] * oR[i]) * .5 - eo);
      const double tg = eo > 1e-9 ? std::min(4.0, std::max(.25, std::sqrt((ei + 1e-9) / eo))) : 1.0; ag += (tg - ag) * .0005; L[i] = (float)(oL[i] * ag); R[i] = (float)(oR[i] * ag); }
  }
};
}
