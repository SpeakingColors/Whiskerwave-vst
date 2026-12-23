// The FX page: a rack. Every effect of the chain is a strip, stacked top to bottom and scrollable; the controls of a strip sit in named
// groups and every effect has its own display. Included by PluginEditor.cpp (needs Ed::Widget). Groups and presets come from data/fxui.json,
// which tools/export_fxui.js writes from the mockup, so the mockup and the plugin show the same thing.
namespace {
struct FxUi
{
    struct Grp { juce::String label; std::vector<int> idx; };
    struct Pre { juce::String name, tip; std::vector<std::pair<int, float>> p; };
    std::vector<Grp> groups[kNumFxTypes]; std::vector<Pre> pres[kNumFxTypes]; juce::var chains;
    static const FxUi& get() { static FxUi u; return u; }
    FxUi()
    {
        const juce::var v = juce::JSON::parse(juce::String::fromUTF8(WhiskerBinary::fxui_json, WhiskerBinary::fxui_jsonSize));
        for (int t = 0; t < kNumFxTypes; ++t)
        {
            const auto& sp = kFx[t]; const juce::Identifier id(sp.type); auto find = [&](const juce::String& k) { for (int i = 0; i < sp.np; ++i) if (k == sp.ps[i].key) return i; return -1; };
            if (auto* a = v["groups"][id].getArray()) for (auto& gv : *a) { Grp g; g.label = gv["label"].toString(); if (auto* ks = gv["keys"].getArray()) for (auto& k : *ks) { const int i = find(k.toString()); if (i >= 0) g.idx.push_back(i); } groups[t].push_back(g); }
            if (auto* a = v["mod"][id].getArray()) for (auto& e : *a) { Pre p; p.name = e["name"].toString(); p.tip = e["tip"].toString(); if (auto* o = e["p"].getDynamicObject()) for (auto& kv : o->getProperties()) { const int i = find(kv.name.toString()); if (i >= 0) p.p.push_back({ i, (float) (double) kv.value }); } pres[t].push_back(p); }
        }
        chains = v["chains"];
    }
};
const juce::Colour cBlue(0xff6CC9F5), cViolet(0xff774BF9);
inline juce::Colour bandCol(int i) { static const juce::Colour c[6] = { cBlue, cPink, cViolet, cGold, cPurple, cAcc }; return c[i % 6]; }
inline juce::String hzText(double f) { return f >= 1000 ? (f >= 10000 ? juce::String((int) std::lround(f / 1000)) : juce::String(f / 1000, 1)) + "k" : juce::String((int) std::lround(f)); }
// biquad magnitude in dB (peak and shelves), for the EQ graphs
inline double bqMagDb(int type, double fc, double gdb, double q, double f)
{
    const double sr = 44100, A = std::pow(10.0, gdb / 40), w0 = kTau * fc / sr, cs = std::cos(w0), sn = std::sin(w0), al = sn / (2 * q); double b0, b1, b2, a0, a1, a2;
    if (type == 0) { b0 = 1 + al * A; b1 = -2 * cs; b2 = 1 - al * A; a0 = 1 + al / A; a1 = -2 * cs; a2 = 1 - al / A; }
    else { const double sa = 2 * std::sqrt(A) * al; if (type == 1) { b0 = A * ((A + 1) - (A - 1) * cs + sa); b1 = 2 * A * ((A - 1) - (A + 1) * cs); b2 = A * ((A + 1) - (A - 1) * cs - sa); a0 = (A + 1) + (A - 1) * cs + sa; a1 = -2 * ((A - 1) + (A + 1) * cs); a2 = (A + 1) + (A - 1) * cs - sa; }
        else { b0 = A * ((A + 1) + (A - 1) * cs + sa); b1 = -2 * A * ((A - 1) + (A + 1) * cs); b2 = A * ((A + 1) + (A - 1) * cs - sa); a0 = (A + 1) - (A - 1) * cs + sa; a1 = 2 * ((A - 1) - (A + 1) * cs); a2 = (A + 1) - (A - 1) * cs - sa; } }
    const double w = kTau * f / sr, c1 = std::cos(w), s1 = std::sin(w), c2 = std::cos(2 * w), s2 = std::sin(2 * w), nr = b0 + b1 * c1 + b2 * c2, ni = -(b1 * s1 + b2 * s2), dr = a0 + a1 * c1 + a2 * c2, di = -(a1 * s1 + a2 * s2);
    return 10 * std::log10((nr * nr + ni * ni) / (dr * dr + di * di));
}
// One band of the graphic EQ or the dynamic EQ: which parameters it uses. kind: 0 bell, 1 low shelf, 2 high shelf, 3 high-pass, 4 low-pass.
struct EqBand { int kind, f, g, q, r, th; const char* name; int mode = 0; }; // mode: 0 EQ, 1 Analog, 2 Digital, 3 Paragraphic
inline bool isEqType(int t) { return t == FX_eq || t == FX_eqa || t == FX_eqd || t == FX_eqp; }
inline int eqBands(int type, EqBand* out)
{
    if (isEqType(type)) { namespace q = fxp::eq; const int md = type == FX_eqa ? 1 : type == FX_eqd ? 2 : type == FX_eqp ? 3 : 0; const EqBand b[6] = { {3, q::p_hp, -1, -1, -1, -1, "High-pass"}, {1, q::p_lf, q::p_lg, -1, -1, -1, "Low shelf"}, {0, q::p_m1f, q::p_m1g, q::p_m1q, -1, -1, "Mid 1"}, {0, q::p_m2f, q::p_m2g, q::p_m2q, -1, -1, "Mid 2"}, {2, q::p_hf, q::p_hg, -1, -1, -1, "High shelf"}, {4, q::p_lp, -1, -1, -1, -1, "Low-pass"} }; for (int i = 0; i < 6; ++i) { out[i] = b[i]; out[i].mode = md; } if (md == 3) { out[1].kind = 0; out[1].name = "Low bell"; out[4].kind = 0; out[4].name = "High bell"; } return 6; }
    namespace q = fxp::deq; const EqBand b[3] = { {0, q::p_f1, q::p_g1, q::p_q1, q::p_r1, q::p_t1, "Band 1"}, {0, q::p_f2, q::p_g2, q::p_q2, q::p_r2, q::p_t2, "Band 2"}, {0, q::p_f3, q::p_g3, q::p_q3, q::p_r3, q::p_t3, "Band 3"} }; for (int i = 0; i < 3; ++i) out[i] = b[i]; return 3;
}
struct EqGeom
{
    juce::Rectangle<float> r; float R = 18;
    float fx(double f) const { return r.getX() + 30 + (float) (std::log(f / 20.0) / std::log(1000.0)) * (r.getWidth() - 36); }
    double xf(float px) const { return 20.0 * std::pow(1000.0, juce::jlimit(0.0, 1.0, (double) (px - r.getX() - 30) / (r.getWidth() - 36))); }
    float mid() const { return r.getY() + (r.getHeight() - 11) / 2; }
    float toY(double db) const { return mid() - (float) (db / R) * ((r.getHeight() - 11) / 2 - 6); }
    double toDb(float y) const { return -(double) (y - mid()) / ((r.getHeight() - 11) / 2 - 6) * R; }
};
inline double eqBandDb(const EqBand& b, const FxState& st, double f, double extra)
{
    if (b.kind == 3 || b.kind == 4) { const double x = b.kind == 3 ? f / st.p[b.f].load() : st.p[b.f].load() / f; // Analog: one 12 dB section (Q .6), Digital: Butterworth 24 dB
        if (b.mode == 1) return 10 * std::log10(std::pow(x, 4) / (std::pow(1 - x * x, 2) + std::pow(x / .6, 2))); if (b.mode == 2) return 10 * std::log10(std::pow(x, 8) / (1 + std::pow(x, 8))); return 10 * std::log10(std::pow(x, 4) / (1 + std::pow(x, 4))); }
    const double gd = (b.g >= 0 ? st.p[b.g].load() : 0.f) + extra; if (std::fabs(gd) < .01) return 0.0; double q = b.q >= 0 ? st.p[b.q].load() : (b.mode == 1 || b.mode == 3 ? 1.0 : .7); if (b.mode == 1 && b.q >= 0) q *= .4 + .6 * std::min(1.0, std::fabs(gd) / 12);
    return bqMagDb(b.kind, st.p[b.f].load(), gd, q, f);
}
inline void dispText(juce::Graphics& g, const juce::String& s, float x, float y, juce::Colour c, float w = 300, juce::Justification j = juce::Justification::centredLeft) { g.setColour(c); g.setFont(font(8.5f, 400, true)); g.drawText(s, juce::Rectangle<float>(x, y - 5, w, 10), j, false); }
inline bool& freqAxisDrawn() { static bool b = false; return b; } // set while a display draws a frequency grid (message thread only)
inline void freqGrid(juce::Graphics& g, const EqGeom& G) { freqAxisDrawn() = true; for (double f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 }) { const float X = G.fx(f); g.setColour(cGrid); g.fillRect(X, G.r.getY() + 1, 1.f, G.r.getHeight() - 12); dispText(g, hzText(f), X - 12, G.r.getBottom() - 5, cDim, 24, juce::Justification::centred); } }

#include "EditorFxNew.inc"
// The picture of one effect. hot is the EQ band under the mouse (or -1).
void paintFxDisplay(juce::Graphics& g, juce::Rectangle<float> r, const NodeP& n, WhiskerwaveEditor& ed, int hot)
{
    paintBox(g, r, cDisp, cLine, 4); g.saveState(); g.reduceClipRegion(r.reduced(1).getSmallestIntegerContainer()); freqAxisDrawn() = false;
    const FxState& st = *n->st; const FxSpec& sp = kFx[n->type]; auto P = [&](int i) { return (double) st.p[i].load(); }; auto PI = [&](int i) { return (int) std::lround(st.p[i].load()); };
    const float X0 = r.getX(), Y0 = r.getY(), W = r.getWidth(), H = r.getHeight(); const double now = juce::Time::getMillisecondCounterHiRes() / 1000.0, bpm = ed.proc.fx->env.bpm > 20 ? ed.proc.fx->env.bpm : 120.0;
    auto rate = [&](int rk, int sk) { const int sy = sk >= 0 ? PI(sk) : 0; return sy > 0 ? bpm / 60 / kSyncDiv[sy] : P(rk); };
    auto cap = [&](const juce::String& s, juce::Colour c = cGold) { dispText(g, s, X0 + 8, Y0 + 9, c, W - 14); };
    auto foot = [&](const juce::String& s) { dispText(g, s, X0 + 8, Y0 + H - 6, cDim, W - 14); };
    // ---- transfer curves
    struct Cv { std::function<double(double)> fn; juce::Colour col; juce::String name; float w; bool dash; };
    auto norm = [](std::function<double(double)> f) { double m = 1e-6; for (int i = 0; i <= 40; ++i) m = std::max(m, std::fabs(f(i / 20.0 - 1))); return std::function<double(double)>([f, m](double v) { return f(v) / m; }); };
    auto curves = [&](const std::vector<Cv>& L, const juce::String& note) {
        const float cx = X0 + W / 2, cy = Y0 + H / 2, sx = W / 2 - 10, sy = H / 2 - 12; g.setColour(cGrid); g.fillRect(cx, Y0 + 6, 1.f, H - 12); g.fillRect(X0 + 8, cy, W - 16, 1.f);
        { juce::Path d; d.startNewSubPath(cx - sx, cy + sy); d.lineTo(cx + sx, cy - sy); const float dl[2] = { 2, 4 }; juce::Path dd; juce::PathStrokeType(1.f).createDashedStroke(dd, d, dl, 2); g.fillPath(dd); }
        float ly = Y0 + 9;
        for (auto& it : L) { juce::Path p; for (int i = 0; i <= 240; ++i) { const double v = i / 120.0 - 1, y = juce::jlimit(-1.25, 1.25, it.fn(v)); const float X = cx + (float) v * sx, Y = cy - (float) y * sy / 1.25f; if (i) p.lineTo(X, Y); else p.startNewSubPath(X, Y); }
            g.setColour(it.col); if (it.dash) { const float dl[2] = { 5, 3 }; juce::Path dd; juce::PathStrokeType(it.w).createDashedStroke(dd, p, dl, 2); g.fillPath(dd); } else g.strokePath(p, juce::PathStrokeType(it.w));
            if (it.name.isNotEmpty()) { dispText(g, it.name, X0 + 10, ly, it.col, W - 16); ly += 10; } }
        dispText(g, note, X0 + 8, Y0 + H - 6, cDim, W - 14, juce::Justification::centredRight);
    };
    // ---- band meters
    auto bands = [&](std::initializer_list<const char*> names, std::vector<double> splits, bool down, const juce::String& note, std::function<double(int)> thr) {
        const int nb = (int) names.size(); const float bw = (W - 50) / nb, top = Y0 + 14, bot = Y0 + H - 16, mid = down ? top : (top + bot) / 2, Rg = 18, sc = (down ? (bot - top) : (bot - top) / 2) / Rg;
        for (int db : (down ? std::vector<int> { 0, -6, -12, -18 } : std::vector<int> { 12, 6, 0, -6, -12 })) { const float y = mid - db * sc; g.setColour(cGrid); g.fillRect(X0 + 34, y, W - 40, 1.f); dispText(g, (db > 0 ? "+" : "") + juce::String(db), X0 + 4, y, db ? cDim : cGold, 26, juce::Justification::centredRight); }
        int b = 0; for (auto* nm : names) { const float X = X0 + 38 + b * bw; const double gv = juce::jlimit(-18.0, 18.0, (double) st.vis[b].load()); const auto col = bandCol(b == 1 ? 5 : b == 2 ? 2 : b == 3 ? 3 : 0);
            g.setColour(cPanel); g.fillRect(X, top, bw - 8, bot - top); const float y = mid - (float) gv * sc; g.setColour((gv < 0 ? cPink : col).withAlpha(.85f)); g.fillRect(X, std::min(mid, y), bw - 8, std::max(1.5f, std::fabs(y - mid)));
            if (thr) { const float ty = bot - (float) (juce::jlimit(-60.0, 0.0, thr(b)) + 60) / 60 * (bot - top); g.setColour(cGold); for (float xx = X; xx < X + bw - 8; xx += 5) g.fillRect(xx, ty, 3.f, 1.f); }
            dispText(g, nm, X + 3, top + 7, col, bw - 10); dispText(g, (gv > 0 ? "+" : "") + juce::String(gv, 1), X + 3, bot - 6, cText, bw - 10);
            if (b < nb - 1 && b < (int) splits.size()) dispText(g, hzText(splits[(size_t) b]) + "Hz", X + bw - 26, Y0 + H - 6, cDim, 44, juce::Justification::centred); ++b; }
        dispText(g, note, X0 + 8, Y0 + 8, cDim, W - 14, juce::Justification::centredRight);
    };
    // ---- motion over two cycles
    struct Ln { std::function<double(double)> fn; juce::Colour col; float a; bool dot; };
    auto motion = [&](const std::vector<Ln>& L, double ph, const juce::String& c, const juce::String& f) {
        const float top = Y0 + 14, bot = Y0 + H - 14; for (int i = 1; i < 4; ++i) { g.setColour(cGrid); g.fillRect(X0 + 8, top + (bot - top) * i / 4, W - 16, 1.f); }
        for (auto& it : L) { juce::Path p; for (float X = 8; X < W - 8; X += 2) { const double u = (X - 8) / (W - 16); const float y = bot - (float) juce::jlimit(0.0, 1.0, it.fn(u)) * (bot - top); if (X > 8) p.lineTo(X0 + X, y); else p.startNewSubPath(X0 + X, y); }
            g.setColour(it.col.withAlpha(it.a)); g.strokePath(p, juce::PathStrokeType(1.6f)); if (it.dot) { const double u = std::fmod(ph / 2, 1.0); g.setColour(cText); g.fillEllipse(X0 + 8 + (float) u * (W - 16) - 2.5f, bot - (float) juce::jlimit(0.0, 1.0, it.fn(u)) * (bot - top) - 2.5f, 5, 5); } }
        cap(c); foot(f);
    };
    const int t = n->type;
    if (paintFxNew(g, r, n, ed)) {}
    else if (isEqType(t) || t == FX_deq)
    {
        EqGeom G; G.r = r; EqBand B[6]; const int nb = eqBands(t, B); const bool dyn = t == FX_deq; freqGrid(g, G);
        for (int db : { -12, -6, 0, 6, 12 }) { const float y = G.toY(db); g.setColour(cGrid); g.fillRect(X0 + 30, y, W - 34, 1.f); dispText(g, (db > 0 ? "+" : "") + juce::String(db), X0 + 2, y, db ? cDim : cGold, 24, juce::Justification::centredRight); }
        { // the sound being played, behind the curve
            static juce::dsp::FFT fft(10); static juce::dsp::WindowingFunction<float> win(1024, juce::dsp::WindowingFunction<float>::hann); float buf[2048] = {}; const float* sc = ed.proc.engine->scope; const int spz = ed.proc.engine->sp; for (int i = 0; i < 1024; ++i) buf[i] = sc[(spz - 1024 + i + 2048) & 2047];
            win.multiplyWithWindowingTable(buf, 1024); fft.performFrequencyOnlyForwardTransform(buf); const double sr = ed.proc.getSampleRate() > 0 ? ed.proc.getSampleRate() : 44100.0; juce::Path p; const float base = Y0 + H - 11; p.startNewSubPath(X0 + 30, base);
            for (float X = X0 + 30; X < X0 + W - 4; X += 2) { const double f = G.xf(X); const int k = juce::jlimit(1, 511, (int) std::lround(f / sr * 1024)); const double db = toDb(buf[k] / 256.0); p.lineTo(X, juce::jlimit(Y0 + 4, base, base - (float) ((db + 78) / 78) * (H - 15))); }
            p.lineTo(X0 + W - 4, base); p.closeSubPath(); g.setColour(cDim.withAlpha(.18f)); g.fillPath(p);
        }
        for (int i = 0; i < nb; ++i)
        {
            const auto& b = B[i]; const auto col = bandCol(i); if ((b.kind == 3 && P(b.f) <= 21) || (b.kind == 4 && P(b.f) >= 19900)) continue;
            juce::Path p; p.startNewSubPath(X0 + 30, G.toY(0)); for (float X = X0 + 30; X < X0 + W - 4; X += 2) p.lineTo(X, juce::jlimit(Y0 + 2, Y0 + H - 12, G.toY(eqBandDb(b, st, G.xf(X), 0)))); p.lineTo(X0 + W - 4, G.toY(0)); p.closeSubPath(); g.setColour(col.withAlpha(hot == i ? .3f : .16f)); g.fillPath(p);
            if (dyn && std::fabs(P(b.r)) > .05) { juce::Path d; for (float X = X0 + 30; X < X0 + W - 4; X += 2) { const float y = juce::jlimit(Y0 + 2, Y0 + H - 12, G.toY(eqBandDb(b, st, G.xf(X), P(b.r)))); if (X > X0 + 30) d.lineTo(X, y); else d.startNewSubPath(X, y); } const float dl[2] = { 3, 3 }; juce::Path dd; juce::PathStrokeType(1.f).createDashedStroke(dd, d, dl, 2); g.setColour(col); g.fillPath(dd); }
        }
        { juce::Path p; for (float X = X0 + 30; X < X0 + W - 4; X += 1) { const double f = G.xf(X); double db = 0; for (int i = 0; i < nb; ++i) db += eqBandDb(B[i], st, f, dyn ? (double) st.vis[i].load() : 0.0); const float y = juce::jlimit(Y0 + 2, Y0 + H - 12, G.toY(db)); if (X > X0 + 30) p.lineTo(X, y); else p.startNewSubPath(X, y); } g.setColour(cAcc); g.strokePath(p, juce::PathStrokeType(2.f)); }
        for (int i = 0; i < nb; ++i)
        {
            const auto& b = B[i]; const auto col = bandCol(i); const float X = G.fx(P(b.f)), Y = juce::jlimit(Y0 + 5, Y0 + H - 15, G.toY(b.g >= 0 ? P(b.g) : 0));
            if (dyn && std::fabs(P(b.r)) > .05) { const float Y2 = juce::jlimit(Y0 + 5, Y0 + H - 15, G.toY(P(b.g) + P(b.r))); g.setColour(col); g.fillRect(X - .5f, std::min(Y, Y2), 1.f, std::fabs(Y2 - Y)); juce::Path tr; tr.addTriangle(X - 4, Y2, X + 4, Y2, X, Y2 + (P(b.r) < 0 ? 5.f : -5.f)); g.fillPath(tr);
                const double lv = st.vis[i].load(); if (std::fabs(lv) > .01) { const float Y3 = juce::jlimit(Y0 + 5, Y0 + H - 15, G.toY(P(b.g) + lv)); g.setColour(cText); g.fillEllipse(X - 2.2f, Y3 - 2.2f, 4.4f, 4.4f); } }
            const float rad = hot == i ? 6.5f : 5.f; g.setColour(col); g.fillEllipse(X - rad, Y - rad, rad * 2, rad * 2); g.setColour(cText); g.drawEllipse(X - rad, Y - rad, rad * 2, rad * 2, hot == i ? 2.f : 1.f); g.setColour(juce::Colour(0xff0b0c1c)); g.setFont(font(7, 600, true)); g.drawText(juce::String(i + 1), juce::Rectangle<float>(X - 5, Y - 5, 10, 10), juce::Justification::centred, false);
        }
        if (hot >= 0 && hot < nb)
        {
            const auto& b = B[hot]; const float X = G.fx(P(b.f)), Y = juce::jlimit(Y0 + 5, Y0 + H - 15, G.toY(b.g >= 0 ? P(b.g) : 0));
            const juce::String l1 = juce::String(b.name) + "  " + hzText(P(b.f)) + " Hz", l2 = (b.g >= 0 ? (P(b.g) >= 0 ? "+" : "") + juce::String(P(b.g), 1) + " dB" : juce::String("12 dB/oct")) + (b.q >= 0 ? "  Q " + juce::String(P(b.q), 2) : juce::String()), l3 = dyn ? "dyn " + juce::String(P(b.r) >= 0 ? "+" : "") + juce::String(P(b.r), 1) + " dB above " + juce::String(P(b.th), 0) + " dB" : juce::String();
            const float bw = (float) juce::jmax(l1.length(), l2.length(), l3.length()) * 5.3f + 12, bh = l3.isNotEmpty() ? 40.f : 29.f, bx = juce::jlimit(X0 + 32, X0 + W - bw - 6, X + 10), by = juce::jlimit(Y0 + 3, Y0 + H - bh - 14, Y - bh - 8);
            paintBox(g, rc(bx, by, bw, bh), juce::Colour(0xf00b0c1c), bandCol(hot), 3); dispText(g, l1, bx + 6, by + 9, cText, bw); dispText(g, l2, bx + 6, by + 20, cGold, bw); if (l3.isNotEmpty()) dispText(g, l3, bx + 6, by + 31, cPink, bw);
        }
        else dispText(g, dyn ? "drag dots. Shift drag: dynamic range" : "drag dots: frequency and gain", X0 + 34, Y0 + 9, cGold, W - 40);
    }
    else if (t == FX_dist) { namespace q = fxp::dist; const int ty = PI(q::p_type); const double dg = dbv(P(q::p_drive)), b = P(q::p_bias) * .5; curves({ { norm([=](double v) { return shp(ty, v * dg + b) - shp(ty, b); }), cAcc, juce::String(sp.ps[q::p_type].items[ty]) + "  +" + juce::String(P(q::p_drive), 0) + " dB", 2.f, false } }, "in > out"); }
    else if (t == FX_fat) { namespace q = fxp::fat; static const int map[8] = { 2, 4, 0, 8, 6, 3, 1, 9 }; const int m = juce::jlimit(0, 7, PI(q::p_mode)), ty = map[m]; const double dg = dbv(P(q::p_drive)), b = P(q::p_bias) * .4, fat = P(q::p_fat);
        curves({ { norm([=](double v) { return shp(ty, v * dg + b) - shp(ty, b) + fat * .8 * (std::tanh(v * dg * 1.6) - v * std::min(1.0, dg * .2)); }), cPink, "lows (Fat " + juce::String((int) std::lround(fat * 100)) + "%)", 1.5f, true }, { norm([=](double v) { return shp(ty, v * dg + b) - shp(ty, b); }), cAcc, sp.ps[q::p_mode].items[m], 2.f, false } }, "in > out, lows get the dashed curve"); }
    else if (t == FX_folder) { namespace q = fxp::folder; const double dg = dbv(P(q::p_drive)), b = P(q::p_sym) * .5; const int s = PI(q::p_stages); curves({ { [=](double v) { double y = v * dg + b; for (int k = 0; k < s; ++k) y = triF(y * 1.15); return y; }, cViolet, juce::String(s) + (s > 1 ? " folds" : " fold") + "  +" + juce::String(P(q::p_drive), 0) + " dB", 2.f, false } }, "in > out"); }
    else if (t == FX_fatcat) { namespace q = fxp::fatcat; const bool pur = PI(q::p_char) == 1; const auto sh = fatcatShape(P(q::p_drive) * .01, P(q::p_xs) * .01, P(q::p_grit) * .01, pur); std::vector<Cv> L; const double fz = P(q::p_fuzz);
        if (fz > 0) L.push_back({ [=](double v) { return std::tanh(v * (4 + 24 * fz * .01)) * fz * .005; }, cGold, "fuzz on the highs", 1.2f, true });
        L.push_back({ norm([sh](double v) { return sh(v); }), cPurple, juce::String(pur ? "PurrOne stack" : "Fat Cat") + "  drive " + juce::String(P(q::p_drive), 0) + "%", 2.f, false }); curves(L, "level stays, the curve is the tone"); }
    else if (t == FX_tape) { namespace q = fxp::tape; const double d = dbv(P(q::p_drive)), b = P(q::p_bias) * .35; curves({ { norm([=](double v) { return (std::tanh(v * d + b) - std::tanh(b)) / std::sqrt(d); }), cGold, "tape  +" + juce::String(P(q::p_drive), 0) + " dB  top " + hzText(P(q::p_hf)) + " Hz", 2.f, false } }, "in > out"); }
    else if (t == FX_mbdist) { namespace q = fxp::mbdist; static const int TI[3] = { q::p_lt, q::p_mt, q::p_ht }, DI[3] = { q::p_ld, q::p_md, q::p_hd }, GI[3] = { q::p_lg, q::p_mg, q::p_hg }; static const char* nm[3] = { "Low", "Mid", "High" }; const juce::Colour cc[3] = { cBlue, cAcc, cViolet }; std::vector<Cv> L;
        for (int b = 0; b < 3; ++b) { const int ty = PI(TI[b]) - 1; const double dg = dbv(P(DI[b])), lv = dbv(P(GI[b])); const juce::String nme = juce::String(nm[b]) + ": " + sp.ps[TI[b]].items[ty + 1] + (ty < 0 ? juce::String() : "  +" + juce::String(P(DI[b]), 0) + " dB");
            if (ty < 0) L.push_back({ [=](double v) { return v * lv; }, cc[b], nme, b == 1 ? 2.f : 1.5f, false }); else { auto f = norm([=](double v) { return shp(ty, v * dg) - shp(ty, 0); }); const double l2 = std::min(1.2, lv); L.push_back({ [f, l2](double v) { return f(v) * l2; }, cc[b], nme, b == 1 ? 2.f : 1.5f, false }); } }
        curves(L, "per band"); }
    else if (t == FX_dbdist) { namespace q = fxp::dbdist; static const int TI[2] = { q::p_lt, q::p_ht }, DI[2] = { q::p_ld, q::p_hd }, GI[2] = { q::p_lg, q::p_hg }; static const char* nm[2] = { "Low", "High" }; const juce::Colour cc[2] = { cBlue, cViolet }; std::vector<Cv> L;
        for (int b = 0; b < 2; ++b) { const int ty = PI(TI[b]) - 1; const double dg = dbv(P(DI[b])), lv = dbv(P(GI[b])); const juce::String nme = juce::String(nm[b]) + ": " + sp.ps[TI[b]].items[ty + 1] + (ty < 0 ? juce::String() : "  +" + juce::String(P(DI[b]), 0) + " dB");
            if (ty < 0) L.push_back({ [=](double v) { return v * lv; }, cc[b], nme, 1.8f, false }); else { auto f = norm([=](double v) { return shp(ty, v * dg) - shp(ty, 0); }); const double l2 = std::min(1.2, lv); L.push_back({ [f, l2](double v) { return f(v) * l2; }, cc[b], nme, 1.8f, false }); } }
        curves(L, "per band"); }
    else if (t == FX_dcol) { namespace q = fxp::dcol; const int ty = PI(q::p_t); const double gg = dbv(P(q::p_amt)); std::vector<Cv> L;
        L.push_back({ [](double v) { return v; }, cDim, "quiet: clean", 1.f, false });
        L.push_back({ norm([=](double v) { return shp(ty, v * gg) / gg; }), cAcc, "loud: " + juce::String(sp.ps[q::p_t].items[ty]) + " +" + juce::String(P(q::p_amt), 0) + " dB in the band", 2.f, false });
        curves(L, "quiet vs loud"); }
    else if (t == FX_squeeze) { namespace q = fxp::squeeze; bands({ "LOW", "MID", "HIGH" }, { P(q::p_xlo), P(q::p_xhi) }, false, "bars: squeeze (dB), line: band level", nullptr);
        { const float bw = (W - 50) / 3, top = Y0 + 14, bot = Y0 + H - 16, mid = (top + bot) / 2, sc = (bot - top) / 2 / 18; const int lk[3] = { q::p_lowg, q::p_midg, q::p_highg }; // band levels (drag them) and the split borders
          for (int b = 0; b < 3; ++b) { const float X = X0 + 38 + b * bw, y = juce::jlimit(top, bot, mid - (float) P(lk[b]) * sc); g.setColour(cText); g.fillRect(X + 4, y - 1, bw - 16, 2.f); g.fillEllipse(X + (bw - 8) / 2 - 3.5f, y - 3.5f, 7.f, 7.f); }
          for (int b = 0; b < 2; ++b) { const float X = X0 + 38 + (b + 1) * bw - 4; g.setColour(cGold); for (float yy = top; yy < bot; yy += 5) g.fillRect(X, yy, 1.f, 2.f); } } }
    else if (t == FX_dmaster) { namespace q = fxp::dmaster; bands({ "LOW", "MID", "HIGH" }, { P(q::p_xlo), P(q::p_xhi) }, true, "gain reduction per band (dB)", nullptr); }
    else if (t == FX_mbc) { namespace q = fxp::mbc; static const int TI[4] = { q::p_t1, q::p_t2, q::p_t3, q::p_t4 }; const FxState* sp2 = &st; bands({ "LOW", "LOW MID", "HIGH MID", "HIGH" }, { P(q::p_x1), P(q::p_x2), P(q::p_x3) }, true, "gain reduction per band (dB), dashed: threshold", [sp2](int b) { return (double) sp2->p[TI[b]].load(); }); }
    else if (t == FX_chorus) { namespace q = fxp::chorus; const double rt = rate(q::p_rate, q::p_sync), dp = P(q::p_depth), dl = P(q::p_delay), spd = P(q::p_spread); const int m = juce::jlimit(0, 3, PI(q::p_mode)); static const int NV[4] = { 2, 3, 4, 1 }; const int nv = NV[m]; std::vector<Ln> L;
        for (int v = 0; v < nv; ++v) for (int s = 0; s < 2; ++s) { const double off = (double) v / nv + s * spd * .25; L.push_back({ [=](double u) { return (dl + dl * .5 * dp * std::sin(kTau * (u * 2 + off))) / 30; }, s ? cPink : cBlue, s ? .75f : 1.f, v == 0 && s == 0 }); }
        motion(L, std::fmod(now * rt, 1.0), juce::String(sp.ps[q::p_mode].items[m]) + ": " + juce::String(nv) + (nv > 1 ? " voices" : " voice") + ", left blue, right pink", "delay of each voice, two cycles (0 to 30 ms)  " + juce::String(rt, 2) + " Hz"); }
    else if (t == FX_flanger) { namespace q = fxp::flanger; const double rt = rate(q::p_rate, q::p_sync), dp = P(q::p_depth), dl = P(q::p_delay), spd = P(q::p_spread);
        motion({ { [=](double u) { return dl * (1 + dp * .95 * std::sin(kTau * u * 2)) / 20; }, cBlue, 1.f, true }, { [=](double u) { return dl * (1 + dp * .95 * std::sin(kTau * (u * 2 + spd * .5))) / 20; }, cPink, .8f, false } }, std::fmod(now * rt, 1.0), "comb delay, feedback " + juce::String((int) std::lround(P(q::p_fb) * 100)) + "%", "delay over two cycles (0 to 20 ms)  " + juce::String(rt, 2) + " Hz"); }
    else if (t == FX_trem) { namespace q = fxp::trem; const double rt = rate(q::p_rate, q::p_sync), dp = P(q::p_depth), ste = P(q::p_stereo); const int shp2 = PI(q::p_shape); const bool pan = PI(q::p_mode) == 1;
        auto w = [shp2](double p) { p = p - std::floor(p); return shp2 == 0 ? .5 + .5 * std::sin(kTau * p) : shp2 == 1 ? (p < .5 ? 2 * p : 2 - 2 * p) : shp2 == 2 ? (p < .5 ? 1.0 : 0.0) : 1 - p; };
        motion({ { [=](double u) { return 1 - dp * w(u * 2); }, cBlue, 1.f, true }, { [=](double u) { return 1 - dp * w(u * 2 + (pan ? .5 : ste * .5)); }, cPink, .8f, false } }, std::fmod(now * rt, 1.0), juce::String(pan ? "Autopan" : "Tremolo") + ": level of left (blue) and right (pink)", "two cycles  " + juce::String(rt, 2) + " Hz"); }
    else if (t == FX_phaser)
    {
        namespace q = fxp::phaser; EqGeom G; G.r = r; freqGrid(g, G); const double rt = rate(q::p_rate, q::p_sync), fb = P(q::p_fb), dp = P(q::p_depth), spd = P(q::p_spread), mix = P(q::p_mix); static const int NS[4] = { 4, 6, 8, 12 }; const int N = NS[juce::jlimit(0, 3, PI(q::p_stages))];
        auto toY = [&](double db) { return Y0 + (H - 11) * .3f - (float) (db / 30) * (H - 11) * .62f; }; for (int db : { 0, -12, -24 }) { g.setColour(cGrid); g.fillRect(X0 + 30, toY(db), W - 34, 1.f); dispText(g, juce::String(db), X0 + 2, toY(db), cDim, 24, juce::Justification::centredRight); }
        for (int s = 1; s >= 0; --s) { const double fc = P(q::p_freq) * std::pow(2.0, dp * 2.2 * std::sin(kTau * (now * rt + s * spd * .5))); juce::Path p;
            for (float X = X0 + 30; X < X0 + W - 4; X += 1) { const double f = G.xf(X), ph = -2 * std::atan(f / fc) * N, ar = std::cos(ph), ai = std::sin(ph), dr = 1 - fb * ar, di = -fb * ai, dd = dr * dr + di * di, wr = (ar * dr + ai * di) / dd, wi = (ai * dr - ar * di) / dd, re = (1 - mix) + mix * .5 * (1 + wr), im = mix * .5 * wi; const float y = juce::jlimit(Y0 + 2, Y0 + H - 12, toY(10 * std::log10(re * re + im * im + 1e-9))); if (X > X0 + 30) p.lineTo(X, y); else p.startNewSubPath(X, y); }
            g.setColour((s ? cPink : cBlue).withAlpha(s ? .7f : 1.f)); g.strokePath(p, juce::PathStrokeType(s ? 1.2f : 2.f)); }
        dispText(g, juce::String(N) + " stages: " + juce::String(N / 2) + " notches sweeping, left blue, right pink", X0 + 34, Y0 + 9, cGold, W - 40);
    }
    else if (t == FX_delay)
    {
        namespace q = fxp::delay; auto ms = [&](int sk, int tk) { const int sy = PI(sk); return sy > 0 ? 60000 / bpm * kSyncDiv[sy] : P(tk); }; const int mode = PI(q::p_mode); const double tl = ms(q::p_syncl, q::p_timel), tr = (mode == 0 || mode == 2) ? tl : ms(q::p_syncr, q::p_timer), fb = P(q::p_fb); const bool ping = mode == 1;
        const double span = std::max(600.0, std::max(tl, tr) * 6.2); const float cy = Y0 + (H - 12) / 2 + 4, x0 = X0 + 14, sx = (W - 24) / (float) span; g.setColour(cGrid); g.fillRect(x0, cy, W - 22, 1.f);
        for (double m = 0; m <= span; m += span > 2400 ? 1000 : span > 1200 ? 500 : 250) { const float X = x0 + (float) m * sx; g.setColour(cGrid); g.fillRect(X, cy - 3, 1.f, 6.f); dispText(g, juce::String((int) m) + "ms", X - 14, Y0 + H - 6, cDim, 40); }
        g.setColour(cText); g.fillRect(x0 - 1, cy - 46, 3.f, 92.f); double a = 1; for (int k = 1; k <= 12 && a > .02; ++k) { const bool up = ping ? (k % 2 == 1) : true, dn = ping ? (k % 2 == 0) : true; const float h1 = (float) a * 44;
            if (up) { g.setColour(cBlue); g.fillRect(x0 + (float) (k * tl) * sx - 2, cy - h1, 4.f, h1); } if (dn) { g.setColour(cPink); g.fillRect(x0 + (float) (k * (ping ? tl : tr)) * sx - 2, cy, 4.f, h1); } a *= std::max(fb, .0001); if (fb <= 0) break; }
        cap(juce::String(sp.ps[q::p_mode].items[mode]) + ": left up (blue) " + juce::String((int) std::lround(tl)) + " ms, right down (pink) " + juce::String((int) std::lround(tr)) + " ms");
    }
    else if (t == FX_taps)
    {
        namespace q = fxp::taps; const double beat = 60000 / bpm; static const int DI[4] = { q::p_d1, q::p_d2, q::p_d3, q::p_d4 }, XI[4] = { q::p_x1, q::p_x2, q::p_x3, q::p_x4 }, LI[4] = { q::p_l1, q::p_l2, q::p_l3, q::p_l4 }, PN[4] = { q::p_p1, q::p_p2, q::p_p3, q::p_p4 };
        double ts[4], mxt = 1; for (int k = 0; k < 4; ++k) { ts[k] = beat * kSyncDiv[PI(DI[k]) + 1] * P(XI[k]); mxt = std::max(mxt, ts[k]); } const double span = mxt * 1.25; const float cy = Y0 + (H - 12) / 2 + 4, x0 = X0 + 14, sx = (W - 24) / (float) span;
        g.setColour(cGrid); g.fillRect(x0, cy, W - 22, 1.f); g.setColour(cText); g.fillRect(x0 - 1, cy - 46, 3.f, 92.f);
        for (int k = 0; k < 4; ++k) { const double lv = P(LI[k]), pn = P(PN[k]); const float X = x0 + (float) ts[k] * sx, hu = (float) (lv * 44 * (1 - std::max(0.0, pn))), hd = (float) (lv * 44 * (1 + std::min(0.0, pn))); const auto col = bandCol(k == 1 ? 5 : k == 2 ? 2 : k == 3 ? 3 : 0); g.setColour(col); g.fillRect(X - 2, cy - hu, 4.f, hu); g.fillRect(X - 2, cy, 4.f, hd); dispText(g, juce::String(k + 1), X - 3, cy - hu - 6, col, 10); dispText(g, juce::String((int) std::lround(ts[k])), X - 12, Y0 + H - 6, cDim, 30); }
        cap("four taps: up is left, down is right, height is level (ms below)");
    }
    else if (t == FX_verb)
    {
        namespace q = fxp::verb; const double dec = P(q::p_decay), pre = P(q::p_pre) / 1000, span = std::max(1.5, dec * 1.15 + pre); const float x0 = X0 + 30, sx = (W - 38) / (float) span, top = Y0 + 14, bot = Y0 + H - 13; auto toY = [&](double db) { return top + (float) (-db / 60) * (bot - top); };
        for (int db : { 0, -20, -40, -60 }) { g.setColour(cGrid); g.fillRect(x0, toY(db), W - 36, 1.f); dispText(g, juce::String(db), X0 + 2, toY(db), cDim, 24, juce::Justification::centredRight); }
        for (double s = 0; s <= span; s += span > 12 ? 4 : span > 5 ? 2 : span > 2.5 ? 1 : .5) dispText(g, juce::String(s, s < 1 && s > 0 ? 1 : 0) + "s", x0 + (float) s * sx - 4, Y0 + H - 6, cDim, 30);
        const double er = P(q::p_early); g.setColour(cGold); for (int k = 0; k < 7; ++k) { const double tt = pre + .008 + k * k * .004 * (.5 + P(q::p_size)), lv = -4 - k * 3 - (1 - er) * 14; g.fillRect(x0 + (float) tt * sx, toY(lv), 1.5f, bot - toY(lv)); }
        juce::Path p; const float xs = x0 + (float) (pre + .03) * sx; p.startNewSubPath(xs, bot); for (float X = xs; X < X0 + W - 6; X += 2) { const double tt = (X - x0) / sx - pre - .03, db = -6 - 60 * tt / dec - (1 - P(q::p_diff)) * 3 * std::sin(tt * 40); p.lineTo(X, juce::jlimit(top, bot, toY(db))); } p.lineTo(X0 + W - 6, bot); p.closeSubPath();
        g.setColour(cPurple.withAlpha(.35f)); g.fillPath(p); g.setColour(cPurple); g.strokePath(p, juce::PathStrokeType(1.5f)); g.setColour(cText); g.fillRect(x0, top, 2.f, bot - top);
        dispText(g, juce::String(sp.ps[q::p_type].items[juce::jlimit(0, 9, PI(q::p_type))]) + ": " + juce::String(dec, 1) + " s tail, " + juce::String((int) std::lround(P(q::p_pre))) + " ms pre-delay, yellow: early", X0 + 34, Y0 + 9, cGold, W - 40);
    }
    else if (t == FX_comp || t == FX_maxi)
    {
        const bool cm = t == FX_comp; auto toX = [&](double db) { return X0 + 24 + (float) ((db + 60) / 60) * (W - 44); }; auto toY = [&](double db) { return Y0 + H - 12 - (float) ((db + 60) / 60) * (H - 22); };
        for (int db : { -48, -36, -24, -12, 0 }) { g.setColour(cGrid); g.fillRect(toX(db), Y0 + 2, 1.f, H - 12); g.fillRect(X0 + 24, toY(db), W - 44, 1.f); dispText(g, juce::String(db), toX(db) - 8, Y0 + H - 6, cDim, 20); dispText(g, juce::String(db), X0 + 2, toY(db), cDim, 20, juce::Justification::centredRight); }
        const double thr = cm ? P(fxp::comp::p_thr) : -P(fxp::maxi::p_gain), ratio = cm ? P(fxp::comp::p_ratio) : 20.0, knee = cm ? std::max(.01, P(fxp::comp::p_knee)) : 2.0, mk = cm ? P(fxp::comp::p_makeup) : P(fxp::maxi::p_gain), ceil = cm ? 99.0 : P(fxp::maxi::p_ceil);
        juce::Path p; for (double i = -60; i <= 0; i += .5) { double o = i; const double d = i - thr; if (2 * d < -knee) o = i; else if (2 * std::fabs(d) <= knee) o = i + (1 / ratio - 1) * (d + knee / 2) * (d + knee / 2) / (2 * knee); else o = thr + d / ratio; o += mk; if (!cm) o = std::min(o, ceil); const float X = toX(i), Y = juce::jlimit(Y0 + 2, Y0 + H - 12, toY(o)); if (i > -60) p.lineTo(X, Y); else p.startNewSubPath(X, Y); }
        g.setColour(cAcc); g.strokePath(p, juce::PathStrokeType(2.f)); const double gr = std::fabs((double) st.meter.load()); g.setColour(cPanel); g.fillRect(X0 + W - 14, Y0 + 4, 8.f, H - 16); g.setColour(cPink); g.fillRect(X0 + W - 14, Y0 + 4, 8.f, (float) std::min(1.0, gr / 24) * (H - 16));
        dispText(g, "in > out (dB), right: reduction " + juce::String(gr, 1) + " dB", X0 + 28, Y0 + 9, cGold, W - 60);
    }
    else if (t == FX_filt || t == FX_envf || t == FX_vowel)
    {
        EqGeom G; G.r = r; freqGrid(g, G); auto toY = [&](double db) { return Y0 + H - (float) ((db + 60) / 96) * H; }; for (int db : { -48, -24, 0, 24 }) { g.setColour(cGrid); g.fillRect(X0 + 30, toY(db), W - 34, 1.f); dispText(g, juce::String(db), X0 + 2, toY(db), cDim, 24, juce::Justification::centredRight); }
        if (t == FX_filt) { namespace q = fxp::filt; const int wpx = (int) W - 36; const auto& rs = ed.filterResp(PI(q::p_type), P(q::p_cut), P(q::p_res), P(q::p_shape), wpx); juce::Path p; for (int i = 0; i < (int) rs.size(); ++i) { const float X = X0 + 30 + (float) i, Y = juce::jlimit(Y0 + 2, Y0 + H - 12, toY(rs[(size_t) i])); if (i) p.lineTo(X, Y); else p.startNewSubPath(X, Y); } g.setColour(cAcc); g.strokePath(p, juce::PathStrokeType(2.f));
            cap(juce::String(sp.ps[q::p_type].items[juce::jlimit(0, sp.ps[q::p_type].nItems - 1, PI(q::p_type))]) + "  " + hzText(P(q::p_cut)) + " Hz"); }
        else if (t == FX_envf) { namespace q = fxp::envf; const double f0 = P(q::p_freq), f1 = juce::jlimit(20.0, 20000.0, f0 * std::pow(2.0, P(q::p_range))); const float xa = G.fx(f0), xb = G.fx(f1); g.setColour(cAcc.withAlpha(.2f)); g.fillRect(std::min(xa, xb), Y0 + 14, std::fabs(xb - xa), H - 28); g.setColour(cAcc); g.fillRect(xa - 1, Y0 + 14, 2.f, H - 28); g.setColour(cPink); g.fillRect(xb - 1, Y0 + 14, 2.f, H - 28); cap("the filter moves from " + hzText(f0) + " Hz (quiet) to " + hzText(f1) + " Hz (loud)"); }
        else { namespace q = fxp::vowel; static const double F[5][3] = { {800, 1150, 2900}, {400, 1700, 2600}, {350, 1900, 2700}, {450, 800, 2830}, {325, 700, 2530} }; const double vw = juce::jlimit(0.0, 3.999, P(q::p_vowel)); const int v0 = (int) vw; const double fr = vw - v0, sh = std::pow(2.0, P(q::p_shift)), qq = 3 + P(q::p_res) * 12;
            juce::Path p; for (float X = X0 + 30; X < X0 + W - 4; X += 1) { const double f = G.xf(X); double mag = 1e-4; for (int k = 0; k < 3; ++k) { const double fc = (F[v0][k] + (F[v0 + 1][k] - F[v0][k]) * fr) * sh, x = f / fc - fc / f; mag += 1 / (1 + qq * qq * x * x) * (k ? .6 : 1); } const float Y = juce::jlimit(Y0 + 2, Y0 + H - 12, toY(10 * std::log10(mag) + 6)); if (X > X0 + 30) p.lineTo(X, Y); else p.startNewSubPath(X, Y); }
            g.setColour(cAcc); g.strokePath(p, juce::PathStrokeType(2.f)); static const char* vn = "AEIOU"; cap(juce::String("formants between ") + juce::String::charToString((juce::juce_wchar) vn[v0]) + " and " + juce::String::charToString((juce::juce_wchar) vn[v0 + 1])); }
    }
    else if (t == FX_sdelay)
    {   // the eight steps of slot A (top) and slot B (bottom); the bright one is playing
        namespace q = fxp::sdelay; const float x0 = X0 + 22, bw = (W - 28) / 8; const float rows[2][2] = { { Y0 + 16, Y0 + H / 2 - 4 }, { Y0 + H / 2 + 8, Y0 + H - 6 } }; const int B0[2] = { q::p_at, q::p_bt };
        for (int k = 0; k < 2; ++k) { const int ty = PI(B0[k]); const bool on2 = ty > 0; const auto col = k ? cPink : cAcc; dispText(g, k ? "B" : "A", X0 + 6, (rows[k][0] + rows[k][1]) / 2, col, 12);
            for (int j = 0; j < 8; ++j) { const float X = x0 + j * bw, top = rows[k][0], bot = rows[k][1]; const double v = P(B0[k] + 6 + j); const bool cur = on2 && (int) std::lround(st.vis[k].load()) == j; g.setColour(cPanel); g.fillRect(X + 1.5f, top, bw - 3, bot - top);
                g.setColour(col.withAlpha(on2 ? (cur ? 1.f : .55f) : .2f)); g.fillRect(X + 1.5f, bot - (float) v * (bot - top), bw - 3, std::max(2.f, (float) v * (bot - top))); if (cur) { g.setColour(cText); g.drawRect(X + 1.5f, top, bw - 3, bot - top, 1.f); } } }
        cap(juce::String("A: ") + sp.ps[q::p_at].items[PI(q::p_at)] + "    B: " + sp.ps[q::p_bt].items[PI(q::p_bt)] + "    drag the bars");
    }
    else if (t == FX_lapcat)
    {   // levelling curve (input across, output up, make-up included; dashed: no change) and the live gain reduction meter, all in dB (mockup: FXDISP.lapcat)
        namespace q = fxp::lapcat; const double pk = P(q::p_peak), lim = P(q::p_mode), mk = P(q::p_gain) * .4; const float gr = std::max(0.f, st.vis[0].load());
        const float x0 = X0 + 34, x1 = X0 + std::round(W * .66f), y0 = Y0 + 16, y1 = Y0 + H - 16; auto dbx = [&](double d) { return x0 + (float) ((d + 48) / 48) * (x1 - x0); }; auto dby = [&](double d) { return y1 - (float) ((d + 48) / 72) * (y1 - y0); };
        g.setColour(cGrid); for (int d : { -48, -36, -24, -12, 0 }) g.fillRect(dbx(d), y0, 1.f, y1 - y0); for (int d : { -48, -24, 0, 24 }) g.fillRect(x0, dby(d), x1 - x0, 1.f);
        for (int d : { -48, -24, 0, 24 }) dispText(g, juce::String(d), x0 - 27, dby(d), cDim, 24, juce::Justification::centredRight); for (int d : { -48, -36, -24, -12, 0 }) dispText(g, juce::String(d), dbx(d) - 12, Y0 + H - 7, cDim, 24, juce::Justification::centred);
        { juce::Path dl; dl.startNewSubPath(dbx(-48), dby(-48)); dl.lineTo(dbx(0), dby(0)); juce::Path ds; const float dash[] = { 3.f, 3.f }; juce::PathStrokeType(1.f).createDashedStroke(ds, dl, dash, 2); g.setColour(cDim); g.fillPath(ds); }
        if (pk >= .5) { g.setColour(cGold); g.fillRect(dbx(std::max(-48.0, -.4 * pk)), y0, 1.f, y1 - y0); }
        juce::Path cv; for (int i = 0; i <= 96; ++i) { const double Lin = -48 + i / 2.0, o = std::min(24.0, Lin - lap::Curve::target(pk, lim, Lin) + mk); const float X = dbx(Lin), Y = std::max(y0, dby(o)); if (i) cv.lineTo(X, Y); else cv.startNewSubPath(X, Y); }
        g.setColour(cAcc); g.strokePath(cv, juce::PathStrokeType(2.f));
        const float mx = x1 + 28, mw = X0 + W - mx - 30; g.setColour(cPanel); g.fillRect(mx, y0, mw, y1 - y0); g.setColour(cPink); g.fillRect(mx, y0, mw, (y1 - y0) * juce::jmin(1.f, gr / 20.f));
        for (int d : { 0, 5, 10, 15, 20 }) { const float Y = y0 + (y1 - y0) * d / 20.f; g.setColour(cDim); g.fillRect(mx + mw, Y, 4.f, 1.f); dispText(g, "-" + juce::String(d), mx + mw + 6, Y, cDim, 24); }
        dispText(g, juce::String(gr, 1) + " dB", mx - 10, y1 + 8, cText, mw + 20, juce::Justification::centred);
        cap("GR " + juce::String(gr, 1) + " dB   make-up +" + juce::String(mk, 1) + " dB   " + (lim > .5 ? "Limit" : "Compress"));
    }
    else if (t == FX_thick)
    {   // gain reduction of the leveller and lift of the density stage, on a dB scale
        const float gr = st.vis[0].load(), lift = st.vis[1].load(); const float x0 = X0 + 40, w = W - 56; auto bar = [&](float y, float db, float rng, juce::Colour col, const char* name) { g.setColour(cPanel); g.fillRect(x0, y, w, 12.f); g.setColour(col); g.fillRect(x0, y, w * juce::jlimit(0.f, 1.f, db / rng), 12.f); dispText(g, name, X0 + 6, y + 6, cDim, 34); dispText(g, juce::String(db, 1) + " dB", x0 + w - 60, y + 6, cText, 58, juce::Justification::centredRight); };
        bar(Y0 + 34, gr, 18, cPink, "LEVEL"); bar(Y0 + 58, lift, 12, cAcc, "LIFT");
        for (int k = 0; k <= 6; ++k) { const float X = x0 + w * k / 6; g.setColour(cGrid); g.fillRect(X, Y0 + 74, 1.f, 5.f); dispText(g, juce::String(-k * 3), X - 10, Y0 + 86, cDim, 20, juce::Justification::centred); }
        cap("Level: how much the opto pulls down. Lift: how much the quiet part is raised");
    }
    else if (t == FX_purr)
    {   // a sketch of the settings (pre-delay gap, decay slope, damping colour, shimmer voices, Lexicat blend), not a measurement
        namespace q = fxp::purr; const int ty = juce::jlimit(0, 8, PI(q::p_type)); const double dec = P(q::p_decay), size = P(q::p_size), pre = P(q::p_pre), damp = P(q::p_damp), sh1 = P(q::p_shim), sh2 = P(q::p_shim2), lex = P(q::p_lex);
        const float x0 = X0 + 10, x1 = X0 + W - 26, top = Y0 + 18, bot = Y0 + H - 14, px = x0 + (float) (pre / 250) * (x1 - x0) * .25f, len = (float) juce::jlimit(.05, 1.0, (.12 + .88 * dec * dec) * (.6 + .4 * size / 2)), ex = px + (x1 - px) * len;
        g.setColour(cGrid); for (int i = 1; i < 4; ++i) g.fillRect(x0, top + (bot - top) * i / 4, x1 - x0, 1.f);
        const double dk = juce::jlimit(0.0, 1.0, std::log(damp / 800) / std::log(20.0)); juce::ColourGradient gr(cAcc, px, 0, dk > .6 ? cBlue : cPink, ex, 0, false);
        juce::Path p; p.startNewSubPath(px, bot); p.lineTo(px, top + 4); if (ty == 8) { p.lineTo(px, bot); p.quadraticTo(px + (ex - px) * .7f, bot, ex, top + 4); p.lineTo(ex, bot); } else if (ty == 7) { p.lineTo(px + (ex - px) * .6f, top + 10); p.lineTo(px + (ex - px) * .62f, bot); } else p.quadraticTo(px + (ex - px) * .25f, bot - 4, ex, bot); p.closeSubPath();
        g.setGradientFill(gr); g.setOpacity(.3f); g.fillPath(p); g.setOpacity(1.f); g.setGradientFill(gr); g.strokePath(p, juce::PathStrokeType(2.f)); g.setColour(cText); g.fillRect(x0, top, 2.f, bot - top);
        const double sv[2][2] = { { sh1, P(q::p_spit) }, { sh2, P(q::p_spit2) } }; for (int k = 0; k < 2; ++k) { if (sv[k][0] <= .001) continue; const float y = bot - (float) (.35 + .3 * k + juce::jlimit(-12.0, 24.0, sv[k][1]) / 80) * (bot - top); const auto col = k ? cPink : cGold;
            juce::Path d; d.startNewSubPath(px + 8, y + 10); d.lineTo(ex, y - 10 * (float) sv[k][0]); const float dl[2] = { 5, 3 }; juce::Path dd; juce::PathStrokeType(1.4f).createDashedStroke(dd, d, dl, 2); g.setColour(col.withAlpha((float) (.4 + .6 * sv[k][0]))); g.fillPath(dd); dispText(g, (sv[k][1] > 0 ? "+" : "") + juce::String((int) std::lround(sv[k][1])) + " st", std::min(ex + 2, x1 - 30), y - 10 * (float) sv[k][0], col, 40); }
        g.setColour(cPanel); g.fillRect(X0 + W - 18, top, 10.f, bot - top); g.setColour(cPurple); g.fillRect(X0 + W - 18, bot - (float) lex * (bot - top), 10.f, (float) lex * (bot - top)); dispText(g, "LEX", X0 + W - 22, Y0 + H - 6, cDim, 22);
        cap(juce::String(sp.ps[q::p_type].items[ty]) + (sh1 > .001 || sh2 > .001 ? " + shimmer" : "") + (lex > .001 ? juce::String(" + Lexicat ") + sp.ps[q::p_lmode].items[juce::jlimit(0, 4, PI(q::p_lmode))] : juce::String()));
    }
    else if (t == FX_mbw)
    {
        namespace q = fxp::mbw; EqGeom G; G.r = r; freqGrid(g, G); auto wy = [&](double w) { return Y0 + H - 14 - (float) (juce::jlimit(0.0, 2.0, w) / 2) * (H - 28); };
        for (int k = 0; k <= 2; ++k) { g.setColour(cGrid); g.fillRect(X0 + 30, wy(k), W - 34, 1.f); dispText(g, k == 0 ? "mono" : k == 1 ? "as is" : "2x", X0 + 2, wy(k), k == 1 ? cGold : cDim, 26, juce::Justification::centredRight); }
        const double x1 = P(q::p_x1), x2 = std::max(x1 * 1.05, P(q::p_x2)), w3[3] = { P(q::p_wl), P(q::p_wm), P(q::p_wh) }; juce::Path p; bool first = true;
        for (float X = X0 + 30; X < X0 + W - 4; X += 2) { const double f = G.xf(X), a = 1 / (1 + std::pow(f / x1, 6)), b = 1 / (1 + std::pow(x2 / f, 6)), wv = w3[0] * a + w3[2] * b + w3[1] * std::max(0.0, 1 - a - b); if (first) { p.startNewSubPath(X, wy(wv)); first = false; } else p.lineTo(X, wy(wv)); }
        g.setColour(cAcc.withAlpha(.25f)); g.strokePath(p, juce::PathStrokeType(6.f)); g.setColour(cAcc); g.strokePath(p, juce::PathStrokeType(2.f));
        const double fc[3] = { std::sqrt(30 * x1), std::sqrt(x1 * x2), std::sqrt(x2 * 16000) }; for (int b = 0; b < 3; ++b) { const float X = G.fx(fc[b]), Y = wy(st.vis[b].load()); g.setColour(cText); g.fillEllipse(X - 3.5f, Y - 3.5f, 7, 7); g.setColour(bandCol(b == 1 ? 5 : b == 2 ? 2 : 0)); g.drawEllipse(X - 5, Y - 5, 10, 10, 1.5f); }
        dispText(g, "stereo width over frequency, dots: what comes out", X0 + 34, Y0 + 9, cGold, W - 40);
    }
    else if (t == FX_image) // stereo field: live measurement or the settings (Display menu), same as FXDISP.image in the mockup
    {
        namespace q = fxp::image; const bool live = PI(q::p_view) == 0; const double sg = std::pow(10.0, P(q::p_side) / 20) / std::pow(10.0, P(q::p_mid) / 20);
        const double wid = live ? st.vis[1].load() : P(q::p_width) * sg, lean = live ? st.vis[2].load() : P(q::p_pan), corr = live ? st.vis[0].load() : juce::jlimit(-1.0, 1.0, 1 - wid * wid);
        const float cx = X0 + W / 2, cy = Y0 + H / 2 - 6, rad = std::min(W, H) * .30f; const double open = juce::jlimit(.04, 1.0, wid / 2 + .04), tilt = lean * .6;
        g.setColour(cGrid); g.drawEllipse(cx - rad, cy - rad, rad * 2, rad * 2, 1.f); g.fillRect(cx, cy - rad, 1.f, rad * 2);
        for (int k = 0; k < 9; ++k) { const float an = (float) (((k / 8.0 - .5) * open + tilt * .5) * juce::MathConstants<double>::pi); g.setColour((k == 4 ? cText : k < 4 ? cBlue : cPink).withAlpha(k == 4 ? .9f : .65f)); g.drawLine(cx, cy + rad * .9f, cx + std::sin(an) * rad * 1.5f, cy + rad * .9f - std::cos(an) * rad * 1.7f, k == 4 ? 2.f : 1.3f); }
        dispText(g, "L", cx - rad - 12, cy, cBlue, 10); dispText(g, "R", cx + rad + 6, cy, cPink, 10);
        const float mx0 = X0 + 34, mw = W - 68, my = Y0 + H - 22; g.setColour(cPanel); g.fillRect(mx0, my, mw, 7.f); juce::ColourGradient gr(cPink, mx0, 0, cAcc, mx0 + mw, 0, false); gr.addColour(.5, cGold); g.setGradientFill(gr); g.fillRect(mx0, my + 2, mw, 3.f);
        const float px = mx0 + (float) ((corr + 1) / 2) * mw; g.setColour(cText); g.fillRect(px - 1.5f, my - 3, 3.f, 13.f);
        dispText(g, juce::String(live ? "live field" : "settings") + "   width " + juce::String((int) std::lround(wid * 100)) + "%" + (std::abs(lean) > .05 ? juce::String("   leans ") + (lean < 0 ? "left" : "right") : juce::String()), X0 + 8, Y0 + 9, cGold, W - 14);
        dispText(g, corr > .3 ? "mono: fine" : corr > -.1 ? "mono: some loss" : "mono: cancels", X0 + 8, Y0 + H - 6, corr > .3 ? cAcc : corr > -.1 ? cGold : cPink, W - 14, juce::Justification::centred);
    }
    else if (t == FX_wider)
    {
        namespace q = fxp::wider; const int md = juce::jlimit(0, 5, PI(q::p_mode)); const double a = P(q::p_amt), w = P(q::p_width), corr = st.vis[0].load(); const float cx = X0 + W / 2, cy = Y0 + H / 2 - 6, rad = std::min(W, H) * .30f;
        // a simple picture of the stereo field: the wider the setting, the wider the fan
        const double open = juce::jlimit(.04, 1.0, (md == 0 ? .5 : .5 + a * .5) * w / 2 + .04); g.setColour(cGrid); g.drawEllipse(cx - rad, cy - rad, rad * 2, rad * 2, 1.f); g.fillRect(cx, cy - rad, 1.f, rad * 2);
        for (int k = 0; k < 7; ++k) { const float an = (float) ((k / 6.0 - .5) * open * juce::MathConstants<double>::pi); g.setColour((k == 3 ? cText : k < 3 ? cBlue : cPink).withAlpha(k == 3 ? .9f : .7f)); g.drawLine(cx, cy + rad * .9f, cx + std::sin(an) * rad * 1.5f, cy + rad * .9f - std::cos(an) * rad * 1.7f, k == 3 ? 2.f : 1.4f); }
        dispText(g, "L", cx - rad - 12, cy, cBlue, 10); dispText(g, "R", cx + rad + 6, cy, cPink, 10);
        const float mx0 = X0 + 34, mw = W - 68, my = Y0 + H - 22; g.setColour(cPanel); g.fillRect(mx0, my, mw, 7.f); juce::ColourGradient gr(cPink, mx0, 0, cAcc, mx0 + mw, 0, false); gr.addColour(.5, cGold); g.setGradientFill(gr); g.fillRect(mx0, my + 2, mw, 3.f);
        const float px = mx0 + (float) ((corr + 1) / 2) * mw; g.setColour(cText); g.fillRect(px - 1.5f, my - 3, 3.f, 13.f); dispText(g, "-1", mx0 - 18, my + 3, cDim, 16, juce::Justification::centredRight); dispText(g, "+1", mx0 + mw + 3, my + 3, cDim, 16);
        dispText(g, juce::String(sp.ps[q::p_mode].items[md]) + (md == 1 || md == 4 ? "  (cancels in mono: safe)" : md == 2 || md == 3 || md == 5 ? "  (check it in mono)" : ""), X0 + 8, Y0 + 9, cGold, W - 14);
        dispText(g, corr > .3 ? "mono: fine" : corr > -.1 ? "mono: some loss" : "mono: cancels", X0 + 8, Y0 + H - 6, corr > .3 ? cAcc : corr > -.1 ? cGold : cPink, W - 14, juce::Justification::centred);
    }
    else if (t == FX_voc)
    {
        namespace q = fxp::voc; static const int GI[8] = { q::p_g1, q::p_g2, q::p_g3, q::p_g4, q::p_g5, q::p_g6, q::p_g7, q::p_g8 }; const float x0 = X0 + 30, bw = (W - 36) / 8, top = Y0 + 16, bot = Y0 + H - 14; auto gy = [&](double db) { return bot - (float) ((juce::jlimit(-24.0, 12.0, db) + 24) / 36) * (bot - top); };
        for (int db : { 12, 0, -12, -24 }) { g.setColour(cGrid); g.fillRect(x0, gy(db), W - 36, 1.f); dispText(g, (db > 0 ? "+" : "") + juce::String(db), X0 + 2, gy(db), db ? cDim : cGold, 24, juce::Justification::centredRight); }
        const double lo = P(q::p_lo), hi = P(q::p_hi);
        for (int z = 0; z < 8; ++z) { const float X = x0 + z * bw; const double gdb = P(GI[z]); const float y = gy(gdb), y0 = gy(0); g.setColour(cPanel); g.fillRect(X + 2, top, bw - 4, bot - top); const float lv = st.vis[z].load(); g.setColour(cAcc.withAlpha(.30f)); g.fillRect(X + 2, bot - lv * (bot - top), bw - 4, lv * (bot - top));
            g.setColour(bandCol(z % 2 ? 4 : 0)); g.fillRect(X + 2, std::min(y, y0), bw - 4, std::max(2.f, std::fabs(y - y0))); g.setColour(cText); g.fillRect(X + 2, y - 1, bw - 4, 2.f); dispText(g, hzText(lo * std::pow(hi / lo, z / 7.0)), X, Y0 + H - 6, cDim, bw, juce::Justification::centred); }
        static const int VN[4] = { 8, 12, 16, 24 }; dispText(g, juce::String(VN[juce::jlimit(0, 3, PI(q::p_bands))]) + " bands in 8 zones: drag a bar to set its level, the glow is the sound", X0 + 34, Y0 + 9, cGold, W - 40);
    }
    else if (t == FX_pump) { namespace q = fxp::pump; const double d = P(q::p_depth), rl = P(q::p_release); motion({ { [=](double u) { const double p = std::fmod(u * 2, 1.0); return juce::jlimit(0.0, 1.0, 1 - d * std::pow(juce::jlimit(0.0, 1.0, 1 - p / std::max(rl, .05)), 1.5)); }, cGold, 1.f, true } }, std::fmod(now * bpm / 60 / kSyncDiv[PI(q::p_div) + 1], 1.0), "level over two beats of the pump", ""); }
    else if (t == FX_tgate) { const float sw = (W - 8) / 16, top = Y0 + 16, bot = Y0 + H - 16, hh = bot - top; const double gd = st.p[fxp::tgate::p_decay].load();
        for (int k = 0; k < 16; ++k) { const float lv = st.pat[k].load(), dd = (float) juce::jlimit(0.0, 1.0, st.dec[k].load() + gd), x0 = X0 + 4 + k * sw + 2, x1 = x0 + sw - 4;
            if (lv <= 0) { g.setColour(cLine.withAlpha(.6f)); g.fillRect(x0, bot - 6, sw - 4, 6.f); }
            else { juce::Path pth; pth.startNewSubPath(x0, bot); for (int j = 0; j <= 8; ++j) { const float f = j / 8.f; pth.lineTo(x0 + (x1 - x0) * f, bot - hh * lv * (dd > 0 ? std::pow(2.0, -f / (4 * std::pow(.01, (double) dd))) : 1.0)); } pth.lineTo(x1, bot); pth.closeSubPath(); g.setColour(cAcc.withAlpha(.95f)); g.fillPath(pth); }
            if ((k % 4) == 0) dispText(g, juce::String(k / 4 + 1), x0, Y0 + H - 4, cDim, 20); }
        cap("click: on or off; drag: level; shift or right drag: decay"); }
    else if (t == FX_split)
    {
        namespace q = fxp::split; const bool msm = PI(q::p_mode) == 1;
        { const char* ml[2] = { "Frequency", "Mid / Side" }; for (int k = 0; k < 2; ++k) { const auto br = rc(X0 + W - 150 + k * 72.f, Y0 + 5, 70, 16); paintBox(g, br, (msm ? 1 : 0) == k ? cSelBg : cBtn, (msm ? 1 : 0) == k ? cLilac : cLine, 3); paintText(g, ml[k], br, (msm ? 1 : 0) == k ? cMist : cDim, font(10, 600)); } }
        if (msm) { for (int j = 0; j < 2; ++j) { const float xa = X0 + 8 + j * (W - 16) / 2, xb = xa + (W - 16) / 2 - 6; const auto col = bandCol(j ? 5 : 0); g.setColour(col.withAlpha(.18f)); g.fillRect(xa, Y0 + 30, xb - xa, H - 44); const float hg = (float) juce::jlimit(0.0, 1.0, (toDb(st.bandMeter[j].load()) + 60) / 60) * (H - 56); g.setColour(col); g.fillRect(xa + 6, Y0 + H - 14 - hg, xb - xa - 12, hg);
                const auto br = rc(xa + 2, Y0 + 32, xb - xa - 4, 16); paintBox(g, br, cBtn, col, 3); paintText(g, juce::String(j ? "Side: the stereo edges" : "Mid: the centre") + " (" + juce::String((int) n->bands[j].size()) + ") >", br, cText, font(9.5f)); }
            dispText(g, "click a part to open its own effect chain", X0 + 8, Y0 + 13, cGold, W - 170); g.restoreState(); return; }
        EqGeom G; G.r = r; freqGrid(g, G); const int nb = st.nb.load(); const double ed2[5] = { 20, P(q::p_x1), P(q::p_x2), P(q::p_x3), 20000 };
        for (int j = 0; j < nb; ++j) { const double lo = j == 0 ? 20 : ed2[j], hi = j == nb - 1 ? 20000 : ed2[j + 1]; const float xa = G.fx(lo), xb = G.fx(hi); const auto col = bandCol(j == 1 ? 5 : j == 2 ? 2 : j == 3 ? 3 : 0); g.setColour(col.withAlpha(.22f)); g.fillRect(xa, Y0 + 30, xb - xa, H - 44);
            const float hg = (float) juce::jlimit(0.0, 1.0, (toDb(st.bandMeter[j].load()) + 60) / 60) * (H - 48); g.setColour(col); g.fillRect(xa + 2, Y0 + H - 14 - hg, xb - xa - 4, hg);
            const auto br = rc(xa + 2, Y0 + 32, std::max(30.f, xb - xa - 4), 16); paintBox(g, br, cBtn, col, 3); paintText(g, "Band " + juce::String(j + 1) + " (" + juce::String((int) n->bands[j].size()) + ") >", br, cText, font(9.5f)); }
        dispText(g, "BANDS", X0 + 8, Y0 + 13, cDim, 40); for (int k = 0; k < 3; ++k) { const auto br = rc(X0 + 48 + k * 26.f, Y0 + 5, 24, 16); paintBox(g, br, nb == k + 2 ? cSelBg : cBtn, nb == k + 2 ? cLilac : cLine, 3); paintText(g, juce::String(k + 2), br, nb == k + 2 ? cMist : cDim, font(10, 600)); }
        dispText(g, "click a band to open its own chain", X0 + 134, Y0 + 13, cGold, W - 300);
    }
    else
    {   // everything else: the sound after the master and, when the effect has one, its gain meter
        const float* sc = ed.proc.engine->scope; const int spz = ed.proc.engine->sp; juce::Path p; const int np = 512; for (int i = 0; i < np; ++i) { const float v = sc[(spz - np + i + 2048) & 2047]; const float x = X0 + 4 + (W - 8) * i / (np - 1.f), y = Y0 + H / 2 - juce::jlimit(-1.f, 1.f, v) * (H / 2 - 12); if (i) p.lineTo(x, y); else p.startNewSubPath(x, y); }
        g.setColour(cGrid); g.fillRect(X0 + 4, Y0 + H / 2, W - 8, 1.f); g.setColour(cBlue); g.strokePath(p, juce::PathStrokeType(1.3f)); cap(juce::String(sp.name) + ": the sound after the master", cDim);
        const double gr = std::fabs((double) st.meter.load()); if (gr > .05) { g.setColour(cPink); g.fillRect(X0 + W - 12, Y0 + 4, 6.f, (float) std::min(1.0, gr / 24) * (H - 8)); }
    }
    g.restoreState();
}
} // namespace

struct Ed::FxPage : public juce::Component
{
    // ---- one rack strip
    struct Strip : public juce::Component
    {
        FxPage& pg; NodeP n; juce::OwnedArray<Widget> ctl; struct Box { juce::Rectangle<float> r; juce::String label; }; std::vector<Box> boxes; std::vector<std::pair<juce::Rectangle<float>, juce::String>> caps;
        int hot = -1, drag = -1; bool inner = false;
        static constexpr float kNameW = 124, kDispX = 142, kDispW = 320, kDispH = 150, kGX = 474;
        juce::Rectangle<float> disp() const { return rc(kDispX, 10, kDispW, kDispH); }
        Strip(FxPage& p, NodeP node, int width, bool in) : pg(p), n(std::move(node)), inner(in)
        {
            const auto& sp = kFx[n->type]; const auto& ui = FxUi::get(); const float right = (float) width - (sp.mixIdx >= 0 ? 84.f : 10.f); float x = kGX, y = 10, rowH = 0; std::vector<bool> used((size_t) sp.np, false);
            auto addGroup = [&](const juce::String& label, const std::vector<int>& idx) {
                auto shortLabel = [&](int i) { auto b = bindFx(n, i); if (b.label.startsWithIgnoreCase(label + " ")) b.label = b.label.substring(label.length() + 1); if (b.label.equalsIgnoreCase("threshold")) b.label = "Thresh"; return b.label; };
                float gw = 8; for (int i : idx) gw += sp.ps[i].kind == PK::List ? 90.f : (shortLabel(i).length() > 11 ? 80.f : shortLabel(i).length() > 7 ? 60.f : 46.f); gw = std::max(gw, 44.f); const float gh = 90;
                if (x + gw > right && x > kGX) { x = kGX; y += rowH + 6; rowH = 0; } boxes.push_back({ rc(x, y, gw, gh), label }); float cx = x + 4;
                for (int i : idx) { auto b = bindFx(n, i); if (b.label.startsWithIgnoreCase(label + " ")) b.label = b.label.substring(label.length() + 1); if (b.label.equalsIgnoreCase("threshold")) b.label = "Thresh"; const bool isList = sp.ps[i].kind == PK::List;
                    auto* w = ctl.add(new Widget(pg.ed, isList ? 's' : 'k', b)); addAndMakeVisible(w);
                    if (isList) { caps.push_back({ rc(cx + 2, y + 34, 86, 10), b.label.toUpperCase() }); w->setBounds((int) cx + 2, (int) y + 46, 86, 22); cx += 90; } else { const int kw = b.label.length() > 11 ? 80 : b.label.length() > 7 ? 60 : 46; w->setBounds((int) cx, (int) y + 15, kw, 73); cx += kw; } } // long names get a wider cell so the labels do not run into each other
                x += gw + 6; rowH = std::max(rowH, gh);
            };
            for (auto& gdef : ui.groups[n->type]) { std::vector<int> idx; for (int i : gdef.idx) if ((sp.mixIdx < 0 || i < sp.mixIdx || i > sp.mixIdx + 2) && !used[(size_t) i]) { idx.push_back(i); used[(size_t) i] = true; } if (!idx.empty()) addGroup(gdef.label, idx); }
            { std::vector<int> rest; for (int i = 0; i < sp.np; ++i) if ((sp.mixIdx < 0 || i < sp.mixIdx || i > sp.mixIdx + 2) && !used[(size_t) i]) rest.push_back(i); if (!rest.empty()) addGroup("More", rest); }
            if (sp.mixIdx >= 0) { auto b = bindFx(n, sp.mixIdx); b.label = "MIX"; auto* w = ctl.add(new Widget(pg.ed, 'k', b)); addAndMakeVisible(w); w->setBounds(width - 70, 10, 54, 72);
                const char* ml[2] = { "MID", "SIDE" }; for (int k = 0; k < 2; ++k) { auto b2 = bindFx(n, sp.mixIdx + 1 + k); b2.label = ml[k]; auto* w2 = ctl.add(new Widget(pg.ed, 'k', b2)); addAndMakeVisible(w2); w2->setBounds(width - 82 + k * 40, 84, 40, 74); } }
            setSize(width, (int) std::max(172.f, y + rowH + 10)); setMouseCursor(juce::MouseCursor::NormalCursor);
        }
        juce::Rectangle<float> sayR() const { return rc(10, 98, kNameW - 16, 20); } // Talk Box: type a word
        juce::Rectangle<float> typeLR() const { return rc(8, 28, 14, 17); } juce::Rectangle<float> typeR() const { return rc(23, 28, kNameW - 38, 17); } juce::Rectangle<float> typeRR() const { return rc(kNameW - 14, 28, 14, 17); }
        juce::Rectangle<float> ledR() const { return rc(10, 13, 11, 11); } juce::Rectangle<float> onR() const { return rc(10, 48, 40, 20); } juce::Rectangle<float> preR() const { return rc(54, 48, 58, 20); } juce::Rectangle<float> miniR(int k) const { return rc(10 + k * 20.f, 74, 17, 17); }
        void paint(juce::Graphics& g) override
        {
            const auto& sp = kFx[n->type]; const bool on = n->st->on.load(), sel = pg.sel == n->id; const auto b = getLocalBounds().toFloat();
            paintBox(g, b, juce::Colour(0xff1b1c21), sel ? cAcc : cLine, 7); { int ci = 0; for (int k = 0; k < kNumFxCats; ++k) if (juce::String(kFxCats[k]) == sp.cat) ci = k; g.setColour(bandCol(ci).withAlpha(on ? .95f : .4f)); g.fillRoundedRectangle(b.getX() + 8, b.getY() + 1, b.getWidth() - 16, 3, 1.5f); } if (sel) { g.setColour(cAcc); g.fillRoundedRectangle(b.getX() + 1, b.getY() + 6, 3, b.getHeight() - 12, 1.5f); }
            const float al = on ? 1.f : .5f; g.setColour(on ? cAcc : cLine); g.fillEllipse(ledR()); paintText(g, sp.cat, rc(27, 8, kNameW - 20, 20), cText.withMultipliedAlpha(al), font(15, 700), juce::Justification::centredLeft);
            if (inner) paintText(g, juce::String(sp.name) + "  (in a band)", rc(10, 30, kNameW, 12), cDim, font(9, 400, false, .8f), juce::Justification::centredLeft);
            else { paintBox(g, typeR(), cBtn, cLine); paintText(g, sp.name, typeR().withTrimmedLeft(4).withTrimmedRight(4), cText, font(11, 600), juce::Justification::centredLeft); // Type menu: the other types of this family
                   paintBox(g, typeLR(), cBtn, cLine); paintText(g, "<", typeLR(), cText, font(11)); paintBox(g, typeRR(), cBtn, cLine); paintText(g, ">", typeRR(), cText, font(11)); }
            paintBox(g, onR(), on ? cSelBg : cBtn, on ? cLilac : cLine); paintText(g, on ? "On" : "Off", onR(), on ? cMist : cDim, font(11)); paintBox(g, preR(), cBtn, cLine); paintText(g, "Presets", preR(), cText, font(11)); if (n->type == FX_talk && !inner) { paintBox(g, sayR(), cBtn, cLine); paintText(g, "Say a word...", sayR(), cText, font(11)); }
            static const char* mt[3] = { "^", "v", "x" }; for (int k = 0; k < 3; ++k) { paintBox(g, miniR(k), cPanel, cLine, 3); paintText(g, mt[k], miniR(k), cDim, font(10, 400, true)); }
            g.saveState(); if (!on) g.setOpacity(.5f); paintFxDisplay(g, disp(), n, pg.ed, hot); g.restoreState(); if (freqAxisDrawn() && hoverX >= 0) { EqGeom G; G.r = disp(); paintFreqHover(g, disp(), hoverX, G.xf(hoverX)); }
            for (auto& bx : boxes) { paintBox(g, bx.r, cPanel, cLine, 6); paintText(g, bx.label.toUpperCase(), rc(bx.r.getX() + 6, bx.r.getY() + 3, bx.r.getWidth() - 8, 11), cGold, font(9, 400, false, .6f), juce::Justification::centredLeft); }
            for (auto& c2 : caps) paintText(g, c2.second, c2.first, cDim, font(9, 400, false, .4f), juce::Justification::centredLeft);
            if (sp.mixIdx >= 0) { g.setColour(cLine); g.fillRect((float) getWidth() - 82, 12.f, 1.f, 126.f); }
        }
        int eqHit(juce::Point<float> p) const { if (! isEqType(n->type) && n->type != FX_deq) return -1; EqGeom G; G.r = disp(); EqBand B[6]; const int nb = eqBands(n->type, B); int best = -1; float bd = 14;
            for (int i = 0; i < nb; ++i) { const float X = G.fx(n->st->p[B[i].f].load()), Y = juce::jlimit(G.r.getY() + 5, G.r.getBottom() - 15, G.toY(B[i].g >= 0 ? n->st->p[B[i].g].load() : 0.f)); const float d = p.getDistanceFrom({ X, Y }); if (d < bd) { bd = d; best = i; } } return best; }
        void setP(int i, double v) { if (i < 0) return; const auto& ps = kFx[n->type].ps[i]; n->st->p[i] = (float) juce::jlimit((double) ps.mn, (double) ps.mx, v); }
        void vocDrag(juce::Point<float> p) { namespace q = fxp::voc; static const int GI[8] = { q::p_g1, q::p_g2, q::p_g3, q::p_g4, q::p_g5, q::p_g6, q::p_g7, q::p_g8 }; const auto d = disp(); const float x0 = d.getX() + 30, bw = (d.getWidth() - 36) / 8, top = d.getY() + 16, bot = d.getBottom() - 14;
            const int z = juce::jlimit(0, 7, (int) ((p.x - x0) / bw)); double db = (double) (bot - p.y) / (bot - top) * 36 - 24; if (std::fabs(db) < 1) db = 0; setP(GI[z], db); repaint(); }
        int sdRow = 0; void sdDrag(juce::Point<float> p) { const auto d = disp(); const float x0 = d.getX() + 22, bw = (d.getWidth() - 28) / 8, top = sdRow ? d.getY() + d.getHeight() / 2 + 8 : d.getY() + 16, bot = sdRow ? d.getBottom() - 6 : d.getY() + d.getHeight() / 2 - 4; const int j = juce::jlimit(0, 7, (int) ((p.x - x0) / bw)); setP((sdRow ? fxp::sdelay::p_bt : fxp::sdelay::p_at) + 6 + j, juce::jlimit(0.0, 1.0, (double) (bot - p.y) / (bot - top))); repaint(); }
        bool grab = false; juce::Point<float> grabAt;
        float hoverX = -1;
        void mouseMove(const juce::MouseEvent& e) override { { const float hx = disp().contains(e.position) ? e.position.x : -1.f; if (hx != hoverX) { hoverX = hx; repaint(); } } const int h = disp().contains(e.position) ? eqHit(e.position) : -1; if (h != hot) { hot = h; repaint(); } }
        void mouseExit(const juce::MouseEvent&) override { if (hoverX >= 0) { hoverX = -1; repaint(); } if (drag < 0 && hot >= 0) { hot = -1; repaint(); } }
        void mouseDown(const juce::MouseEvent& e) override
        {
            const auto p = e.position; if (pg.sel != n->id) { pg.sel = n->id; pg.repaint(); if (auto* pc = getParentComponent()) pc->repaint(); }
            if (e.mods.isPopupMenu()) { pg.fxMenu(n, this, inner); return; }
            if (!inner && (typeLR().contains(p) || typeRR().contains(p) || typeR().contains(p))) { const auto fam = FxPage::famOf(n->type); const int cur = std::max(0, fam.indexOf(n->type)); const auto id = n->id; juce::Component::SafePointer<FxPage> sp2(&pg);
                if (typeR().contains(p)) { juce::PopupMenu m; m.addSectionHeader(juce::String(kFx[n->type].cat) + " types"); for (int k = 0; k < fam.size(); ++k) m.addItem(k + 1, kFx[fam[k]].name, true, fam[k] == n->type);
                    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(typeR().toNearestInt())), [sp2, id, fam](int r) { if (sp2 != nullptr && r > 0) sp2->switchType(id, fam[r - 1]); }); }
                else { const int nt = fam[(cur + (typeLR().contains(p) ? -1 : 1) + fam.size()) % fam.size()]; juce::MessageManager::callAsync([sp2, id, nt] { if (sp2 != nullptr) sp2->switchType(id, nt); }); }
                return; }
            if (ledR().expanded(3).contains(p) || onR().contains(p)) { n->st->on = !n->st->on.load(); repaint(); pg.repaint(); return; }
            if (n->type == FX_talk && !inner && sayR().contains(p)) { // Say: a word becomes up to eight vowel shapes in Steps mode (same as sayBox in the mockup)
                auto* w = new juce::AlertWindow("Say a word", "The Talk Box steps through its sounds, up to eight. Vowels stay vowels, consonants become the closest mouth shape.", juce::MessageBoxIconType::NoIcon);
                w->addTextEditor("t", "", "Word"); w->addButton("Say", 1, juce::KeyPress(juce::KeyPress::returnKey)); w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
                juce::Component::SafePointer<Strip> self(this);
                w->enterModalState(true, juce::ModalCallbackFunction::create([self, w](int r) { if (r == 1 && self != nullptr) self->say(w->getTextEditorContents("t")); }), true); return; }
            if (preR().contains(p)) { pg.modPresetMenu(n, this, localAreaToGlobal(preR().toNearestInt())); return; }
            for (int k = 0; k < 3; ++k) if (miniR(k).contains(p)) { const auto id = n->id; const bool in = inner; juce::Component::SafePointer<FxPage> sp2(&pg); juce::MessageManager::callAsync([sp2, id, k, in] { if (sp2 != nullptr) sp2->moveNode(id, k, in); }); return; }
            if (!disp().contains(p)) { grab = p.x < kDispX && !inner; grabAt = p; return; } const auto d = disp();
            if (n->type == FX_voc) { drag = 100; vocDrag(p); return; }
            if (n->type == FX_sdelay) { drag = 101; sdRow = p.y < d.getY() + d.getHeight() / 2 + 2 ? 0 : 1; sdDrag(p); return; }
            if (isEqType(n->type) || n->type == FX_deq) { drag = eqHit(p); hot = drag; repaint(); return; }
            if (n->type == FX_squeeze) { ottHit(p); drag = 103; return; }
            if (n->type == FX_tgate) { gateDec = e.mods.isShiftDown() || e.mods.isPopupMenu(); gateMoved = false; gateK = gateStep(p); drag = 102; if (gateDec) gateDrag(p); return; }
            if (n->type == FX_split) { for (int k = 0; k < 2; ++k) if (rc(d.getX() + d.getWidth() - 150 + k * 72.f, d.getY() + 5, 70, 16).contains(p)) { setP(fxp::split::p_mode, k); repaint(); return; }
                if ((int) std::lround(n->st->p[fxp::split::p_mode].load()) == 1) { if (p.y > d.getY() + 28) { const int j = p.x < d.getCentreX() ? 0 : 1; const auto id = n->id; juce::Component::SafePointer<FxPage> sp2(&pg); juce::MessageManager::callAsync([sp2, id, j] { if (sp2 != nullptr) { sp2->path.push_back({ id, j }); sp2->sel.clear(); sp2->rebuild(); } }); } return; }
                for (int k = 0; k < 3; ++k) if (rc(d.getX() + 48 + k * 26.f, d.getY() + 5, 24, 16).contains(p)) { n->st->nb = k + 2; repaint(); return; }
                EqGeom G; G.r = d; const int nb = n->st->nb.load(); const double ed2[5] = { 20, n->st->p[fxp::split::p_x1].load(), n->st->p[fxp::split::p_x2].load(), n->st->p[fxp::split::p_x3].load(), 20000 };
                for (int j = 0; j < nb; ++j) { const float xa = G.fx(j == 0 ? 20 : ed2[j]), xb = G.fx(j == nb - 1 ? 20000 : ed2[j + 1]); if (p.x >= xa && p.x < xb && p.y > d.getY() + 28) { const auto id = n->id; juce::Component::SafePointer<FxPage> sp2(&pg); juce::MessageManager::callAsync([sp2, id, j] { if (sp2 != nullptr) { sp2->path.push_back({ id, j }); sp2->sel.clear(); sp2->rebuild(); } }); return; } } }
        }
        void mouseDrag(const juce::MouseEvent& e) override
        {
            if (grab) { if (pg.dragId.empty() && e.position.getDistanceFrom(grabAt) < 6) return; pg.dragMove(n->id, e.getEventRelativeTo(&pg).position); return; }
            if (drag == 102) { gateMoved = true; gateDrag(e.position); return; }
            if (drag == 103) { ottDrag(e.position); return; }
            if (drag == 100) { vocDrag(e.position); return; } if (drag == 101) { sdDrag(e.position); return; }
            if (drag < 0) return; EqGeom G; G.r = disp(); EqBand B[6]; eqBands(n->type, B); const auto& b = B[drag]; setP(b.f, G.xf(e.position.x));
            if (b.g >= 0) { const double db = G.toDb(e.position.y); if (b.r >= 0 && e.mods.isShiftDown()) setP(b.r, db - n->st->p[b.g].load()); else setP(b.g, db); } repaint();
        }
        void say(const juce::String& txt)
        {
            namespace q = fxp::talk; static const char* L = "aeiyouwmbpqnlrszctdkgjxhfv"; static const double V[] = { 0, 1, 2, 2, 3, 4, 4, 4, 4, 4, 4, 3.4, 3.2, 3.6, 1.6, 1.6, 1.6, 1.6, 1.6, 1.6, 1.6, 1.6, 1.6, .4, 2.4, 2.4 };
            std::vector<double> c; for (auto ch : txt.toLowerCase()) { const char* f = std::strchr(L, (int) ch); if (f == nullptr || ch == 0) continue; const double v = V[f - L]; if (!c.empty() && c.back() == v) continue; c.push_back(v); if (c.size() >= 8) break; }
            if (c.size() < 2) return; const int sk[8] = { q::p_s1, q::p_s2, q::p_s3, q::p_s4, q::p_s5, q::p_s6, q::p_s7, q::p_s8 };
            for (size_t k = 0; k < c.size(); ++k) setP(sk[k], c[k]); setP(q::p_steps, (double) c.size()); setP(q::p_mode, 1); repaint();
        }
        // OTT: drag a band up or down for its level, a dotted border left or right for its split (same as the mockup)
        int ottB = -1; bool ottSplit = false; juce::Point<float> ottP0; double ottV0 = 0;
        void ottHit(juce::Point<float> p) { namespace q = fxp::squeeze; const auto d = disp(); const float bw = (d.getWidth() - 50) / 3; ottP0 = p; ottSplit = false; ottB = -1;
            for (int b = 0; b < 2; ++b) if (std::abs(p.x - (d.getX() + 38 + (b + 1) * bw - 4)) < 6) { ottSplit = true; ottB = b; }
            if (!ottSplit) ottB = juce::jlimit(0, 2, (int) ((p.x - d.getX() - 38) / bw));
            const int k = ottSplit ? (ottB == 0 ? q::p_xlo : q::p_xhi) : (ottB == 0 ? q::p_lowg : ottB == 1 ? q::p_midg : q::p_highg); ottV0 = n->st->p[k].load(); }
        void ottDrag(juce::Point<float> p) { namespace q = fxp::squeeze; if (ottB < 0) return;
            if (ottSplit) setP(ottB == 0 ? q::p_xlo : q::p_xhi, ottV0 * std::pow(2.0, (p.x - ottP0.x) / 40.0));
            else setP(ottB == 0 ? q::p_lowg : ottB == 1 ? q::p_midg : q::p_highg, std::round((ottV0 - (p.y - ottP0.y) / 4.0) * 2) / 2); repaint(); }
        // trance gate: click toggles a step, drag sets each step's level, Shift-drag or right-drag sets each step's decay (same as the mockup)
        int gateK = -1; bool gateDec = false, gateMoved = false;
        int gateStep(juce::Point<float> p) const { const auto d = disp(); return juce::jlimit(0, 15, (int) ((p.x - d.getX() - 4) / ((d.getWidth() - 8) / 16))); }
        void gateDrag(juce::Point<float> p) { const auto d = disp(); const int k = gateStep(p); const float H = d.getHeight(), y = juce::jlimit(0.f, 1.f, 1.f - ((p.y - d.getY()) - 16.f) / (H - 32.f)), v = std::round(y * 20.f) / 20.f; if (gateDec) n->st->dec[k] = v; else n->st->pat[k] = v; repaint(); }
        void mouseUp(const juce::MouseEvent& e) override { if (drag == 102 && !gateDec && !gateMoved && gateK >= 0) { n->st->pat[gateK] = n->st->pat[gateK].load() > 0 ? 0.f : 1.f; repaint(); } drag = -1; if (grab) { grab = false; if (!pg.dragId.empty()) { juce::Component::SafePointer<FxPage> sp2(&pg); const auto pos = e.getEventRelativeTo(&pg).position; juce::MessageManager::callAsync([sp2, pos] { if (sp2 != nullptr) sp2->dragEnd(pos); }); } } }
        void mouseDoubleClick(const juce::MouseEvent& e) override { if (n->type == FX_voc && disp().contains(e.position)) { namespace q = fxp::voc; for (int gi : { q::p_g1, q::p_g2, q::p_g3, q::p_g4, q::p_g5, q::p_g6, q::p_g7, q::p_g8 }) setP(gi, 0); repaint(); return; } const int h = eqHit(e.position); if (h < 0) return; EqBand B[6]; eqBands(n->type, B); setP(B[h].g, 0); if (B[h].r >= 0) setP(B[h].r, 0); repaint(); }
        void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
        { const int h = disp().contains(e.position) ? eqHit(e.position) : -1; if (h >= 0) { EqBand B[6]; eqBands(n->type, B); if (B[h].q >= 0) { setP(B[h].q, n->st->p[B[h].q].load() * (w.deltaY > 0 ? 1.12 : 1 / 1.12)); repaint(); } return; } juce::Component::mouseWheelMove(e, w); }
        void tick() { for (auto* w : ctl) w->tick(); repaint(disp().getSmallestIntegerContainer()); }
    };
    struct Rack : public juce::Component { void paint(juce::Graphics&) override {} };

    Ed& ed; int bus = 10; std::vector<std::pair<std::string, int>> path; std::string sel; juce::OwnedArray<Strip> strips; juce::Viewport vp; Rack rack;
    explicit FxPage(Ed& e) : ed(e)
    {
        setBounds((int) kPageX, (int) kPageY, (int) kPageW, (int) kPageH); addAndMakeVisible(vp); vp.setViewedComponent(&rack, false); vp.setScrollBarsShown(false, false, true, false); // no scrollbar, but the wheel still scrolls the rack (same as the mockup)
        vp.setBounds(248, 78, (int) kPageW - 256, (int) kPageH - 90); rebuild();
    }
    static std::vector<NodeP> listAt(const std::vector<NodeP>& root, const std::vector<std::pair<std::string, int>>& p, size_t d) { if (d == p.size()) return root; for (auto& n : root) if (n->id == p[d].first) return listAt(n->bands[p[d].second], p, d + 1); return {}; }
    static std::vector<NodeP> withList(const std::vector<NodeP>& root, const std::vector<std::pair<std::string, int>>& p, size_t d, const std::vector<NodeP>& nl)
    { if (d == p.size()) return nl; auto out = root; for (auto& n : out) if (n->id == p[d].first) { auto cp = std::make_shared<FxNode>(*n); cp->bands[p[d].second] = withList(n->bands[p[d].second], p, d + 1, nl); n = cp; } return out; }
    std::vector<NodeP> list() const { return listAt(ed.proc.chains[bus], path, 0); }
    // families: the types of the family a type belongs to, in menu order (hidden types only when it is the current one)
    static juce::Array<int> famOf(int t)
    {
        juce::Array<int> out; const juce::String me(kFx[t].type); const auto hid = juce::StringArray::fromTokens(kFxHidden, " ", "");
        for (int f = 0; f < kNumFxCats; ++f) { const auto toks = juce::StringArray::fromTokens(kFxFamTypes[f], " ", ""); if (!toks.contains(me)) continue;
            for (auto& tk : toks) if (tk == me || !hid.contains(tk)) for (int i = 0; i < kNumFxTypes; ++i) if (tk == kFx[i].type) out.add(i); }
        if (out.isEmpty()) out.add(t); return out;
    }
    static int famDefault(int f) { const auto hid = juce::StringArray::fromTokens(kFxHidden, " ", ""); for (auto& tk : juce::StringArray::fromTokens(kFxFamTypes[f], " ", "")) if (!hid.contains(tk)) for (int i = 0; i < kNumFxTypes; ++i) if (tk == kFx[i].type) return i; return -1; }
    void switchType(const std::string& id, int t) { auto l = list(); for (auto& x : l) if (x->id == id) { if (x->type == t) return; if (auto nn = ed.proc.makeNode(kFx[t].type)) { nn->st->on = x->st->on.load(); const FxSpec& A = kFx[x->type]; const FxSpec& B = kFx[t]; // a knob with the same name and range keeps its setting (EQ modes share every knob)
                for (int j = 0; j < B.np; ++j) for (int i = 0; i < A.np; ++i) if (std::string(A.ps[i].key) == B.ps[j].key && A.ps[i].mn == B.ps[j].mn && A.ps[i].mx == B.ps[j].mx) nn->st->p[j] = x->st->p[i].load();
                x = nn; setList(l); } return; } }
    void setList(const std::vector<NodeP>& l) { ed.proc.chains[bus] = withList(ed.proc.chains[bus], path, 0, l); ed.proc.commitChains(); rebuild(); }
    juce::Rectangle<float> busRect(int i) const { static const float w[11] = {44, 40, 40, 28, 28, 28, 28, 28, 28, 36, 46}; float x = 110; for (int k = 0; k < i; ++k) x += w[k] + 2; return rc(x, 12, w[i], 22); }
    juce::Rectangle<float> chainPreR() const { return rc(kPageW - 96, 11, 86, 24); }
    static constexpr int kTabs = 11; static int busOf(int i) { static const int m[kTabs] = {10, 8, 9, 0, 1, 2, 4, 5, 6, 3, 7}; return m[i]; } // tab order: Main, FX 1, FX 2, A to F, Sub, Noise
    juce::Rectangle<float> rowRect(int i) const { return rc(10, 100 + i * 32.f, 212, 27); }
    juce::Rectangle<float> addRect() const { return rc(10, 100 + (float) list().size() * 32.f + 2, 212, 22); }
    void moveNode(const std::string& id, int k, bool) { auto l = list(); for (int i = 0; i < (int) l.size(); ++i) if (l[(size_t) i]->id == id) { if (k == 0 && i > 0) std::swap(l[(size_t) i], l[(size_t) i - 1]); else if (k == 1 && i + 1 < (int) l.size()) std::swap(l[(size_t) i], l[(size_t) i + 1]); else if (k == 2) { l.erase(l.begin() + i); if (sel == id) sel.clear(); } else return; setList(l); return; } }
    // ---- drag and drop: move an effect inside its chain, or drop it on a tab at the top to move it to another chain
    std::string dragId; juce::Point<float> dragPos; juce::Point<float> rowDown; std::string rowId;
    int dropIndex(juce::Point<float> p) const
    {
        const auto l = list(); if (p.x < 236) return juce::jlimit(0, (int) l.size(), (int) std::lround((p.y - 100) / 32.f));
        const float y = p.y - (float) vp.getY() + (float) vp.getViewPositionY(); int i = 0; for (auto* s : strips) { if (y < s->getY() + s->getHeight() / 2) return i; ++i; } return i;
    }
    int dropBus(juce::Point<float> p) const { if (!path.empty()) return -1; for (int i = 0; i < kTabs; ++i) if (busRect(i).expanded(2, 6).contains(p)) return busOf(i); return -1; }
    void dragMove(const std::string& id, juce::Point<float> p) { dragId = id; dragPos = p; repaint(); }
    void dragEnd(juce::Point<float> p)
    {
        const std::string id = dragId; dragId.clear(); if (id.empty()) { repaint(); return; } auto l = list(); int from = -1; for (int i = 0; i < (int) l.size(); ++i) if (l[(size_t) i]->id == id) from = i; if (from < 0) { repaint(); return; }
        const int nb = dropBus(p);
        if (nb >= 0) { if (nb != bus) { auto node = l[(size_t) from]; l.erase(l.begin() + from); ed.proc.chains[bus] = l; ed.proc.chains[nb].push_back(node); ed.proc.commitChains(); bus = nb; sel = id; vp.setViewPosition(0, 0); rebuild(); scrollTo(id); } else repaint(); return; }
        if (p.y < 60) { repaint(); return; } int to = dropIndex(p); if (to > from) --to; to = juce::jlimit(0, (int) l.size() - 1, to); if (to == from) { repaint(); return; }
        auto node = l[(size_t) from]; l.erase(l.begin() + from); l.insert(l.begin() + to, node); sel = id; setList(l);
    }
    void paintOverChildren(juce::Graphics& g) override
    {
        if (dragId.empty()) return; const auto l = list(); juce::String nm; for (auto& n : l) if (n->id == dragId) nm = kFx[n->type].name; const int nb = dropBus(dragPos);
        if (path.empty()) for (int i = 0; i < kTabs; ++i) { g.setColour(busOf(i) == nb ? cAcc : cAcc.withAlpha(.35f)); g.drawRoundedRectangle(busRect(i).expanded(1), 5, busOf(i) == nb ? 2.f : 1.f); }
        if (nb < 0 && dragPos.y > 60) { const int di = dropIndex(dragPos); g.setColour(cAcc); g.fillRect(10.f, 100 + di * 32.f - 3, 212.f, 2.f); float ry = (float) vp.getY() - (float) vp.getViewPositionY(); if (di < strips.size()) ry += strips[di]->getY() - 4; else if (strips.size() > 0) ry += strips.getLast()->getBottom() + 3; if (ry > vp.getY() - 2 && ry < vp.getBottom()) g.fillRect((float) vp.getX(), ry, (float) vp.getWidth() - 12, 3.f); }
        const auto lab = rc(dragPos.x + 12, dragPos.y - 10, 170, 20); paintBox(g, lab, cSelBg, cAcc, 4); paintText(g, nm + (nb >= 0 ? "  > move to this chain" : "  > drop to place"), lab, cMist, font(11));
    }
    void mouseDrag(const juce::MouseEvent& e) override { if (rowId.empty()) return; if (dragId.empty() && e.position.getDistanceFrom(rowDown) < 6) return; dragMove(rowId, e.position); }
    void mouseUp(const juce::MouseEvent& e) override { rowId.clear(); if (!dragId.empty()) dragEnd(e.position); }
    void rebuild()
    {
        const int keepY = vp.getViewPositionY(); strips.clear(); rack.removeAllChildren(); const auto l = list(); bool has = false; for (auto& n : l) if (n->id == sel) has = true; if (!has) sel = l.empty() ? std::string() : l.front()->id;
        const int w = vp.getWidth() - 12; int y = 0; for (auto& n : l) { auto* s = strips.add(new Strip(*this, n, w, !path.empty())); rack.addAndMakeVisible(s); s->setTopLeftPosition(0, y); y += s->getHeight() + 8; }
        rack.setSize(w, std::max(y, 10)); vp.setViewPosition(0, std::min(keepY, std::max(0, y - vp.getHeight()))); repaint();
    }
    void scrollTo(const std::string& id) { for (auto* s : strips) if (s->n->id == id) { vp.setViewPosition(0, std::max(0, std::min(s->getY(), rack.getHeight() - vp.getHeight()))); return; } }
    void paint(juce::Graphics& g) override
    {
        paintBox(g, rc(0, 4, kPageW, 38), cPanel, cLine, 7); paintText(g, "APPLY EFFECTS TO", rc(10, 12, 102, 22), cDim, font(10, 400, false, .1f), juce::Justification::centredLeft);
        static const char* bn[kTabs] = {"Main", "FX 1", "FX 2", "A", "B", "C", "D", "E", "F", "Sub", "Noise"};
        for (int i = 0; i < kTabs; ++i) { const bool on = busOf(i) == bus; paintBox(g, busRect(i), on ? cSelBg : cBtn, on ? cLilac : cLine); paintText(g, bn[i], busRect(i), on ? cMist : cDim, font(11, 600)); }
        paintBox(g, chainPreR(), cSelBg, cLilac); paintText(g, "FX presets", chainPreR(), cMist, font(12));
        paintBox(g, rc(0, 50, 232, kPageH - 54), cPanel, cLine, 7); paintText(g, "EFFECTS", rc(10, 58, 200, 16), cMist, font(13, 700, false, 1.f), juce::Justification::centredLeft);
        const juce::String where = path.empty() ? juce::String("Top to bottom. Drag one to reorder it, or drop it on a tab above to move it to that chain.") : [&] { const FxNode* sn = nullptr; std::function<void(const std::vector<NodeP>&)> f = [&](const std::vector<NodeP>& l) { for (auto& x : l) { if (x->id == path.back().first) sn = x.get(); for (int b = 0; b < 4; ++b) f(x->bands[b]); } }; f(ed.proc.chains[bus]);
            const bool msm = sn != nullptr && (int) std::lround(sn->st->p[fxp::split::p_mode].load()) == 1; return msm ? juce::String(path.back().second ? "Inside the Side part" : "Inside the Mid part") + " of a Band Split. Click here to go back." : juce::String("Inside band ") + juce::String(path.back().second + 1) + " of a Band Split. Click here to go back."; }();
        g.setColour(path.empty() ? cDim : cAcc); g.setFont(font(10)); g.drawFittedText(where, 10, 74, 212, 24, juce::Justification::centredLeft, 2);
        const auto l = list(); int i = 0;
        for (auto& n : l) { const auto r = rowRect(i); const bool s = n->id == sel, on = n->st->on.load(); paintBox(g, r, s ? cSelBg : cBtn, s ? cAcc : cLine); g.setColour(on ? cAcc : cLine); g.fillEllipse(r.getX() + 8, r.getCentreY() - 4, 8, 8);
            paintText(g, juce::String(i + 1) + ". " + kFx[n->type].name, r.withTrimmedLeft(22).withTrimmedRight(62), on ? cText : cDim, font(12, 600), juce::Justification::centredLeft);
            static const char* bt[3] = {"^", "v", "x"}; for (int k = 0; k < 3; ++k) { const auto br = rc(r.getRight() - 60 + k * 19.f, r.getY() + 5, 16, 16); paintBox(g, br, cPanel, cLine, 3); paintText(g, bt[k], br, cDim, font(10, 400, true)); }
            const double gr = std::fabs((double) n->st->meter.load()); if (gr > .05) { g.setColour(cPink); g.fillRect(r.getX() + 2, r.getBottom() - 2, (r.getWidth() - 4) * (float) std::min(1.0, gr / 18), 2.f); } ++i; }
        paintBox(g, addRect(), cBtn, cLine); paintText(g, "+ Add effect", addRect(), cText, font(12));
        paintBox(g, rc(240, 50, kPageW - 240, kPageH - 54), cPanel, cLine, 7); paintText(g, "RACK", rc(250, 58, 200, 16), cMist, font(13, 700, false, 1.f), juce::Justification::centredLeft);
        if (l.empty()) { g.setColour(cDim); g.setFont(font(12)); g.drawFittedText("The rack is empty. Add an effect with + Add effect: every effect you add is stacked here, top to bottom, in the order the sound passes through them.", 262, 84, 520, 40, juce::Justification::topLeft, 3); }
    }
    // preview while choosing: the effect under the mouse is added for real at the end of this chain, so you hear it while you play; it goes away when you pick another one or close the menu
    NodeP previewNode; std::vector<NodeP> previewBase;
    void preview(int t) { unpreview(); if (t < 0) return; previewBase = list(); if (auto n = ed.proc.makeNode(kFx[t].type)) { previewNode = n; auto l = previewBase; l.push_back(n); ed.proc.chains[bus] = withList(ed.proc.chains[bus], path, 0, l); ed.proc.commitChains(); } }
    void unpreview() { if (!previewNode) return; ed.proc.chains[bus] = withList(ed.proc.chains[bus], path, 0, previewBase); ed.proc.commitChains(); previewNode.reset(); previewBase.clear(); }
    struct PreviewItem : juce::PopupMenu::CustomComponent
    {
        juce::Component::SafePointer<FxPage> pg; int t; bool was = false; juce::String label;
        PreviewItem(FxPage* p, int type, juce::String lab = {}) : pg(p), t(type), label(lab) {}
        void getIdealSize(int& w, int& h) override { w = 190; h = 24; }
        void paint(juce::Graphics& g) override
        {
            const bool on = isItemHighlighted(); if (on) { g.setColour(cSelBg); g.fillRect(getLocalBounds()); }
            paintText(g, label.isNotEmpty() ? label : juce::String(kFx[t].name), getLocalBounds().toFloat().withTrimmedLeft(12), on ? cMist : cText, font(13), juce::Justification::centredLeft);
            if (on != was) { was = on; if (on && pg != nullptr) { auto p = pg; const int ty = t; juce::MessageManager::callAsync([p, ty] { if (p != nullptr) p->preview(ty); }); } }
        }
    };
    void addMenu()
    {
        juce::PopupMenu m; m.addSectionHeader("One module per family: rest on one to hear it, click to add, then pick the type in the module");
        for (int f = 0; f < kNumFxCats; ++f) { const int t = famDefault(f); if (t >= 0) m.addCustomItem(t + 1, std::make_unique<PreviewItem>(this, t, kFxCats[f]), nullptr, kFxCats[f]); } // one entry per family; the Type menu in the module picks the flavour
        juce::Component::SafePointer<FxPage> self(this);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(addRect().toNearestInt())), [self](int r) { if (self == nullptr) return; self->unpreview(); if (r <= 0) return; auto l = self->list(); if (auto n = self->ed.proc.makeNode(kFx[r - 1].type)) { l.push_back(n); self->sel = n->id; self->setList(l); self->scrollTo(self->sel); } });
    }
    juce::File userFxDir(int type) const { return ed.proc.userPresetDir().getSiblingFile("fxpresets").getChildFile(kFx[type].type); }
    void fxMenu(const NodeP& n, juce::Component* at, bool inner)
    {   // right-click on an effect (its strip or its row in the list)
        juce::PopupMenu m; m.addSectionHeader(kFx[n->type].name); m.addItem(1, n->st->on.load() ? "Turn off (bypass)" : "Turn on"); m.addItem(2, "Presets..."); m.addItem(3, "Reset to default values");
        m.addSeparator(); m.addItem(4, "Move up"); m.addItem(5, "Move down"); m.addSeparator(); m.addItem(6, "Remove");
        const auto id = n->id; juce::Component::SafePointer<FxPage> self(this); juce::Component::SafePointer<juce::Component> sat(at);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(at), [self, sat, n, id, inner](int r) { if (self == nullptr || r <= 0) return;
            if (r == 1) { n->st->on = !n->st->on.load(); self->repaint(); for (auto* s : self->strips) s->repaint(); }
            else if (r == 2 && sat != nullptr) self->modPresetMenu(n, sat, sat->getScreenBounds());
            else if (r == 3) { const auto& f = kFx[n->type]; for (int i = 0; i < f.np; ++i) n->st->p[i] = f.ps[i].def; self->repaint(); for (auto* s : self->strips) s->repaint(); }
            else self->moveNode(id, r - 4, inner); });
    }
    void modPresetMenu(const NodeP& n, juce::Component* at, juce::Rectangle<int> area)
    {
        const auto& ui = FxUi::get(); const int t = n->type; juce::PopupMenu m; m.addSectionHeader(juce::String(kFx[t].name) + " presets"); int i = 0; for (auto& p : ui.pres[t]) m.addItem(1 + i++, p.name);
        auto files = userFxDir(t).findChildFiles(juce::File::findFiles, false, "*.json"); files.sort(); if (!files.isEmpty()) { m.addSeparator(); m.addSectionHeader("My presets"); for (int k = 0; k < files.size(); ++k) m.addItem(5000 + k, files[k].getFileNameWithoutExtension()); }
        m.addSeparator(); m.addItem(9000, "Reset to default"); m.addItem(9001, "+ Save current...");
        juce::Component::SafePointer<FxPage> self(this); NodeP node = n;
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(at).withTargetScreenArea(area), [self, node, files, t](int r) {
            if (self == nullptr || r <= 0) return; const auto& sp = kFx[t]; auto reset = [&] { for (int k = 0; k < sp.np; ++k) node->st->p[k] = sp.ps[k].def; };
            if (r == 9000) reset();
            else if (r == 9001) { auto* aw = new juce::AlertWindow("Save effect preset", juce::String("Name of your ") + sp.name + " preset:", juce::MessageBoxIconType::NoIcon, self.getComponent()); aw->addTextEditor("n", juce::String("My ") + sp.name); aw->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey)); aw->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
                aw->enterModalState(true, juce::ModalCallbackFunction::create([self, aw, node, t](int rr) { if (rr != 1 || self == nullptr) return; const auto nm = aw->getTextEditorContents("n").trim(); if (nm.isEmpty()) return; const auto dir = self->userFxDir(t); if (!dir.createDirectory()) return;
                    auto* o = new juce::DynamicObject(); juce::var v(o); for (int k = 0; k < kFx[t].np; ++k) o->setProperty(kFx[t].ps[k].key, (double) node->st->p[k].load()); dir.getChildFile(juce::File::createLegalFileName(nm) + ".json").replaceWithText(juce::JSON::toString(v, true)); }), true); return; }
            else if (r >= 5000) { const auto v = juce::JSON::parse(files[r - 5000]); if (auto* o = v.getDynamicObject()) { reset(); for (int k = 0; k < sp.np; ++k) if (o->hasProperty(sp.ps[k].key)) node->st->p[k] = (float) (double) o->getProperty(sp.ps[k].key); } }
            else { const auto& p = FxUi::get().pres[t][(size_t) (r - 1)]; reset(); for (auto& kv : p.p) node->st->p[kv.first] = kv.second; }
            self->repaint(); for (auto* s : self->strips) s->repaint();
        });
    }
    void chainPresetMenu()
    {
        const auto& ui = FxUi::get(); juce::PopupMenu m; m.addSectionHeader("Whole effect setups (replace every chain)"); juce::StringArray cats; if (auto* a = ui.chains.getArray()) { for (auto& c : *a) cats.addIfNotAlreadyThere(c["cat"].toString());
            for (auto& cat : cats) { juce::PopupMenu sub; int i = 0; for (auto& c : *a) { if (c["cat"].toString() == cat) sub.addItem(1 + i, c["name"].toString()); ++i; } m.addSubMenu(cat, sub); } }
        m.addSeparator(); m.addItem(9000, "Clear all effects");
        juce::Component::SafePointer<FxPage> self(this);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(chainPreR().toNearestInt())), [self](int r) {
            if (self == nullptr || r <= 0) return; auto& P = self->ed.proc; for (auto& c : P.chains) c.clear();
            if (r != 9000) if (auto* a = FxUi::get().chains.getArray()) { const auto& c = (*a)[r - 1]; for (int b = 0; b < kNChain; ++b) if (auto* nl = c["buses"][juce::Identifier(WhiskerwaveProcessor::busName(b))].getArray()) for (auto& nv : *nl) if (auto nn = P.nodeFromVar(nv)) P.chains[b].push_back(nn);
                if (auto* so = c["sends"].getDynamicObject()) for (auto& kv : so->getProperties()) { const int pi = pidx(kv.name.toString().toStdString()); if (pi >= 0) if (auto* rp = P.apvts.getParameter(kParams[pi].id)) rp->setValueNotifyingHost(rp->convertTo0to1((float) (double) kv.value)); } }
            for (auto it = P.slots.begin(); it != P.slots.end();) { if (it->d.startsWith("fx:")) it = P.slots.erase(it); else ++it; } P.commitSlots(); P.commitChains(); self->path.clear(); self->sel.clear(); self->rebuild();
        });
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        const auto p = e.position;
        for (int i = 0; i < kTabs; ++i) if (busRect(i).contains(p)) { bus = busOf(i); path.clear(); sel.clear(); vp.setViewPosition(0, 0); rebuild(); return; }
        if (chainPreR().contains(p)) { chainPresetMenu(); return; }
        if (!path.empty() && rc(10, 74, 212, 24).contains(p)) { sel = path.back().first; path.pop_back(); rebuild(); scrollTo(sel); return; }
        auto l = list();
        for (int i = 0; i < (int) l.size(); ++i) { const auto r = rowRect(i); if (!r.contains(p)) continue; const float bx = p.x - (r.getRight() - 60);
            if (e.mods.isPopupMenu()) { sel = l[(size_t) i]->id; repaint(); fxMenu(l[(size_t) i], this, false); return; }
            if (bx >= 0) { moveNode(l[(size_t) i]->id, juce::jlimit(0, 2, (int) (bx / 19)), false); return; }
            if (p.x < r.getX() + 20) { l[(size_t) i]->st->on = !l[(size_t) i]->st->on.load(); repaint(); for (auto* s : strips) s->repaint(); return; } rowId = l[(size_t) i]->id; rowDown = p; sel = l[(size_t) i]->id; scrollTo(sel); repaint(); for (auto* s : strips) s->repaint(); return; }
        if (addRect().contains(p)) { addMenu(); return; }
    }
    void tick() { const auto view = vp.getViewArea(); for (auto* s : strips) if (s->getBounds().intersects(view)) s->tick(); static int k = 0; if ((++k % 4) == 0) repaint(0, 96, 232, (int) kPageH - 96); }
};
