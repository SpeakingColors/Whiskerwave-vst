// FX displays, part 2 (v0.6): one picture for each of Envelope Filter, Freeze, Freq Shifter, Noise Gate, Granular, Wide, Pitch Shift,
// Purrr Voice Channel, Ring Mod, Rotary, Stutter, Bass Weight, Talk Box, Transient, Autotune, Unisoniser, Utility, Vocal FX, X-over Delay.
// A line by line copy of mockup-src/ui/ui3d.js (same numbers, same colours); it is drawn from the knob values and the time. Included by EditorFx.inc.
struct FxNewState
{
    double env = 0, last = 0, rh = 0, rd = 0, rsh = .83, rsd = .66, tfa = 0, tfb = 0, vy = 0, lastBeat = 0; bool tfInit = false; int bar = 0;
    std::vector<std::pair<double, double>> hist;
};
inline FxNewState& fxNewState(const void* key) { static std::map<const void*, FxNewState> m; return m[key]; }
inline double fxH(int i, int k) { uint32_t s = (uint32_t) ((uint32_t) (i + 1) * 374761393u + (uint32_t) (k + 7) * 668265263u); s = (s ^ (s >> 13)) * 1274126177u; s = s ^ (s >> 16); return s / 4294967296.0; }
inline double fxDemoEnv(double t, double per) { const double p = std::fmod(t, per) / per; return p < .03 ? p / .03 : std::exp(-(p - .03) * 4.5); }
inline double fxRes(int ty, double f, double fc, double q) { const double r = f / fc, a = 1 - r * r, b = r / q, d = std::sqrt(a * a + b * b) + 1e-9, m = ty == 0 ? 1 / d : ty == 1 ? b / d : ty == 2 ? r * r / d : std::fabs(a) / d; return 20 * std::log10(m + 1e-6); }
static const double kFxBeats[12] = { 4, 2, 1, .5, .25, .125, 2.0 / 3, 1.0 / 3, 1.0 / 6, 1.5, .75, .375 };
static const double kFxBeatsSync[13] = { 0, 4, 2, 1, .5, .25, .125, 2.0 / 3, 1.0 / 3, 1.0 / 6, 1.5, .75, .375 };
static const char* kFxNote[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
static const double kFxVow[5][2] = { { 800, 1200 }, { 400, 2000 }, { 300, 2500 }, { 500, 900 }, { 325, 700 } };
static const int kFxScales[13][12] = { { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 }, { 0, 2, 4, 5, 7, 9, 11, -1 }, { 0, 2, 3, 5, 7, 8, 10, -1 }, { 0, 2, 3, 5, 7, 8, 11, -1 }, { 0, 2, 4, 7, 9, -1 }, { 0, 3, 5, 7, 10, -1 }, { 0, 3, 5, 6, 7, 10, -1 }, { 0, 2, 3, 5, 7, 9, 10, -1 }, { 0, 2, 4, 5, 7, 9, 10, -1 }, { 0, 1, 3, 5, 7, 8, 10, -1 }, { 0, 2, 4, 6, 8, 10, -1 }, { 0, 7, -1 }, { 0, -1 } };
inline bool fxInScale(int sc, int semis) { const int s = ((semis % 12) + 12) % 12; for (int i = 0; i < 12 && kFxScales[sc][i] >= 0; ++i) if (kFxScales[sc][i] == s) return true; return false; }

bool paintFxNew(juce::Graphics& g, juce::Rectangle<float> r, const NodeP& n, WhiskerwaveEditor& ed)
{
    const int t = n->type;
    if (t != FX_envf && t != FX_freeze && t != FX_fshift && t != FX_gate && t != FX_gran && t != FX_haas && t != FX_pitch && t != FX_purrvc && t != FX_ring && t != FX_rotary && t != FX_stutter
        && t != FX_subx && t != FX_talk && t != FX_trans && t != FX_tune && t != FX_unison && t != FX_util && t != FX_vocal && t != FX_xdelay) return false;
    using PL = std::vector<std::pair<float, float>>;
    const FxState& st = *n->st; const FxSpec& sp = kFx[t]; auto P = [&](int i) { return (double) st.p[i].load(); }; auto PI = [&](int i) { return (int) std::lround(st.p[i].load()); };
    const float X0 = r.getX(), Y0 = r.getY(), W = r.getWidth(), H = r.getHeight(); const double now = juce::Time::getMillisecondCounterHiRes() / 1000.0, bpm = ed.proc.fx->env.bpm > 20 ? ed.proc.fx->env.bpm : 120.0;
    FxNewState& S = fxNewState(n.get()); const double dt = juce::jlimit(0.0, .1, S.last > 0 ? now - S.last : .016); S.last = now;
    EqGeom G; G.r = r;
    auto itemOf = [&](int k, int i) { const auto& ps = sp.ps[k]; return juce::String(ps.items[juce::jlimit(0, ps.nItems - 1, i)]); };
    auto ln = [&](float x1, float y1, float x2, float y2, juce::Colour c, float w = 1.f, float al = 1.f) { g.setColour(c.withAlpha(al)); g.drawLine(X0 + x1, Y0 + y1, X0 + x2, Y0 + y2, w); };
    auto rc = [&](float x, float y, float w, float h, juce::Colour c, float al = 1.f) { g.setColour(c.withAlpha(al)); g.fillRect(X0 + x, Y0 + y, w, h); };
    auto pl = [&](const PL& p, juce::Colour c, float w, float al = 1.f, bool fill = false) { if (p.size() < 2) return; juce::Path pa; for (size_t i = 0; i < p.size(); ++i) { if (i) pa.lineTo(X0 + p[i].first, Y0 + p[i].second); else pa.startNewSubPath(X0 + p[i].first, Y0 + p[i].second); } g.setColour(c.withAlpha(al)); if (fill) g.fillPath(pa); else g.strokePath(pa, juce::PathStrokeType(w)); };
    auto tx = [&](const juce::String& s, float x, float y, juce::Colour c, float al = 1.f, bool right = false) { if (right) dispText(g, s, X0 + x - 300, Y0 + y, c.withAlpha(al), 300, juce::Justification::centredRight); else dispText(g, s, X0 + x, Y0 + y, c.withAlpha(al), 300); };
    auto dotc = [&](float x, float y, float rad, juce::Colour c, float al = 1.f) { g.setColour(c.withAlpha(al)); g.fillEllipse(X0 + x - rad, Y0 + y - rad, rad * 2, rad * 2); };
    auto ring = [&](float x, float y, float rad, juce::Colour c, float w = 1.f, float al = 1.f) { g.setColour(c.withAlpha(al)); g.drawEllipse(X0 + x - rad, Y0 + y - rad, rad * 2, rad * 2, w); };
    auto cap = [&](const juce::String& s) { dispText(g, s, X0 + 8, Y0 + 9, cGold, W - 14); };
    auto fx = [&](double f) { return G.fx(f) - X0; }; auto xf = [&](float px) { return G.xf(px + X0); };
    auto level = [&](bool& demo) { const float* sc = ed.proc.engine->scope; const int spz = ed.proc.engine->sp; double s = 0; int c = 0; for (int i = 0; i < 1024; i += 4) { const float v = sc[(spz - 1024 + i + 2048) & 2047]; s += (double) v * v; ++c; } const double rms = std::sqrt(s / c); if (rms >= .004) { demo = false; return std::min(1.0, rms * 2.2); } demo = true; return fxDemoEnv(now, 1.4); };
    auto comb = [&](double f0, std::function<double(double)> map, juce::Colour col, float al, float top, float bot, std::function<double(int)> hf, int nn = 60) { for (int k = 1; k <= nn; ++k) { const double f = map(f0 * k); if (f < 0) continue; const float X = fx(f); if (X < 30 || X > W - 6) continue; const float h = (bot - top) * (float) (hf ? hf(k) : .9 / std::pow(k, .6)); rc(X - 1, bot - h, 2, h, col, al); } };
    auto numS = [](double v, int d = 0) { return juce::String(v, d); };
    auto sgn = [](double v) { return v > 0 ? juce::String("+") : juce::String(); };
    const juce::Colour cT = cText, cD = cDim, cGr = cGrid;

    if (t == FX_envf)
    {
        namespace q = fxp::envf; const int ty = PI(q::p_type); const double f0 = P(q::p_freq), rg = P(q::p_range), qq = .5 + P(q::p_res) * 11; const float top = 14, bot = H - 14; auto gy = [&](double db) { return bot - (float) (juce::jlimit(-36.0, 18.0, db) + 36) / 54 * (bot - top); };
        freqGrid(g, G); bool demo; const double lv = level(demo), tgt = juce::jlimit(0.0, 1.0, lv * std::pow(10.0, P(q::p_sens) / 20) * 1.4), tc = std::max(.002, (tgt > S.env ? P(q::p_att) : P(q::p_rel)) / 1000); S.env += (tgt - S.env) * (1 - std::exp(-dt / tc));
        const double fc = juce::jlimit(20.0, 20000.0, f0 * std::pow(2.0, rg * S.env)), fa = juce::jlimit(20.0, 20000.0, f0), fb = juce::jlimit(20.0, 20000.0, f0 * std::pow(2.0, rg));
        rc(std::min(fx(fa), fx(fb)), top, std::fabs(fx(fb) - fx(fa)), bot - top, cGold, .1f);
        for (int db : { 12, 0, -12, -24 }) { ln(30, gy(db), W - 6, gy(db), cGr); tx((db > 0 ? "+" : "") + juce::String(db), 4, gy(db), cD); }
        auto curve = [&](double fcc) { PL p; for (float X = 30; X <= W - 6; X += 2) p.push_back({ X, gy(fxRes(ty, xf(X), fcc, qq)) }); return p; };
        pl(curve(fa), cD, 1, .7f); PL pc = curve(fc); PL fillp = pc; fillp.push_back({ W - 6, bot }); fillp.push_back({ 30, bot }); pl(fillp, cAcc, 0, .18f, true); pl(pc, cAcc, 2);
        const float X = fx(fc); ln(X, top, X, bot, cGold, 1, .6f); dotc(X, gy(fxRes(ty, fc, fc, qq)), 3, cT);
        cap(itemOf(q::p_type, ty) + ", " + hzText(fc) + (rg < 0 ? " (moves down)" : "")); tx("envelope " + juce::String((int) std::lround(S.env * 100)) + "%" + (demo ? " (demo hit)" : ""), W - 8, 11, cD, 1, true);
    }
    else if (t == FX_freeze)
    {
        namespace q = fxp::freeze; const bool on = P(q::p_on) > .5; const double size = P(q::p_size), fade = P(q::p_fade), pitch = P(q::p_pitch), thru = P(q::p_thru), lvl = P(q::p_level); const float L = 10, R = W - 8, span = 3000, top = 16, mid = top + 34; auto u = [&](double ms) { return (float) (ms / span * (R - L)); };
        auto amp = [&](double age) { return .2 + .5 * std::fabs(std::sin(age / 260 + std::sin(age / 900) * 2)) * (.6 + .4 * std::sin(age / 1100)); };
        for (float X = L; X <= R; X += 2) { const double age = (R - X) / (R - L) * span; const float a = (float) amp(age) * 34; ln(X, mid - a, X, mid + a, cPurple, 1.4f, .75f); }
        const float hx = R - u(size), fw = std::min(u(fade), u(size) / 2); const auto cc = on ? cAcc : cGold; rc(hx, top - 4, R - hx, mid * 2 - top - 24, cc, on ? .14f : .08f);
        pl({ { hx, mid + 36 }, { hx + fw, top - 4 }, { R - fw, top - 4 }, { R, mid + 36 } }, cc, 1.4f, .9f); ln(hx, top - 6, hx, mid + 38, cc, 1.4f); ln(R, top - 6, R, mid + 38, cc, 1.4f);
        tx("last 3 s", L, H - 3, cD); tx("now", R, H - 3, cD, 1, true);
        const float ly = mid + 54, seg = std::max(14.f, u(size)); rc(L, ly - 12, R - L, 24, cPanel);
        if (on) { const double ph = std::fmod(now * 1000 * std::pow(2.0, pitch / 12) / size, 1.0); float X = L; int k = 0; while (X < R && k < 40) { const float w = std::min(seg, R - X); for (float qx = 0; qx < w; qx += 2) { const double age = (R - (R - u(size) + qx / w * u(size))) / (R - L) * span; const float a = (float) amp(age) * 9; ln(X + qx, ly - a, X + qx, ly + a, cAcc, 1.4f, .9f); } if (X > L) ln(X, ly - 11, X, ly + 11, cGold, 1, .7f); X += seg; ++k; }
            const float px = L + (float) ph * std::min(seg, R - L); ln(px, ly - 12, px, ly + 12, cT, 1.2f, .8f); }
        else tx("Freeze is off: the sound passes", L + 6, ly, cD);
        cap("hold " + juce::String((int) std::lround(size)) + " ms, " + sgn(pitch) + numS(pitch, 0) + " st"); tx("fade " + juce::String((int) std::lround(fade)) + " ms, over " + juce::String((int) std::lround(thru * 100)) + "%, " + sgn(lvl) + numS(lvl, 0) + " dB", W - 8, 11, cD, 1, true);
    }
    else if (t == FX_fshift)
    {
        namespace q = fxp::fshift; const double sh = P(q::p_shift), fb = P(q::p_fb), spd = P(q::p_spread); const float top = 14, bot = H - 14; freqGrid(g, G);
        comb(110, [](double f) { return f; }, cD, .55f, top, bot, nullptr);
        for (int k = 0; k < 4; ++k) { const double a = std::pow(fb, k); if (a < .03) continue; for (int side = 0; side < 2; ++side) { const double m = side ? 1 - spd * 2 : 1 + spd * 2, s = sh * (k + 1) * m;
            comb(110, [s](double f) { const double o = std::fabs(f + s); return o < 20 ? -1.0 : o; }, side ? cPink : cBlue, (float) (.9 * (k ? a : 1)), top, bot, [k](int nn) { return .8 / std::pow(nn, .6) * (k ? .8 : 1); }); } }
        cap(sh == 0 ? juce::String("Shift 0: unchanged") : sgn(sh) + numS(sh, 0) + " Hz: partials move by the same number of Hz"); tx(juce::String("left blue, right pink") + (fb > .02 ? ", feedback" : ""), W - 8, 11, cD, 1, true);
    }
    else if (t == FX_gate)
    {
        namespace q = fxp::gate; const double thr = P(q::p_thr), rg = P(q::p_range), hy = P(q::p_hyst), att = P(q::p_att), hold = P(q::p_hold), rel = P(q::p_rel); const float L = 34, R = 172, top = 14, bot = H - 16;
        auto gx = [&](double db) { return L + (float) (juce::jlimit(-80.0, 0.0, db) + 80) / 80 * (R - L); }; auto gy = [&](double db) { return bot - (float) (juce::jlimit(-80.0, 0.0, db) + 80) / 80 * (bot - top); };
        for (int db : { 0, -20, -40, -60, -80 }) { ln(L, gy(db), R, gy(db), cGr); tx(juce::String(db), 4, gy(db), cD); ln(gx(db), top, gx(db), bot, cGr); }
        ln(gx(-80), gy(-80), gx(0), gy(0), cD, 1, .5f); PL pts; for (double db = -80; db <= 0; db += 1) { const double o = db < thr ? std::max(db + rg, -80.0) : db; pts.push_back({ gx(db), gy(o) }); } pl(pts, cAcc, 2);
        for (float y = top; y < bot; y += 6) ln(gx(thr - hy), y, gx(thr - hy), y + 3, cGold, 1, .8f); ln(gx(thr), top, gx(thr), bot, cGold, 1, .6f);
        bool demo; const double lv = level(demo), inDb = juce::jlimit(-80.0, 0.0, 20 * std::log10(std::max(lv * .5, 1e-4))), outDb = inDb < thr ? std::max(inDb + rg, -80.0) : inDb; dotc(gx(inDb), gy(outDb), 3.2f, inDb < thr ? cPink : cAcc);
        const float tx0 = 186, tx1 = W - 8, tw = tx1 - tx0 - 12; const double sa = std::sqrt(att), sh = std::sqrt(hold + 4), sr = std::sqrt(rel), tot = sa + sh + sr; const float p1 = (float) (sa / tot) * tw, p2 = (float) (sh / tot) * tw, p3 = (float) (sr / tot) * tw, yo = top + 8, yc2 = top + 8 + (bot - top - 14) * (float) juce::jlimit(.08, 1.0, -rg / 80), xs = tx0 + 6;
        pl({ { tx0, yc2 }, { xs, yc2 }, { xs + p1, yo }, { xs + p1 + p2, yo }, { xs + p1 + p2 + p3, yc2 }, { tx1, yc2 } }, cAcc, 2);
        tx("A " + numS(att, 1), tx0, H - 4, cD); tx("H " + juce::String((int) std::lround(hold)), tx0 + 40, H - 4, cD); tx("R " + juce::String((int) std::lround(rel)), tx0 + 78, H - 4, cD); tx("open", tx0, top + 6, cD); tx(rg <= -79 ? juce::String("silent") : juce::String((int) std::lround(rg)) + " dB", tx0, bot - 2, cD);
        cap("threshold " + numS(thr, 0) + " dB" + (demo ? juce::String() : juce::String("  gate ") + (inDb >= thr ? "open" : "closed")));
    }
    else if (t == FX_gran)
    {
        namespace q = fxp::gran; const double sz = P(q::p_size), den = P(q::p_density), spr = P(q::p_spray), pt = P(q::p_pitch), pr = P(q::p_prand), rv = P(q::p_rev), spd = P(q::p_spread); const float top = 16, bot = H - 26, mid = (top + bot) / 2; auto py = [&](double s) { return mid - (float) juce::jlimit(-24.0, 24.0, s) / 24 * (bot - top) / 2; };
        for (int s : { -24, -12, 0, 12, 24 }) { ln(10, py(s), W - 8, py(s), cGr); tx(sgn(s) + juce::String(s), W - 26, py(s) - 2, cD); } ln(10, py(pt), W - 34, py(pt), cGold, 1, .7f);
        const double win = 1.5; const int N = (int) std::min(150.0, std::round(den * win)); const float gw = (float) std::max(3.0, std::min(60.0, sz / 500 * 70));
        for (int i = 0; i < N; ++i) { const double ph = std::fmod(now / win * .55 + (double) i / N, 1.0), age = ph; const float X = W - 8 - (float) ph * (W - 44), fade = (float) std::sin(juce::MathConstants<double>::pi * juce::jlimit(0.0, 1.0, 1 - age)); const double pc = pt + (fxH(i, 1) - .5) * 2 * pr, pan = (fxH(i, 3) - .5) * 2 * spd; const float y = py(pc) + (float) ((fxH(i, 3) - .5) * 2 * spd) * 9; const bool back = fxH(i, 2) < rv;
            rc(X - gw / 2, y - 2, gw, 4, back ? cPink : (pan < 0 ? cBlue : cAcc), .15f + .75f * fade * (1 - (float) std::fabs(pan) * .3f)); }
        const float by = H - 12; rc(10, by, W - 20, 6, cPanel); const float swd = (float) juce::jlimit(0.0, 1.0, spr / 2) * (W - 20); rc(W - 10 - swd, by, std::max(3.f, swd), 6, cGold, .8f); tx("back in time: " + numS(spr, 2) + " s", 12, by - 3, cD);
        cap(juce::String((int) std::lround(sz)) + " ms grains, " + numS(den, 0) + " per second" + (rv > .02 ? ", " + juce::String((int) std::lround(rv * 100)) + "% backwards" : juce::String()));
    }
    else if (t == FX_haas)
    {
        namespace q = fxp::haas; const double tm = P(q::p_time), dc = P(q::p_decor), mx = P(q::p_mix); const int sd = PI(q::p_side); const float L = 40, R = W - 10, top = 14, lane = 22; auto sx = [&](double ms) { return L + (float) (ms / 30) * (R - L); };
        tx("L", 12, top + lane * .5f + 4, cBlue); tx("R", 12, top + lane * 1.5f + 8, cPink);
        for (int ms = 0; ms <= 30; ms += 10) { ln(sx(ms), top, sx(ms), top + lane * 2 + 8, cGr); tx(juce::String(ms) + " ms", sx(ms) - 8, top + lane * 2 + 18, cD); }
        for (int ch = 0; ch < 2; ++ch) { const auto col = ch ? cPink : cBlue; const float y = top + ch * (lane + 6); const double dly = ch == sd ? tm : 0; rc(L, y + lane - 1, R - L, 1, cGr); rc(sx(0) - 1, y + 2, 2, lane - 4, col, .45f); rc(sx(dly) - 1, y + 2, 2, lane - 4, col);
            if (dly > 0 && dc > 0) for (int k = 1; k <= 6; ++k) { const double o = dly + k * dc * 1.6 * (.5 + fxH(k, ch)); rc(sx(std::min(30.0, o)) - 1, y + lane * .35f, 1.5f, lane * .55f * (1 - k / 7.f), col, (float) (.5 * dc)); } }
        const float by = H - 24, bt = top + lane * 2 + 26; for (int db : { 0, -12, -24 }) { const float y = bt + (float) (-db) / 30 * (by - bt); ln(L, y, R, y, cGr); tx(juce::String(db), 12, y, cD); }
        PL pts; for (float X = L; X <= R; X += 2) { const double f = 20 * std::pow(1000.0, (X - L) / (R - L)), re = 1 + mx * std::cos(kTau * f * tm / 1000), im = mx * std::sin(kTau * f * tm / 1000), m = std::hypot(re, im) / (1 + mx); pts.push_back({ X, bt + (float) juce::jlimit(0.0, 30.0, -20 * std::log10(m + 1e-4)) / 30 * (by - bt) }); } pl(pts, cAcc, 1.8f);
        for (double f : { 100.0, 1000.0, 10000.0 }) { const float X = L + (float) (std::log(f / 20) / std::log(1000.0)) * (R - L); tx(hzText(f), X - 8, H - 4, cD); }
        cap(tm < .1 ? juce::String("no delay: unchanged") : "delay " + numS(tm, 1) + " ms on the " + (sd ? "right" : "left") + ", first mono dip at " + hzText(500 / std::max(tm, .01)));
    }
    else if (t == FX_pitch)
    {
        namespace q = fxp::pitch; const double semi = P(q::p_semi) + P(q::p_fine) / 100, fb = P(q::p_fb), win = P(q::p_win), rr = std::pow(2.0, semi / 12); const float top = 14, bot = H - 34; freqGrid(g, G);
        comb(110, [](double f) { return f; }, cD, .55f, top, bot, nullptr);
        for (int k = 1; k <= 4; ++k) { const double a = k == 1 ? 1 : std::pow(fb, k - 1); if (a < .04) continue; comb(110, [=](double f) { const double o = f * std::pow(rr, k); return o > 20 && o < 20000 ? o : -1.0; }, k == 1 ? cAcc : cPurple, (float) (.9 * a), top, bot, [](int nn) { return .8 / std::pow(nn, .6); }); }
        const float X1 = fx(110), X2 = fx(juce::jlimit(20.0, 20000.0, 110 * rr)); ln(X1, top + 4, X2, top + 4, cGold, 1.5f, .9f); rc(X2 - 2, top + 2, 4, 4, cGold);
        const float wy = H - 12, ww = (float) juce::jlimit(.1, 1.0, win / 120) * (W - 60) / 1.6f; for (float o : { 0.f, .5f }) { PL p; for (float qx = 0; qx <= ww; qx += 2) p.push_back({ 30 + o * ww + qx, wy - (float) std::pow(std::sin(juce::MathConstants<double>::pi * qx / ww), 2) * 14 }); pl(p, o > 0 ? cPink : cBlue, 1.4f, .9f); }
        tx(juce::String((int) std::lround(win)) + " ms windows", W - 8, 11, cD, 1, true); cap(sgn(semi) + numS(semi, 2) + " st, x" + numS(rr, 3));
    }
    else if (t == FX_purrvc)
    {
        namespace q = fxp::purrvc; const int tb = juce::jlimit(0, 9, PI(q::p_tube)); const double ga = P(q::p_gain), co = P(q::p_colour), vc = P(q::p_voicing); const int vo = PI(q::p_volt);
        static const double GM[10] = { .7, .7, 1, 1, 1.5, 1.55, 1.6, 1.7, 1.4, 1.45 }, AS[10] = { .08, .12, .15, .2, .28, .32, .3, .36, .26, .4 }; static const int AG[10] = { 0, 1, 0, 1, 0, 0, 0, 0, 0, 1 };
        const double dg = std::pow(10.0, ga * .6 / 20) * (vo ? .55 : 1) * GM[tb], as = AS[tb] * (.5 + co / 100), soft = AG[tb] ? .75 : 1; auto fn = [=](double v) { return std::tanh(soft * (dg * v * .9 + as)) - std::tanh(soft * as); };
        double mx = 1e-6; for (int i = 0; i <= 40; ++i) mx = std::max(mx, std::fabs(fn(i / 20.0 - 1))); auto f = [=](double v) { return fn(v) / mx; };
        const float cx = 84, cy = H / 2 + 2, sx = 62, sy = H / 2 - 22; ln(cx, 16, cx, H - 12, cGr); ln(12, cy, cx * 2 - 12, cy, cGr); ln(cx - sx, cy + sy, cx + sx, cy - sy, cD, 1, .5f);
        PL p; for (int i = 0; i <= 120; ++i) { const double v = i / 60.0 - 1; p.push_back({ cx + (float) v * sx, cy - (float) juce::jlimit(-1.2, 1.2, f(v)) * sy }); } pl(p, cAcc, 2);
        bool demo; const double vi = level(demo) * .9; dotc(cx + (float) vi * sx, cy - (float) f(vi) * sy, 3, cT);
        double re[8]; const int N = 256; for (int k = 1; k <= 8; ++k) { double a = 0, b = 0; for (int i = 0; i < N; ++i) { const double y = f(.85 * std::sin(kTau * i / N)); a += y * std::sin(kTau * k * i / N); b += y * std::cos(kTau * k * i / N); } re[k - 1] = std::hypot(a, b) * 2 / N; }
        const float bx = W / 2 + 22, bw = (W - bx - 12) / 8, bt = 24, bb = H - 22; for (int db : { 0, -20, -40, -60 }) { const float y = bt + (float) (-db) / 60 * (bb - bt); ln(bx - 2, y, W - 8, y, cGr); tx(juce::String(db), bx - 24, y, cD); }
        for (int k = 0; k < 8; ++k) { const double m = re[k] / std::max(re[0], 1e-6), db = k == 0 ? 0 : juce::jlimit(-60.0, 0.0, 20 * std::log10(m + 1e-4)); const float y = bt + (float) (-db) / 60 * (bb - bt); rc(bx + k * bw + 2, y, bw - 4, bb - y, k == 0 ? cT : (k % 2 ? cPink : cAcc), .85f); tx("H" + juce::String(k + 1), bx + k * bw + 3, H - 10, cD); }
        cap(itemOf(q::p_tube, tb)); tx("voicing " + juce::String((int) std::lround(vc)) + "%" + (vo ? ", high voltage" : ""), W - 8, 11, cD, 1, true);
    }
    else if (t == FX_ring)
    {
        namespace q = fxp::ring; const double fm = P(q::p_freq), mx = P(q::p_mix); const int wv = juce::jlimit(0, 3, PI(q::p_wave)); const float top = 14, bot = H - 14; freqGrid(g, G);
        static const std::vector<double> MH[4] = { { 1 }, { 1, 0, 1.0 / 9, 0, 1.0 / 25 }, { 1, 0, 1.0 / 3, 0, 1.0 / 5 }, { 1, 1.0 / 2, 1.0 / 3, 1.0 / 4, 1.0 / 5 } };
        comb(220, [](double f) { return f; }, cD, (float) (.6 * (1 - mx * .7)), top, bot, [](int k) { return .9 / std::pow(k, .6); }, 12);
        for (int k = 1; k <= 12; ++k) for (size_t m = 0; m < MH[wv].size(); ++m) { if (MH[wv][m] == 0) continue; for (int sg : { 1, -1 }) { const double o = std::fabs(220.0 * k + sg * fm * (double) (m + 1)); if (o < 20 || o > 20000) continue; const float X = fx(o), h = (bot - top) * (float) (.8 / std::pow(k, .6) * MH[wv][m] * mx); if (h > 1) rc(X - 1, bot - h, 2, h, sg > 0 ? cAcc : cPink, .9f); } }
        const float X0m = fx(juce::jlimit(20.0, 20000.0, fm)); ln(X0m, top, X0m, bot, cGold, 1, .7f); tx("mod " + hzText(fm), std::min(X0m + 4, W - 120), top + 22, cGold);
        const float ix = W - 70, iy = top + 22; rc(ix, iy - 16, 60, 32, cPanel, .9f); PL wp; for (int qx = 0; qx <= 56; ++qx) { const double p = std::fmod(qx / 56.0 * 2, 1.0), v = wv == 0 ? std::sin(kTau * p) : wv == 1 ? 1 - 4 * std::fabs(p - .5) : wv == 2 ? (p < .5 ? 1.0 : -1.0) : 1 - 2 * p; wp.push_back({ ix + 2 + qx, iy - (float) v * 12 }); } pl(wp, cGold, 1.4f);
        cap(itemOf(q::p_wave, wv) + ": sum green, difference pink");
    }
    else if (t == FX_rotary)
    {
        namespace q = fxp::rotary; const bool fast = P(q::p_speed) > .5; const double ac = P(q::p_accel), hr = fast ? 6.8 : .83, dr = fast ? 5.7 : .66, mix = P(q::p_horn), dv = P(q::p_drive), wd = P(q::p_width);
        S.rsh += (hr - S.rsh) * (1 - std::exp(-dt / std::max(.05, ac * .45))); S.rsd += (dr - S.rsd) * (1 - std::exp(-dt / std::max(.05, ac * .8))); S.rh = std::fmod(S.rh + S.rsh * dt, 1.0); S.rd = std::fmod(S.rd + S.rsd * dt, 1.0);
        const float cx = W * .34f, cy = H * .5f - 4, hx = W * .34f + 46, dx = W * .34f - 46, hy = cy - 8; ring(cx, cy, 66, cGold, (float) (2 + dv * 4), (float) (.15 + dv * .5));
        auto rot = [&](float X, float Y, float rad, double ph, juce::Colour col, float al, float lw) { ring(X, Y, rad, cGr, 1); for (int k = 0; k < 2; ++k) { const double a = (ph + k / 2.0) * kTau; ln(X, Y, X + (float) std::cos(a) * rad, Y + (float) std::sin(a) * rad, col, lw, al); dotc(X + (float) std::cos(a) * rad, Y + (float) std::sin(a) * rad, 3.4f, col, al); } };
        rot(dx, cy, 28, S.rd, cBlue, (float) (.35 + (1 - mix) * .65), 3); rot(hx, hy, 20, S.rh, cAcc, (float) (.35 + mix * .65), 2.4f);
        const float my = cy + 54; const float mic[2] = { cx - (float) wd * 70, cx + (float) wd * 70 }; tx("horn", hx - 9, hy + 34, cD); tx("drum", dx - 10, cy + 42, cD); for (int i = 0; i < 2; ++i) dotc(mic[i], my + 6, 4, i ? cPink : cBlue);
        auto lev = [&](float mxp, float X, float Y, double ph) { const double a = ph * kTau, ang = std::atan2((double) (my + 6 - Y), (double) (mxp - X)); return .5 + .5 * std::cos(a - ang); };
        const float bx = W - 62; for (int i = 0; i < 2; ++i) { const double v = juce::jlimit(0.0, 1.0, mix * lev(mic[i], hx, hy, S.rh) + (1 - mix) * lev(mic[i], dx, cy, S.rd)); rc(bx + i * 22, 24, 14, H - 48, cPanel); rc(bx + i * 22, 24 + (H - 48) * (float) (1 - v), 14, (H - 48) * (float) v, i ? cPink : cBlue, .9f); tx(i ? "R" : "L", bx + i * 22 + 3, H - 18, cD); }
        cap(juce::String(fast ? "Fast" : "Slow") + ": horn " + numS(S.rsh, 1) + " Hz"); tx("drum " + numS(S.rsd, 1) + " Hz", 8, H - 4, cD);
    }
    else if (t == FX_stutter)
    {
        namespace q = fxp::stutter; const double bt = 60.0 / bpm, dv = kFxBeats[juce::jlimit(0, 11, PI(q::p_div))], ln2 = kFxBeats[juce::jlimit(0, 11, PI(q::p_len))], pr = P(q::p_prob); const float L = 10, R = W - 10, top = 22, bot = H - 22, bw = (R - L) / 4; const double beat = std::fmod(now / bt, 4.0);
        if (beat < S.lastBeat) ++S.bar; S.lastBeat = beat;
        for (int b = 0; b <= 4; ++b) { ln(L + b * bw, top - 6, L + b * bw, bot + 4, cGr); if (b < 4) tx(juce::String(b + 1), L + b * bw + 3, bot + 14, cD); }
        ln(L, (top + bot) / 2, R, (top + bot) / 2, cGr); const int nn = (int) std::ceil(4 / dv - 1e-6); int hits = 0;
        for (int j = 0; j < nn; ++j) { const double b0 = j * dv, b1 = std::min(4.0, b0 + dv); const bool hit = fxH(j, S.bar) < pr; ln(L + (float) b0 * bw, top - 8, L + (float) b0 * bw, top, cGold, 1.4f);
            if (hit) { ++hits; double qb = b0; int k = 0; while (qb < b1 - 1e-6 && k < 64) { const double w = std::min(ln2, b1 - qb); rc(L + (float) qb * bw + 1, top + 6, std::max(1.5f, (float) w * bw - 2), bot - top - 12, cAcc, k % 2 ? .55f : .85f); qb += ln2; ++k; } }
            else rc(L + (float) b0 * bw + 1, (top + bot) / 2 - 2, std::max(1.f, (float) (b1 - b0) * bw - 2), 4, cD, .5f); }
        const float X = L + (float) beat * bw; ln(X, top - 10, X, bot + 4, cT, 1.4f, .9f);
        cap("every " + itemOf(q::p_div, PI(q::p_div)) + ", " + itemOf(q::p_len, PI(q::p_len)) + " slice, " + juce::String((int) std::lround(pr * 100)) + "%: " + juce::String(hits) + " of " + juce::String(nn) + " hit");
    }
    else if (t == FX_subx)
    {
        namespace q = fxp::subx; const double f = P(q::p_freq), am = P(q::p_amount), hm = P(q::p_harm), lv = P(q::p_level); const float L = 30, R = W - 10, top = 16, bot = H - 48; auto mx = [&](double f2) { return L + (float) (std::log(f2 / 20) / std::log(500.0 / 20)) * (R - L); };
        for (double hz : { 20.0, 30.0, 50.0, 100.0, 200.0, 500.0 }) { ln(mx(hz), top, mx(hz), bot, cGr); tx(hzText(hz), mx(hz) - 7, bot + 10, cD); }
        auto bar = [&](double fq, double h, juce::Colour col, float al) { if (fq > 500 || fq < 20) return; rc(mx(fq) - 2, bot - (bot - top) * (float) h, 4, (bot - top) * (float) h, col, al); };
        bar(f, .7, cD, .9f); bar(f / 2, am * .9 + .04, cAcc, .95f); bar(f * 2, hm * .45, cPink, .9f); bar(f * 3, hm * .3, cPink, .8f); bar(f * 4, hm * .18, cPink, .7f);
        const float wy = H - 17; PL pts; for (float X = L; X <= R; X += 2) { const double u = (X - L) / (R - L) * 3 * kTau + now, v = std::sin(u) + am * std::sin(u / 2) * .9 + hm * .3 * std::sin(2 * u); pts.push_back({ X, wy - (float) (v / 2.2) * 13 }); } pl(pts, cAcc, 1.6f);
        cap(juce::String((int) std::lround(f)) + " Hz note, weight at " + juce::String((int) std::lround(f / 2)) + " Hz"); tx("level " + sgn(lv) + numS(lv, 1) + " dB", W - 8, 11, cD, 1, true);
    }
    else if (t == FX_talk)
    {
        namespace q = fxp::talk; const int md = PI(q::p_mode), ns = juce::jlimit(1, 8, PI(q::p_steps)); const double rt = P(q::p_rate), gl = P(q::p_glide), shf = P(q::p_shift), rs = P(q::p_res); const float L = 34, R = W - 10, top = 16, bot = H - 48;
        auto px = [&](double f2) { return R - (float) (juce::jlimit(500.0, 2800.0, f2) - 500) / 2300 * (R - L); }; auto py = [&](double f1) { return top + (float) (juce::jlimit(200.0, 900.0, f1) - 200) / 700 * (bot - top); };
        static const char* V = "AEIOU"; int sq[8]; for (int i = 0; i < 8; ++i) sq[i] = juce::jlimit(0, 4, PI(q::p_s1 + i)); const double fm = std::pow(2.0, shf * .5);
        for (int v = 0; v < 5; ++v) { const float X = px(kFxVow[v][1] * fm), Y = py(kFxVow[v][0] * fm); ring(X, Y, 9, cGr, 1); tx(juce::String::charToString((juce::juce_wchar) V[v]), X - 3, Y, cGold); }
        auto pos = [&](double u, double& a0, double& a1) { const double k = juce::jlimit(0.0, 1.0, u) * (ns - 1); const int i0 = (int) std::floor(k), i1 = std::min(ns - 1, i0 + 1); const double fr = k - i0; a0 = kFxVow[sq[i0]][0] + (kFxVow[sq[i1]][0] - kFxVow[sq[i0]][0]) * fr; a1 = kFxVow[sq[i0]][1] + (kFxVow[sq[i1]][1] - kFxVow[sq[i0]][1]) * fr; };
        PL pts; for (int i = 0; i < ns; ++i) pts.push_back({ px(kFxVow[sq[i]][1] * fm), py(kFxVow[sq[i]][0] * fm) }); if (md < 2) pl(pts, cPurple, 1, .6f);
        double tg0 = 0, tg1 = 0; juce::String lab;
        if (md == 0) { const double u = std::fmod(now * rt, 1.0), tri = u < .5 ? u * 2 : 2 - u * 2; pos(tri, tg0, tg1); lab = "LFO " + numS(rt, 2) + " Hz"; }
        else if (md == 1) { const int i = (int) std::floor(now * rt) % ns; tg0 = kFxVow[sq[i]][0]; tg1 = kFxVow[sq[i]][1]; lab = "step " + juce::String(i + 1) + " of " + juce::String(ns); for (int k = 0; k < ns; ++k) tx(juce::String(k + 1), pts[(size_t) k].first + 6, pts[(size_t) k].second - 5, cPurple, .9f); }
        else if (md == 2) { bool demo; const double u = juce::jlimit(0.0, 1.0, level(demo) * std::pow(10.0, P(q::p_sens) / 20) * 1.2); pos(u, tg0, tg1); lab = "envelope " + juce::String((int) std::lround(u * 100)) + "%" + (demo ? " (demo)" : ""); }
        else { pos(P(q::p_pos), tg0, tg1); lab = "manual " + juce::String((int) std::lround(P(q::p_pos) * 100)) + "%"; }
        const double k = 1 - std::exp(-dt / std::max(.004, (1 - gl) * .25 + .004)); if (!S.tfInit) { S.tfa = tg0; S.tfb = tg1; S.tfInit = true; } S.tfa += (tg0 - S.tfa) * k; S.tfb += (tg1 - S.tfb) * k; const double tf1 = S.tfa * fm, tf2 = S.tfb * fm;
        dotc(px(tf2), py(tf1), 5, cAcc); tx("F2", R - 14, bot + 9, cD); tx("F1", 4, top + 8, cD);
        const float cy0 = bot + 8, ch = H - cy0 - 6; const double qq = 1.5 + rs * 10; PL pp; for (float u = 0; u <= W - 40; u += 2) { const double f = 40 * std::pow(2800.0 / 40 * 1.4, u / (W - 40)); const double a = 1 / std::sqrt(1 + std::pow(qq * (f / tf1 - tf1 / f), 2)), b = 1 / std::sqrt(1 + std::pow(qq * (f / tf2 - tf2 / f), 2)); pp.push_back({ 30 + u, cy0 + ch - (float) juce::jlimit(0.0, 1.0, std::max(a, b * .8)) * ch }); } pl(pp, cAcc, 1.6f);
        static const char* MN[4] = { "LFO", "Steps", "Envelope", "Manual" }; cap(juce::String(MN[juce::jlimit(0, 3, md)]) + ": " + lab); tx("F1 " + juce::String((int) std::lround(tf1)) + "  F2 " + juce::String((int) std::lround(tf2)) + " Hz", W - 8, 11, cD, 1, true);
    }
    else if (t == FX_trans)
    {
        namespace q = fxp::trans; const double at = P(q::p_attack), su = P(q::p_sustain); const float L = 10, R = W - 10, top = 16, bot = H - 20;
        auto env = [](double u) { return (u < .03 ? u / .03 : 1) * std::exp(-(u - .03) * 5.2) * (.7 + .3 * std::cos(u * 60) * std::exp(-u * 8)); }; auto gn = [&](double u) { const double s = 1 / (1 + std::exp(-(u - .11) * 60)); return (1 + at * .95 * (1 - s)) * (1 + su * .95 * s); };
        for (int db : { 0, -12, -24 }) { const float y = bot - (float) (1 + db / 30.0) * (bot - top) * .9f; ln(L, y, R, y, cGr); }
        PL a, b; for (float X = L; X <= R; X += 2) { const double u = (X - L) / (R - L), e = env(u); a.push_back({ X, bot - (float) e * (bot - top) * .78f }); b.push_back({ X, bot - (float) juce::jlimit(0.0, 1.3, e * gn(u)) * (bot - top) * .78f }); }
        PL fl = b; fl.push_back({ R, bot }); fl.push_back({ L, bot }); pl(fl, cAcc, 0, .22f, true); pl(a, cD, 1.2f, .9f); pl(b, cAcc, 2);
        const double ph = std::fmod(now, 1.5) / 1.5; const float X = L + (float) ph * (R - L); ln(X, top, X, bot, cT, 1, .6f);
        const double dbA = 20 * std::log10(1 + at * .95), dbS = 20 * std::log10(1 + su * .95); tx("punch", L + 4, top + 8, cGold); tx((dbA >= 0 ? "+" : "") + numS(dbA, 1) + " dB", L + 38, top + 8, cT); tx("tail", L + (R - L) * .45f, top + 8, cGold); tx((dbS >= 0 ? "+" : "") + numS(dbS, 1) + " dB", L + (R - L) * .45f + 26, top + 8, cT);
        cap("Attack " + juce::String((int) std::lround(at * 100)) + "%, Sustain " + juce::String((int) std::lround(su * 100)) + "%");
    }
    else if (t == FX_tune)
    {
        namespace q = fxp::tune; const int key = PI(q::p_key), sc = juce::jlimit(0, 12, PI(q::p_scale)); const double spd = P(q::p_speed), am = P(q::p_amount), sf = P(q::p_shift) + P(q::p_fine) / 100; const float L = 34, R = W - 8, top = 12, bot = H - 10; const int rows = 13, NH = 240; const float rh = (bot - top) / rows; auto ry = [&](double s) { return bot - (float) (s + .5) * rh; };
        const double pin = 6 + 3.6 * std::sin(now * 1.1) + 1.3 * std::sin(now * 3.3 + 1) + .5 * std::sin(now * 7.1); int best = (int) std::lround(pin); double bd = 99; for (int d = -6; d <= 6; ++d) { const int s = (int) std::lround(pin) + d; if (fxInScale(sc, s - key) && std::fabs(s - pin) < bd) { bd = std::fabs(s - pin); best = s; } }
        const double tgt = pin + (best - pin) * am; S.vy += (tgt - S.vy) * (spd <= 0 ? 1 : 1 - std::exp(-dt / (spd / 1000))); S.hist.push_back({ pin, S.vy }); if ((int) S.hist.size() > NH) S.hist.erase(S.hist.begin());
        for (int s = 0; s < rows; ++s) { const bool on = fxInScale(sc, s); rc(L, top + (rows - 1 - s) * rh, R - L, rh - 1, on ? cPurple : cPanel, on ? .22f : .35f); tx(kFxNote[((s + key) % 12 + 12) % 12], 6, ry(s), on ? cT : cD); }
        PL p1, p2; for (size_t i = 0; i < S.hist.size(); ++i) { const float X = L + (float) ((double) i + (NH - (int) S.hist.size())) / (NH - 1) * (R - L); p1.push_back({ X, ry(S.hist[i].first - key) }); p2.push_back({ X, ry(S.hist[i].second + sf - key) }); } pl(p1, cBlue, 1.4f, .9f); pl(p2, cAcc, 2);
        cap(juce::String(kFxNote[((key % 12) + 12) % 12]) + " " + itemOf(q::p_scale, sc) + ", " + (spd <= 0 ? juce::String("snap at once") : "glide " + juce::String((int) std::lround(spd)) + " ms")); tx(sgn(sf) + numS(sf, 1) + " st  amount " + juce::String((int) std::lround(am * 100)) + "%", W - 8, 11, cD, 1, true);
    }
    else if (t == FX_unison)
    {
        namespace q = fxp::unison; const int nv = juce::jlimit(1, 16, PI(q::p_voices)); const double dtn = P(q::p_detune), spd = P(q::p_spread), win = P(q::p_win); const float L = 24, R = W - 12, top = 24, bot = H - 52, cx = (L + R) / 2; auto sx = [&](double c) { return cx + (float) (c / 50) * (R - L) / 2; };
        for (int ct : { -50, -25, 0, 25, 50 }) { ln(sx(ct), top - 8, sx(ct), bot + 4, cGr); tx(sgn(ct) + juce::String(ct) + " ct", sx(ct) - 12, bot + 14, cD); }
        std::vector<double> cs; for (int i = 0; i < nv; ++i) { const double u = nv > 1 ? (double) i / (nv - 1) * 2 - 1 : 0, ct = u * dtn, pan = (i % 2 ? 1 : -1) * spd * std::fabs(u); cs.push_back(ct); const auto col = nv < 2 ? cAcc : (pan < 0 ? cBlue : cPink); const float h = (bot - top) * (float) (.55 + .4 * (1 - std::fabs(u))); rc(sx(ct) - 3, bot - h, 6, h, col, (float) (.55 + .4 * (1 - std::fabs(u)))); rc(sx(ct) - 3, bot - h - 3, 6, 3, cT, .8f); }
        const float wy = H - 20; PL pts; for (float X = L; X <= R; X += 2) { const double u = (X - L) / (R - L) * 2; double v = 0; for (double ct : cs) v += std::sin(kTau * (u * 8) * (1 + ct * .0035 * 3)); pts.push_back({ X, wy - (float) (v / std::max(1, nv)) * 13 }); } pl(pts, cAcc, 1.4f, .95f);
        cap(juce::String(nv) + " voices, " + (nv > 1 ? juce::String(juce::CharPointer_UTF8("\xC2\xB1")) + numS(dtn, 0) + " ct" : juce::String("one voice")) + ", width " + juce::String((int) std::lround(spd * 100)) + "%"); tx("grain " + juce::String((int) std::lround(win)) + " ms", W - 8, 11, cD, 1, true);
    }
    else if (t == FX_util)
    {
        namespace q = fxp::util; const double ga = P(q::p_gain), pan = P(q::p_pan); const bool mono = P(q::p_mono) > .5, sw = P(q::p_swap) > .5, dcf = P(q::p_dc) > .5; const int inv = PI(q::p_invert); const float cx = 84, cy = H / 2 + 2, rr = H / 2 - 24;
        ring(cx, cy, rr, cGr, 1); ln(cx - rr, cy, cx + rr, cy, cGr); ln(cx, cy - rr, cx, cy + rr, cGr); ln(cx - rr * .7f, cy + rr * .7f, cx + rr * .7f, cy - rr * .7f, cGr, 1, .6f); ln(cx - rr * .7f, cy - rr * .7f, cx + rr * .7f, cy + rr * .7f, cGr, 1, .6f);
        const double gl = std::cos((pan + 1) * juce::MathConstants<double>::pi / 4) * juce::MathConstants<double>::sqrt2, gr = std::sin((pan + 1) * juce::MathConstants<double>::pi / 4) * juce::MathConstants<double>::sqrt2, lin = std::pow(10.0, ga / 20);
        for (int i = 0; i < 260; ++i) { const double u = i / 260.0 * kTau * 3 + now * .3; double l = std::sin(u) + .45 * std::sin(u * 2.6 + 1), rt = std::sin(u + .55) + .4 * std::sin(u * 3.3); l *= .55; rt *= .55; if (mono) { const double m = (l + rt) / 2; l = m; rt = m; } if (inv == 1 || inv == 3) l = -l; if (inv == 2 || inv == 3) rt = -rt; if (sw) std::swap(l, rt); l *= gl * lin; rt *= gr * lin;
            const float X = cx + (float) (rt - l) * .7071f * rr * .9f, Y = cy - (float) (l + rt) * .7071f * rr * .9f; rc(X - 1, Y - 1, 2, 2, cAcc, .25f + .6f * (i / 260.f)); }
        tx("L", cx - rr - 10, cy - rr + 4, cBlue); tx("R", cx + rr + 3, cy - rr + 4, cPink); tx("mono", cx - 9, cy - rr - 3, cD);
        const float bx = W / 2 + 40, bt = 22, bb = H - 22; auto sy = [&](double db) { return bb - (float) (juce::jlimit(-24.0, 24.0, db) + 24) / 48 * (bb - bt); }; const double dl = ga + 20 * std::log10(std::max(gl, 1e-3)), dr = ga + 20 * std::log10(std::max(gr, 1e-3));
        for (int db : { 24, 12, 0, -12, -24 }) { ln(bx - 6, sy(db), bx + 100, sy(db), cGr); tx(sgn(db) + juce::String(db), bx - 30, sy(db), cD); }
        for (int i = 0; i < 2; ++i) { const double d = i ? dr : dl; const float y0 = sy(0), y1 = sy(d); rc(bx + 10 + i * 40, std::min(y0, y1), 26, std::max(1.5f, std::fabs(y1 - y0)), i ? cPink : cBlue, .9f); tx(juce::String(i ? "R " : "L ") + sgn(d) + numS(d, 1), bx + 6 + i * 40, H - 8, cT); }
        static const char* IV[4] = { "", "invert L, ", "invert R, ", "invert both, " }; cap(juce::String(mono ? "Mono, " : "") + IV[juce::jlimit(0, 3, inv)] + (sw ? "swapped, " : "") + sgn(ga) + numS(ga, 1) + " dB"); if (dcf) tx("DC filter on", W - 8, 11, cGold, 1, true);
    }
    else if (t == FX_vocal)
    {
        namespace q = fxp::vocal; const int md = juce::jlimit(0, 5, PI(q::p_mode)); const double am = P(q::p_amount), vw = P(q::p_vowel), vb = P(q::p_vib), vr = P(q::p_rate), br = P(q::p_bright); const float top = 14, bot = H - 36; freqGrid(g, G);
        static const double F0[6] = { 300, 75, 220, 170, 110, 0 }, FS[6] = { 1.4, .72, 1, 1, 1, 1 }; const double f0b = F0[md], fs = FS[md], A0 = kFxVow[0][0], A1 = kFxVow[0][1], U0 = kFxVow[4][0], U1 = kFxVow[4][1];
        const double f1 = (A0 + (U0 - A0) * vw) * fs, f2 = (A1 + (U1 - A1) * vw) * fs, f3 = 2500 * fs, vib = std::sin(now * kTau * vr) * vb * (md == 2 ? .035 : .012);
        auto env = [&](double f) { const double qq = md == 4 ? 3 : 5; double m = std::max({ 1 / (1 + std::pow(qq * (f / f1 - f1 / f), 2)), .8 / (1 + std::pow(qq * (f / f2 - f2 / f), 2)), .55 / (1 + std::pow(qq * (f / f3 - f3 / f), 2)), md == 2 ? .9 / (1 + std::pow(8 * (f / 3000 - 3000 / f), 2)) : 0.0 }); return std::max(.12 * std::pow(f / 200, br * .4) * .4, m); };
        PL pe; for (float X = 30; X <= W - 6; X += 2) { const double f = xf(X); pe.push_back({ X, bot - (float) juce::jlimit(0.0, 1.0, md == 5 ? .5 * env(f) : env(f)) * (bot - top) }); } pl(pe, cGold, 1.5f, .9f);
        if (md == 5) { for (float X = 32; X < W - 6; X += 4) { const double f = xf(X); const float h = (bot - top) * (float) (env(f) * (.25 + .75 * fxH((int) std::lround(X), (int) std::floor(now * 14))) * am); rc(X, bot - h, 2, h, cD, .7f); } }
        else { const int nv = md == 3 ? 4 : 1; for (int v = 0; v < nv; ++v) { const double d0 = md == 3 ? (v - 1.5) * .012 : 0, f0 = f0b * (1 + d0 + vib); for (int k = 1; k <= 60; ++k) { const double f = f0 * k; if (f > 19000) break; const float X = fx(f); if (X < 30) continue; const float h = (bot - top) * (float) (env(f) * (md == 4 ? .9 : .9 / std::pow(k, .35)) * am); rc(X - 1, bot - h, 2, h, v % 2 ? cPink : cAcc, md == 3 ? .6f : .9f); } } }
        const float sy = H - 17; ln(30, sy, W - 8, sy, cGr); PL vp; for (float X = 30; X <= W - 8; X += 2) { const double u = (X - 30) / (W - 38); vp.push_back({ X, sy - (float) std::sin(kTau * (u * vr * .9 + now * vr * .15)) * (float) vb * 12 * (md == 2 ? 1.6f : 1.f) }); } pl(vp, cPurple, 1.3f);
        tx("vibrato " + numS(vr, 1) + " Hz " + juce::String((int) std::lround(vb * 100)) + "%", W - 8, 11, cD, 1, true); cap(itemOf(q::p_mode, md) + (md == 5 ? juce::String(": noise, no pitch") : ", pitch " + juce::String((int) std::lround(f0b)) + " Hz"));
    }
    else if (t == FX_xdelay)
    {
        namespace q = fxp::xdelay; const int sy = PI(q::p_sync); const double tm = sy > 0 ? 60000 / bpm * kFxBeatsSync[juce::jlimit(0, 12, sy)] : P(q::p_time), ra = P(q::p_ratio), fb = P(q::p_fb), cr = P(q::p_cross), lc = P(q::p_lc), hc = P(q::p_hc); const float L = 12, R = W - 10, top = 14, lane = 24; const double tl = tm, tr = tm * ra, span = std::max(tl, tr) * 5.2;
        auto sx = [&](double ms) { return L + (float) (ms / span) * (R - L); };
        for (int ch = 0; ch < 2; ++ch) { const float y = top + ch * (lane + 4); rc(L, y + lane, R - L, 1, cGr); rc(L, y + 2, 2, lane - 2, ch ? cPink : cBlue, .5f); }
        for (int s0 = 0; s0 < 2; ++s0) { double a = 1, ms = 0; int side = s0, k = 0; while (k < 10 && a > .03) { ms += side == 0 ? tl : tr; if (ms > span) break; const float y = top + side * (lane + 4); rc(sx(ms) - 1, y + lane - (lane - 4) * (float) a, 3, (lane - 4) * (float) a, side ? cPink : cBlue, .95f);
            if (cr > .04) { const float y2 = top + (1 - side) * (lane + 4); rc(sx(ms) - 1, y2 + lane - (lane - 4) * (float) (a * cr), 3, (lane - 4) * (float) (a * cr), side ? cBlue : cPink, .55f); ln(sx(ms), y + lane, sx(ms), y2 + lane, cD, 1, .35f); }
            if (cr > .5) side = 1 - side; a *= fb; ++k; } }
        const float fy0 = top + 2 * (lane + 4) + 12, fy1 = H - 14; tx("0", L, fy0 - 3, cD); tx(juce::String((int) std::lround(span)) + " ms", R, fy0 - 3, cD, 1, true); for (int db : { 0, -12, -24 }) { const float y = fy0 + (float) (-db) / 30 * (fy1 - fy0); ln(L, y, R, y, cGr); }
        PL pp; for (float X = L; X <= R; X += 2) { const double f = 20 * std::pow(1000.0, (X - L) / (R - L)), a = 1 / std::sqrt(1 + std::pow(lc / f, 4)), b = 1 / std::sqrt(1 + std::pow(f / hc, 4)); pp.push_back({ X, fy0 + (float) juce::jlimit(0.0, 30.0, -20 * std::log10(a * b + 1e-4)) / 30 * (fy1 - fy0) }); } pl(pp, cAcc, 1.8f);
        for (double f : { 100.0, 1000.0, 10000.0 }) tx(hzText(f), L + (float) (std::log(f / 20) / std::log(1000.0)) * (R - L) - 8, H - 3, cD);
        cap("left " + juce::String((int) std::lround(tl)) + " ms, right " + juce::String((int) std::lround(tr)) + " ms, cross " + juce::String((int) std::lround(cr * 100)) + "%");
    }
    return true;
}
