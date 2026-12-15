// Drawn shapes (the Draw mode of a modulator and the Custom shape of an LFO): a list of points with a curve per segment, like the mockup.
// Points live in the patch (envpts, same format as the mockup) and are baked into the table the engine reads. Included by PluginEditor.cpp.
namespace {
struct ShapePt { double x, y, c; int t; }; // t: 0 curve, 1 smooth, 2 step
inline double epCurve(double t, double c) { return c >= 0 ? std::pow(t, 1 + 3 * c) : 1 - std::pow(1 - t, 1 - 3 * c); }
inline double epSeg(const ShapePt& a, const ShapePt& b, double t) { if (a.t == 2) return a.y; if (a.t == 1) { const double u = epCurve(t, a.c); return a.y + (b.y - a.y) * (u * u * (3 - 2 * u)); } return a.y + (b.y - a.y) * epCurve(t, a.c); }
inline double epAt(const std::vector<ShapePt>& p, double x) { if (p.size() < 2) return p.empty() ? 0.0 : p[0].y; size_t s = 0; while (s + 2 < p.size() && x > p[s + 1].x) ++s; const auto& a = p[s]; const auto& b = p[s + 1]; const double t = b.x > a.x ? juce::jlimit(0.0, 1.0, (x - a.x) / (b.x - a.x)) : 1.0; return epSeg(a, b, t); }
inline std::vector<ShapePt> ptsFromVar(const juce::var& v)
{
    std::vector<ShapePt> p; if (auto* a = v.getArray()) for (auto& q : *a) { ShapePt s { 0, 0, 0, 0 };
        if (q.isArray()) { s.x = (double) q[0]; s.y = (double) q[1]; s.c = q.size() > 2 ? (double) q[2] : 0.0; s.t = q.size() > 3 ? (int) q[3] : 0; }
        else { s.x = (double) q["x"]; s.y = (double) q["y"]; s.c = q.hasProperty("c") ? (double) q["c"] : 0.0; s.t = q.hasProperty("t") ? (int) q["t"] : 0; } p.push_back(s); }
    std::sort(p.begin(), p.end(), [](const ShapePt& a, const ShapePt& b) { return a.x < b.x; }); if (p.size() >= 2) { p.front().x = 0; p.back().x = 1; } return p;
}
}

struct Ed::ShapeEdit
{
    Ed& ed; juce::String key; int hot = -1, drag = -1, seg = -1; double segC0 = 0; float y0 = 0;
    explicit ShapeEdit(Ed& e) : ed(e) {}
    bool lfo() const { return key.startsWithChar('l'); } int index() const { return key.substring(1).getIntValue(); }
    std::vector<ShapePt> pts() const
    {
        auto& P = ed.proc; if (P.envpts.isObject() && P.envpts.hasProperty(juce::Identifier(key))) { auto p = ptsFromVar(P.envpts[juce::Identifier(key)]); if (p.size() >= 2) return p; }
        // no points yet: read them off the table that is there (9 points for an envelope, 17 for an LFO shape)
        const bool L = lfo(); const int i = index(); const auto& a = L ? P.custom[juce::jlimit(0, 19, i)] : P.draw[juce::jlimit(0, 15, i)]; const int n = (int) a.size(), K = L ? 16 : 8; std::vector<ShapePt> p;
        for (int k = 0; k <= K; ++k) { const double v = n > 0 ? a[(size_t) (juce::jmin(n - 1, (int) std::lround((double) k / K * n)) % n)] : (L ? 0.0 : std::exp(-(double) k)); p.push_back({ (double) k / K, L ? (v + 1) / 2 : v, 0, 0 }); }
        return p;
    }
    void store(std::vector<ShapePt> p)
    {
        auto& P = ed.proc; if (p.size() < 2) return; std::sort(p.begin(), p.end(), [](const ShapePt& a, const ShapePt& b) { return a.x < b.x; }); p.front().x = 0; p.back().x = 1;
        if (!P.envpts.isObject()) P.envpts = juce::var(new juce::DynamicObject());
        juce::Array<juce::var> arr; for (auto& q : p) { auto* o = new juce::DynamicObject(); o->setProperty("x", q.x); o->setProperty("y", juce::jlimit(0.0, 1.0, q.y)); o->setProperty("c", q.c); if (q.t) o->setProperty("t", q.t); arr.add(juce::var(o)); }
        P.envpts.getDynamicObject()->setProperty(juce::Identifier(key), arr);
        const bool L = lfo(); const int i = index(), N = L ? 256 : 512; std::vector<float> out((size_t) N);
        for (int k = 0; k < N; ++k) { const double x = (double) k / (L ? N : N - 1), y = juce::jlimit(0.0, 1.0, epAt(p, x)); out[(size_t) k] = (float) (L ? y * 2 - 1 : y); }
        if (L) P.custom[juce::jlimit(0, 19, i)] = out; else P.draw[juce::jlimit(0, 15, i)] = out; P.commitShapes(); ++ed.shapeVer;
    }
    static juce::Rectangle<float> inner(juce::Rectangle<float> r) { return r.reduced(7, 8); }
    static juce::Point<float> at(juce::Rectangle<float> in, const ShapePt& q) { return { in.getX() + (float) q.x * in.getWidth(), in.getBottom() - (float) juce::jlimit(0.0, 1.0, q.y) * in.getHeight() }; }
    int hit(juce::Rectangle<float> r, const std::vector<ShapePt>& p, juce::Point<float> m) const { const auto in = inner(r); int best = -1; float bd = 9; for (int i = 0; i < (int) p.size(); ++i) { const float d = at(in, p[(size_t) i]).getDistanceFrom(m); if (d < bd) { bd = d; best = i; } } return best; }
    void paint(juce::Graphics& g, juce::Rectangle<float> r, bool big) const
    {
        const auto in = inner(r); const auto p = pts(); g.setColour(cGrid); for (int i = 0; i <= 4; ++i) { g.fillRect(in.getX() + in.getWidth() * i / 4, in.getY(), 1.f, in.getHeight()); g.fillRect(in.getX(), in.getY() + in.getHeight() * i / 4, in.getWidth(), 1.f); }
        if (big) { g.setColour(cGrid.brighter(.15f)); for (int i = 1; i < 16; ++i) if (i % 4) g.fillRect(in.getX() + in.getWidth() * i / 16, in.getY(), 1.f, in.getHeight()); }
        juce::Path c; const int n = juce::jmax(2, (int) in.getWidth()); for (int i = 0; i < n; ++i) { const double x = (double) i / (n - 1); const float X = in.getX() + (float) i, Y = in.getBottom() - (float) juce::jlimit(0.0, 1.0, epAt(p, x)) * in.getHeight(); if (i) c.lineTo(X, Y); else c.startNewSubPath(X, Y); }
        juce::Path fill = c; const float base = lfo() ? in.getCentreY() : in.getBottom(); fill.lineTo(in.getRight(), base); fill.lineTo(in.getX(), base); fill.closeSubPath(); g.setColour(cGold.withAlpha(.14f)); g.fillPath(fill); g.setColour(cGold); g.strokePath(c, juce::PathStrokeType(2.f));
        for (int i = 0; i < (int) p.size(); ++i) { const auto q = at(in, p[(size_t) i]); const float rad = i == hot ? 5.f : 3.6f; g.setColour(p[(size_t) i].t == 2 ? cAcc : p[(size_t) i].t == 1 ? cLilac : cText); g.fillEllipse(q.x - rad, q.y - rad, rad * 2, rad * 2); g.setColour(cPink); g.drawEllipse(q.x - rad, q.y - rad, rad * 2, rad * 2, i == hot ? 2.f : 1.f); }
    }
    bool move(juce::Point<float> m, juce::Rectangle<float> r) { const int h = hit(r, pts(), m); if (h != hot) { hot = h; return true; } return false; }
    void down(const juce::MouseEvent& e, juce::Rectangle<float> r, juce::Component* owner)
    {
        auto p = pts(); const int h = hit(r, p, e.position); drag = -1; seg = -1; hot = h;
        if (h >= 0 && e.mods.isPopupMenu())
        {
            juce::PopupMenu m; m.addItem(1, "Curve to the next point", true, p[(size_t) h].t == 0); m.addItem(2, "Smooth S to the next point", true, p[(size_t) h].t == 1); m.addItem(3, "Step: hold until the next point", true, p[(size_t) h].t == 2); if (h > 0 && h + 1 < (int) p.size()) { m.addSeparator(); m.addItem(4, "Delete this point"); }
            juce::Component::SafePointer<juce::Component> sp(owner); auto* self = this;
            m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(owner), [sp, self, h](int r2) { if (sp == nullptr || r2 <= 0) return; auto q = self->pts(); if (h >= (int) q.size()) return; if (r2 == 4) q.erase(q.begin() + h); else q[(size_t) h].t = r2 - 1; self->store(q); sp->repaint(); });
            return;
        }
        if (h >= 0) { drag = h; return; }
        const auto in = inner(r); const double x = juce::jlimit(0.0, 1.0, (double) (e.position.x - in.getX()) / in.getWidth()); for (int i = 0; i + 1 < (int) p.size(); ++i) if (x >= p[(size_t) i].x && x <= p[(size_t) i + 1].x) { seg = i; segC0 = p[(size_t) i].c; y0 = e.position.y; break; }
    }
    void dragTo(const juce::MouseEvent& e, juce::Rectangle<float> r)
    {
        auto p = pts(); const auto in = inner(r);
        if (drag >= 0 && drag < (int) p.size())
        {
            double x = juce::jlimit(0.0, 1.0, (double) (e.position.x - in.getX()) / in.getWidth()); const double y = juce::jlimit(0.0, 1.0, (double) (in.getBottom() - e.position.y) / in.getHeight());
            if (drag == 0) x = 0; else if (drag + 1 == (int) p.size()) x = 1; else x = juce::jlimit(p[(size_t) drag - 1].x + .002, p[(size_t) drag + 1].x - .002, x);
            p[(size_t) drag].x = x; p[(size_t) drag].y = y; store(p);
        }
        else if (seg >= 0 && seg + 1 < (int) p.size()) { const double dir = p[(size_t) seg + 1].y >= p[(size_t) seg].y ? 1.0 : -1.0; p[(size_t) seg].c = juce::jlimit(-1.0, 1.0, segC0 + dir * (double) (e.position.y - y0) / 70.0); store(p); }
    }
    void up() { drag = -1; seg = -1; }
    void dbl(const juce::MouseEvent& e, juce::Rectangle<float> r)
    {
        auto p = pts(); const int h = hit(r, p, e.position); const auto in = inner(r);
        if (h > 0 && h + 1 < (int) p.size()) p.erase(p.begin() + h);
        else if (h < 0 && p.size() < 64) p.push_back({ juce::jlimit(.001, .999, (double) (e.position.x - in.getX()) / in.getWidth()), juce::jlimit(0.0, 1.0, (double) (in.getBottom() - e.position.y) / in.getHeight()), 0, 0 });
        store(p);
    }
    void loadPreset(const juce::var& arr) { auto p = ptsFromVar(arr); if (p.size() >= 2) store(p); }
};

// One overlay above the page, used for the Guide and for the large shape editor.
struct Ed::Overlay : public juce::Component
{
    Ed& ed; int mode = 0; ShapeEdit shape; int smpO = 0; // mode 1 guide, 2 shape editor, 3 sample editor (oscillator smpO)
    explicit Overlay(Ed& e) : ed(e), shape(e) { setBounds(0, 0, (int) kW, (int) kH); setVisible(false); }
    juce::Rectangle<float> panel() const { return mode == 2 || mode == 3 ? rc(kW / 2 - 420, 180, 840, 440) : rc(kW / 2 - 330, 150, 660, 470); }
    juce::Rectangle<float> closeR() const { const auto p = panel(); return rc(p.getRight() - 84, p.getBottom() - 38, 70, 26); }
    juce::Rectangle<float> shapesR() const { const auto p = panel(); return rc(p.getX() + 16, p.getBottom() - 38, 90, 26); }
    juce::Rectangle<float> editR() const { const auto p = panel(); return rc(p.getX() + 16, p.getY() + 50, p.getWidth() - 32, p.getHeight() - 100); }
    static constexpr int kSmpBtns = whisker::kSmpEditCount + 2; // the edits, then Undo and Revert
    juce::Rectangle<float> smpBtnR(int i) const { const auto p = panel(); const float w = (p.getWidth() - 32) / kSmpBtns; return rc(p.getX() + 16 + i * w, p.getBottom() - 76, w - 4, 26); }
    juce::Rectangle<float> smpWaveR() const { const auto p = panel(); return rc(p.getX() + 16, p.getY() + 50, p.getWidth() - 32, p.getHeight() - 140); }
    juce::String smpBtnLabel(int i) const { static const char* S[] = { "Normalize", "Reverse", "Fade in", "Fade out", "Trim", "No DC", "+3 dB", "-3 dB", "Undo", "Revert" }; return S[i]; }
    void paintSample(juce::Graphics& g)
    {
        const auto p = panel(); auto& P = ed.proc; const int o = smpO; const whisker::Sample* sb = P.smp[o].get();
        paintText(g, "SAMPLE EDITOR, OSC " + juce::String::charToString((juce::juce_wchar) ('A' + o)) + (sb ? "   " + juce::String(sb->name) : juce::String()), rc(p.getX() + 20, p.getY() + 14, 600, 22), cMist, font(18, 700, false, 1.2f), juce::Justification::centredLeft);
        const auto r = smpWaveR(); paintBox(g, r, cDisp, cLine, 5);
        if (sb == nullptr || sb->z.empty()) { paintText(g, "No sample loaded. Pick one in the sample menu of this oscillator.", r, cDim, font(13)); }
        else
        {
            int zi = 0, bd = 1 << 30; for (int i = 0; i < (int) sb->z.size(); ++i) { const auto& z = sb->z[(size_t) i]; const int d = (60 >= z.lo && 60 <= z.hi) ? 0 : std::abs(60 - z.root) * 4; if (d < bd) { bd = d; zi = i; } }
            const auto& z = sb->z[(size_t) zi]; const int n = (int) z.d.size(); const float mid = r.getCentreY(), hh = r.getHeight() * .46f; const int W = juce::jmax(2, (int) r.getWidth());
            float pk = 0; for (float v : z.d) pk = juce::jmax(pk, std::fabs(v));
            g.setColour(cLine); g.drawHorizontalLine((int) mid, r.getX(), r.getRight());
            for (const float db : { -6.f, -12.f }) { const float a = std::pow(10.f, db / 20) * hh; g.setColour(cLine.withAlpha(.5f)); g.drawHorizontalLine((int) (mid - a), r.getX(), r.getRight()); g.drawHorizontalLine((int) (mid + a), r.getX(), r.getRight()); paintText(g, juce::String((int) db) + " dB", rc(r.getRight() - 50, mid - a - 13, 46, 12), cDim, font(10), juce::Justification::centredRight); }
            paintText(g, "0 dB", rc(r.getRight() - 50, mid - hh - 1, 46, 12), cDim, font(10), juce::Justification::centredRight);
            g.setColour(cAcc.withAlpha(.85f));
            for (int x = 0; x < W && n > 0; ++x) { const int a = (int) ((int64_t) x * n / W), b = juce::jmax(a + 1, (int) ((int64_t) (x + 1) * n / W)); float lo = 0, hi = 0; for (int i = a; i < b && i < n; ++i) { lo = juce::jmin(lo, z.d[(size_t) i]); hi = juce::jmax(hi, z.d[(size_t) i]); } g.drawVerticalLine((int) (r.getX() + x), mid - hi * hh, mid - lo * hh + 1); }
            if (z.le > z.ls) { g.setColour(cGold); for (double m : { z.ls, z.le }) g.drawVerticalLine((int) (r.getX() + m / n * r.getWidth()), r.getY(), r.getBottom()); }
            const double secs = n / z.sr; paintText(g, juce::String(secs, 2) + " s   peak " + (pk > 1e-6f ? juce::String(20 * std::log10(pk), 1) + " dB" : juce::String("silent")), rc(r.getX() + 8, r.getY() + 4, 300, 14), cDim, font(11), juce::Justification::centredLeft);
        }
        for (int i = 0; i < kSmpBtns; ++i) { const bool en = sb != nullptr && (i < whisker::kSmpEditCount || P.smpEdit[o].isNotEmpty()); paintBox(g, smpBtnR(i), i >= whisker::kSmpEditCount ? cSelBg : cBtn, cLine); paintText(g, smpBtnLabel(i), smpBtnR(i), en ? cText : cDim, font(12)); }
        juce::StringArray ed2; for (auto& c : juce::StringArray::fromTokens(P.smpEdit[o], ",", "")) { const int k = whisker::smpEditIndex(c.toStdString()); if (k >= 0) ed2.add(whisker::kSmpEditNames[k]); }
        paintText(g, ed2.isEmpty() ? juce::String("No edits: the original sound.") : "Edits, in order: " + ed2.joinIntoString(", "), rc(p.getX() + 16, p.getBottom() - 38, p.getWidth() - 120, 26), cDim, font(11), juce::Justification::centredLeft);
    }
    juce::String smpBtnTip(int i) const { return i < whisker::kSmpEditCount ? juce::String(whisker::kSmpEditTips[i]) : i == whisker::kSmpEditCount ? juce::String("Takes back the last edit.") : juce::String("Removes every edit: back to the sound as it was loaded."); }
    void open(int m, const juce::String& key = {}) { mode = m; shape.key = key; shape.hot = -1; setVisible(true); toFront(false); repaint(); }
    void close() { setVisible(false); ed.rebindAll(); }
    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour(0xb0000000)); const auto p = panel(); paintBox(g, p, cPanel, cLilac, 10);
        if (mode == 1)
        {
            paintText(g, "GUIDE", rc(p.getX() + 20, p.getY() + 14, 300, 22), cMist, font(18, 700, false, 1.2f), juce::Justification::centredLeft);
            static const char* lines[] = {
                "Play: click the keys at the bottom or play from your MIDI keyboard or DAW. The two wheels on the left are pitch bend and mod wheel. Pick a pattern bottom right and press Play demo to hear the sound while you tweak; the demo never changes the preset.",
                "Sound: three oscillator slots with two pages each (A to F). Wavetable, Sample or Granular mode, unison up to 16 voices, two warp modes, FM, AM or ring mod from any oscillator, the sub or the noise, an attack sound per oscillator, plus sub and noise.",
                "Filter: two filters, 47 types, in series or side by side. Drag in the curves to move the cutoff.",
                "Mod + Matrix: drag a round handle of an envelope, LFO or macro onto any knob. Right click a knob for more. A modulator can be an ADSR envelope, a drawn shape, an LFO or a random source.",
                "FX: a rack per track and bus. Every effect you add is stacked top to bottom; each has its own display, presets and Mix. Band Split gives every band its own chain.",
                "Mixer: dB faders, pan, two sends, mute and solo, and routing between tracks.",
                "Wave Lab: make your own wavetable for an oscillator: start from a factory table, draw frames, shape the harmonics, or load an audio file. Load a sample for the Sample and Granular modes there too.",
                "Hover a control for a moment to read what it does. Double click a knob to reset it. Hold Shift while dragging for fine steps.",
                "Window: drag the bottom right corner to resize. Double click a wood side to go back to the default size." };
            float y = p.getY() + 50; g.setFont(font(13)); for (auto* l : lines) { g.setColour(cAcc); g.fillEllipse(p.getX() + 22, y + 6, 5, 5); g.setColour(cText); g.drawFittedText(l, (int) p.getX() + 36, (int) y, (int) p.getWidth() - 58, 44, juce::Justification::topLeft, 3, 1.f); y += 42; }
        }
        else if (mode == 2)
        {
            const bool L = shape.lfo(); paintText(g, L ? "LFO SHAPE " + juce::String(shape.index() < 4 ? shape.index() + 1 : shape.index() - 3) : "DRAWN SHAPE OF MODULATOR " + juce::String(shape.index() + 1), rc(p.getX() + 20, p.getY() + 14, 400, 22), cMist, font(18, 700, false, 1.2f), juce::Justification::centredLeft);
            paintBox(g, editR(), cDisp, cLine, 5); shape.paint(g, editR(), true);
            paintBox(g, shapesR(), cSelBg, cLilac); paintText(g, "Shapes", shapesR(), cMist, font(12));
            g.setColour(cDim); g.setFont(font(11)); g.drawFittedText("Drag a point to move it. Double click empty space to add a point, double click a point to delete it. Drag between two points to bend the line. Right click a point: curve, smooth or step.", (int) shapesR().getRight() + 14, (int) shapesR().getY() - 4, (int) (closeR().getX() - shapesR().getRight() - 28), 34, juce::Justification::centredLeft, 3, 1.f);
        }
        else if (mode == 3) paintSample(g);
        paintBox(g, closeR(), cBtn, cLine); paintText(g, "Close", closeR(), cText, font(12));
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        if (closeR().contains(e.position) || !panel().contains(e.position)) { close(); return; }
        if (mode == 3) { for (int i = 0; i < kSmpBtns; ++i) if (smpBtnR(i).contains(e.position)) { ed.sampleOp(smpO, i < whisker::kSmpEditCount ? juce::String(whisker::kSmpEditCodes[i]) : i == whisker::kSmpEditCount ? juce::String("undo") : juce::String("revert")); repaint(); } return; }
        if (mode == 2) { if (shapesR().contains(e.position)) { ed.shapesMenu(this, shape.key); return; } if (editR().contains(e.position)) { shape.down(e, editR(), this); repaint(); } }
    }
    void mouseDrag(const juce::MouseEvent& e) override { if (mode == 2) { shape.dragTo(e, editR()); repaint(); } }
    void mouseUp(const juce::MouseEvent&) override { shape.up(); }
    void mouseMove(const juce::MouseEvent& e) override { if (mode == 2 && shape.move(e.position, editR())) repaint(); }
    void mouseDoubleClick(const juce::MouseEvent& e) override { if (mode == 2 && editR().contains(e.position)) { shape.dbl(e, editR()); repaint(); } }
};
