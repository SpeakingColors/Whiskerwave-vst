// Sample edits (same code as sampleEdit in the mockup, ui_smpedit.js). Edits are a list of short codes applied in order to the
// original sound, so they can be undone, saved with the patch and give the same result in the mockup and the plugin.
#pragma once
#include "Voice.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace whisker {

inline const char* const kSmpEditCodes[] = { "norm", "rev", "fi", "fo", "trim", "dc", "up3", "dn3" };
inline const char* const kSmpEditNames[] = { "Normalize", "Reverse", "Fade in", "Fade out", "Trim silence", "Remove DC offset", "Gain +3 dB", "Gain -3 dB" };
inline const char* const kSmpEditTips[] = {
    "Raises the sound so its loudest peak sits at -0.3 dB.",
    "Plays the sound backwards. Loop points are mirrored.",
    "Fades the first 10 ms in, to remove a click at the start.",
    "Fades the last 15 percent out (at most 300 ms), for a smooth end.",
    "Cuts the silence (below -60 dB of the peak) at the start and the end.",
    "Removes a constant offset, which can cause clicks and wastes headroom.",
    "Makes the sound 3 dB louder.",
    "Makes the sound 3 dB quieter." };
constexpr int kSmpEditCount = 8;

inline int smpEditIndex(const std::string& c) { for (int i = 0; i < kSmpEditCount; ++i) if (c == kSmpEditCodes[i]) return i; return -1; }

inline void smpEditZone(SZone& z, const std::string& op)
{
    auto& d = z.d; const int n = (int) d.size(); if (n == 0) return; std::vector<float>* sd = z.sd.size() == d.size() ? &z.sd : nullptr; // the side of a stereo sample: every edit treats it the same way (same as the mockup)
    auto both = [&](auto fn) { for (int i = 0; i < n; ++i) { fn(d[(size_t) i], i); if (sd) fn((*sd)[(size_t) i], i); } };
    if (op == "norm") { float pk = 0; for (int i = 0; i < n; ++i) pk = std::max(pk, sd ? std::max(std::fabs(d[(size_t) i] + (*sd)[(size_t) i]), std::fabs(d[(size_t) i] - (*sd)[(size_t) i])) : std::fabs(d[(size_t) i]));
        if (pk > 1e-6f) { const float g = (float) (std::pow(10.0, -.3 / 20) / pk); both([&](float& v, int) { v *= g; }); } }
    else if (op == "rev") { std::reverse(d.begin(), d.end()); if (sd) std::reverse(sd->begin(), sd->end()); if (z.le > z.ls) { const double ls = z.ls, le = z.le; z.ls = std::max(0.0, n - le); z.le = std::min((double) n, n - ls); } }
    else if (op == "fi") { const int m = std::min(n, (int) std::lround(z.sr * .01)); for (int i = 0; i < m; ++i) { const float g = (float) i / (float) m; d[(size_t) i] *= g; if (sd) (*sd)[(size_t) i] *= g; } }
    else if (op == "fo") { const int m = std::min({ n, (int) std::lround(z.sr * .3), std::max(1, (int) std::lround(n * .15)) }); for (int i = 0; i < m; ++i) { const float g = (float) i / (float) m; d[(size_t) (n - 1 - i)] *= g; if (sd) (*sd)[(size_t) (n - 1 - i)] *= g; } }
    else if (op == "trim") {
        float pk = 0; for (float v : d) pk = std::max(pk, std::fabs(v)); if (pk < 1e-6f) return; const float th = pk * .001f;
        int a = 0; while (a < n && std::fabs(d[(size_t) a]) < th) ++a; int b = n - 1; while (b > a && std::fabs(d[(size_t) b]) < th) --b;
        a = std::max(0, a - (int) std::lround(z.sr * .001)); b = std::min(n - 1, b + (int) std::lround(z.sr * .005)); if (a == 0 && b == n - 1) return;
        std::vector<float> o(d.begin() + a, d.begin() + b + 1); d.swap(o); if (sd) { std::vector<float> o2(sd->begin() + a, sd->begin() + b + 1); sd->swap(o2); } const int m = (int) d.size();
        if (z.le > z.ls) { z.ls = std::clamp(z.ls - a, 0.0, (double) m); z.le = std::clamp(z.le - a, 0.0, (double) m); if (z.le <= z.ls) { z.ls = 0; z.le = 0; } } }
    else if (op == "dc") { for (auto* x : { &d, sd }) { if (!x) continue; double s = 0; for (float v : *x) s += v; const float m = (float) (s / n); for (auto& v : *x) v -= m; } }
    else if (op == "up3" || op == "dn3") { const float g = (float) std::pow(10.0, (op == "up3" ? 3 : -3) / 20.0); both([&](float& v, int) { v *= g; }); }
}

// edits: codes separated by commas, oldest first. Returns a new sample built from the original.
inline Sample smpApplyEdits(const Sample& orig, const std::string& edits)
{
    Sample s = orig; if (edits.empty()) return s; size_t p = 0;
    while (p <= edits.size()) { const size_t q = std::min(edits.find(',', p), edits.size()); const std::string op = edits.substr(p, q - p); if (smpEditIndex(op) >= 0) for (auto& z : s.z) smpEditZone(z, op); p = q + 1; }
    return s;
}

} // namespace whisker
