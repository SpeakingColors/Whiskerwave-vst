#include "PluginEditor.h"
#include <juce_dsp/juce_dsp.h>
#include <set>
#include <cstring>
using namespace whisker; using namespace wwui; using namespace wwl;
namespace { constexpr int kCheek = 36; constexpr float kPageX = 10.f, kPageY = 96.f, kPageW = kW - 20.f, kPageH = 646.f;
juce::Rectangle<float> rc(float x, float y, float w, float h) { return { x, y, w, h }; } }
using Ed = WhiskerwaveEditor;
#include "EditorShape.inc"

// ================================================================= one control of the mockup
struct Ed::Widget : public juce::Component, public juce::SettableTooltipClient
{
    Ed& ed; const Ctl* c = nullptr; char type; Bind b; double last = -1.0e30, startN = 0; int lastAux = -1; juce::String lastText; bool over = false;
    Widget(Ed& e, const Ctl* ctl) : ed(e), c(ctl), type(ctl->type), se(e) { setBounds(juce::Rectangle<float>(c->x, c->y, c->w, c->h).getSmallestIntegerContainer()); rebind(); }
    Widget(Ed& e, char t, Bind bb) : ed(e), type(t), b(std::move(bb)), se(e) { setTooltip(b.tip); }
    float ox() const { return c ? c->x - (float) getX() : 0.f; } float oy() const { return c ? c->y - (float) getY() : 0.f; }
    juce::Rectangle<float> area() const { return c ? rc(ox(), oy(), c->w, c->h) : getLocalBounds().toFloat(); }
    void rebind()
    {
        if (c == nullptr) return;
        if (type == 'k' || type == 's' || type == 'g' || type == 't' || type == 'l' || type == 'f') b = bindParam(ed.proc, ed.keyFor(c->key, c->grp));
        juce::String t = juce::String::fromUTF8(c->tip); if (t.isEmpty()) t = b.tip; setTooltip(t); last = -1.0e30; repaint();
    }
    int tabIdx() const { return ed.proc.tableOf(ed.oscOf(c->grp)); }
    void tick()
    {
        if (type == 'c') { const int kd = c->a; if (kd == 1 || kd == 2 || kd == 3 || kd == 7) { repaint(); return; } const double sg = dispSig(); if (sg != last) { last = sg; repaint(); } return; }
        if (type == 'h') { const int n = ed.useCount(c->key); if (n != lastAux) { lastAux = n; repaint(); } return; }
        if (type == 'M' || type == 'X' || type == 'V') { double sg = ed.padSel + (ed.matrixList ? 10 : 0); for (auto& s2 : ed.proc.slots) sg += s2.a * 3.1 + s2.s.hashCode() % 97 + s2.d.hashCode() % 89 + (s2.b ? .5 : 0); sg += (double) ed.proc.slots.size() * 1000; if (sg != last) { last = sg; repaint(); } return; }
        if (type == 'n') { if (lastText != ed.proc.patchName) { lastText = ed.proc.patchName; repaint(); } return; }
        if (type == 'T') { const int t = tabIdx() + 100 * ed.proc.userTabVer[ed.oscOf(c->grp)]; if (t != lastAux) { lastAux = t; repaint(); } return; }
        if (type == 'd') { const int t = ed.proc.demoSel.load(); if (t != lastAux) { lastAux = t; repaint(); } return; }
        if (type == 'a') { int s2 = 0; switch (c->a) { case 20: s2 = ed.proc.isFav(ed.proc.patchName) ? 1 : 0; break; case 21: s2 = ed.proc.histPos > 0; break; case 22: s2 = ed.proc.histPos + 1 < (int) ed.proc.hist.size(); break; case 27: s2 = ed.proc.demoOn.load(); break; case 28: s2 = ed.proc.muted[juce::jlimit(0, 6, c->b)].load(); break; case 29: s2 = ed.proc.solo[juce::jlimit(0, 3, c->b)].load(); break; default: return; } if (s2 != lastAux) { lastAux = s2; repaint(); } return; }
        if (type == 'q' || type == 'L') { repaint(); return; }
        if (b.valid()) { const double v = b.get(); if (v != last) { last = v; repaint(); } }
    }
    void setV(double v) { if (b.valid()) { b.set(juce::jlimit(b.mn, b.mx, v)); } }
    void paint(juce::Graphics& g) override;
    void paintDisplay(juce::Graphics& g, juce::Rectangle<float> r);
    double pvk(const juce::String& k) const { const int i = pidx(k.toStdString()); return i >= 0 ? (double) ed.proc.paramValue(i) : 0.0; }
    double dispSig() const; // changes when the picture of a display has to be drawn again
    void setK(const juce::String& k, double v) { if (auto* p = ed.proc.apvts.getParameter(k.replaceCharacter('.', '_'))) p->setValueNotifyingHost(p->convertTo0to1((float) v)); }
    void padDrag(const juce::MouseEvent& e);
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override { if (type == 'c') { se.up(); return; } if (type == 'h') { if (ed.dragSrc.isNotEmpty()) ed.dragEnd(e.getEventRelativeTo(getParentComponent()).position); return; }
        if ((type == 'k' || type == 'f') && b.valid() && dragging) { b.end(); dragging = false; } if (type == 'w' && c && c->a == 0) { wheelV = 0; ed.proc.midiFromUi(juce::MidiMessage::pitchWheel(1, 8192)); repaint(); } }
    void mouseDoubleClick(const juce::MouseEvent& e) override { if (drawMode()) { se.key = drawKey(); se.dbl(e, area()); repaint(); return; } if ((type == 'k' || type == 'f') && b.valid()) { b.begin(); b.set(b.def); b.end(); } }
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w) override {
        if (type == 'M' && hotR >= 0 && hotC >= 0) { bool any = false; for (auto& s2 : ed.proc.slots) if (Ed::rowOf(s2.d) == hotR && s2.s == srcId(hotC)) { s2.a = juce::jlimit(-1.0, 1.0, s2.a + (w.deltaY > 0 ? .05 : -.05)); any = true; } if (any) { ed.proc.commitSlots(); repaint(); } return; }
        if ((type == 'k' || type == 'f') && b.valid()) { b.begin(); b.set(b.fromN(b.toN(b.get()) + w.deltaY * .15)); b.end(); } }
    void menuFor(juce::StringArray items, int current, std::function<void(int)> fn)
    {
        juce::PopupMenu m; for (int i = 0; i < items.size(); ++i) m.addItem(i + 1, items[i], true, i == current);
        m.setLookAndFeel(&getLookAndFeel()); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [fn](int r) { if (r > 0) fn(r - 1); });
    }
    void mouseMove(const juce::MouseEvent& e) override { if (drawMode()) { se.key = drawKey(); if (se.move(e.position, area())) repaint(); return; } if (type == 'M') { const int cc2 = (int) ((e.position.x - ox()) / c->lfs), rr2 = (int) ((e.position.y - oy()) / c->vfs); if (cc2 != hotC || rr2 != hotR) { hotC = cc2; hotR = rr2; repaint(); } } }
    void mouseExit(const juce::MouseEvent&) override { if (type == 'M') { hotC = hotR = -1; repaint(); } }
    void gridClick();
    bool dragging = false; double wheelV = 0; int seqStart = 0, hotR = -1, hotC = -1; ShapeEdit se;
    bool drawMode() const { return type == 'c' && c != nullptr && c->a == 5 && ed.envMode() == 1; }
    juce::String drawKeyOf() const { return "e" + juce::String(ed.envSel - 1); }
    juce::String drawKey() const { return "e" + juce::String(ed.envSel - 1); }
};

void Ed::Widget::paint(juce::Graphics& g)
{
    const auto r = area(); const bool dim = c && c->grp >= 1 && c->grp <= 3 && ed.proc.paramValue(pidx(std::string(1, "abcdef"[ed.oscOf(c->grp)]) + ".on")) < .5f && type != 'l' && type != 'G';
    if (dim) g.setOpacity(.45f);
    bool soft = false; if (type == 'k' && c != nullptr && b.key.endsWith(".ub")) { const int us = (int) pvk(b.key.dropLastCharacters(2) + "us"); soft = !(us == 1 || us == 2); } // Blend only works in the Classic+ and JP styles
    const float al = dim ? .45f : soft ? .4f : 1.f;
    switch (type)
    {
        case 'k':
        {
            if (!b.valid()) return; const double v = b.get(), n = b.toN(v);
            const auto cr = c ? rc(c->cx - (float) getX(), c->cy - (float) getY(), c->cw, c->ch) : rc((getWidth() - 40) / 2.f, 0, 40, 40);
            paintKnob(g, cr, n, b.bipolar(), al);
            int k = 0; for (auto& s : ed.proc.slots) if (s.d == b.key && !s.b) { const float cx = cr.getCentreX(), cy = cr.getCentreY(), rr = cr.getWidth() / 2 - 7, a0 = juce::MathConstants<float>::pi * 1.25f, sw = juce::MathConstants<float>::pi * 1.5f; const double lo = juce::jlimit(0.0, 1.0, n), hi = juce::jlimit(0.0, 1.0, n + s.a);
                juce::Path p; p.addCentredArc(cx, cy, rr, rr, 0, a0 + sw * (float) std::min(lo, hi), a0 + sw * (float) std::max(lo, hi), true); g.setColour(srcColour(s.s).withMultipliedAlpha(al)); g.strokePath(p, juce::PathStrokeType(2.f)); ++k; }
            const float ly = c ? c->a / 10.f + oy() : cr.getBottom() + 2, vy = c ? c->b / 10.f + oy() : cr.getBottom() + 14, lfs = c ? c->lfs : 9.f, vfs = c ? c->vfs : 9.f;
            paintText(g, (c ? juce::String::fromUTF8(c->label) : b.label).toUpperCase(), rc(-10, ly - 1, (float) getWidth() + 20, lfs + 3), cDim.withMultipliedAlpha(al), font(lfs, 400, false, .4f));
            paintText(g, b.text(v).removeCharacters(" "), rc(-10, vy - 1, (float) getWidth() + 20, vfs + 3), cGold.withMultipliedAlpha(al), font(vfs, 400, true, .2f));
            break;
        }
        case 's': case 'T': case 'd':
        {
            paintBox(g, r, cBtn.withMultipliedAlpha(al), cLine.withMultipliedAlpha(al));
            juce::String t = type == 'T' ? ed.proc.tableName(ed.oscOf(c->grp)) : type == 'd' ? (ed.proc.demos.empty() ? juce::String("No demo") : ed.proc.demos[(size_t) juce::jlimit(0, (int) ed.proc.demos.size() - 1, ed.proc.demoSel.load())].name) : (b.valid() ? b.text(b.get()) : juce::String());
            if (type == 's' && b.key.endsWith(".ms")) t = "by " + t;
            paintText(g, t, r.withTrimmedLeft(8).withTrimmedRight(18), cText.withMultipliedAlpha(al), font(12), juce::Justification::centredLeft);
            juce::Path ch; const float ax = r.getRight() - 12, ay = r.getCentreY() - 2; ch.startNewSubPath(ax - 4, ay); ch.lineTo(ax, ay + 4); ch.lineTo(ax + 4, ay); g.setColour(cText.withMultipliedAlpha(al)); g.strokePath(ch, juce::PathStrokeType(1.8f));
            break;
        }
        case 'g': case 'G': case 'N': case 'L': case 'X': case 'V':
        {
            int cur = 0; if (type == 'g' && b.valid()) cur = (int) std::lround(b.get()); else if (type == 'G') cur = ed.oscSel[c->grp - 1]; else if (type == 'N') cur = ed.envSel - 1; else if (type == 'L') cur = ed.proc.seq.len / 4 - 1; else if (type == 'X') cur = ed.padSel; else if (type == 'V') cur = ed.matrixList ? 1 : 0;
            g.saveState(); juce::Path clip; clip.addRoundedRectangle(r, 5.f); g.reduceClipRegion(clip);
            for (int i = c->a; i < c->b; ++i) { const auto& ce = kCells[i]; const auto cr = rc(ce.x - (float) getX(), ce.y - (float) getY(), ce.w, ce.h); const bool on = i - c->a == cur; g.setColour((on ? cSelBg : cBtn).withMultipliedAlpha(al)); g.fillRect(cr); paintText(g, juce::String::fromUTF8(ce.s), cr, (on ? cMist : cDim).withMultipliedAlpha(al), font(11, 600, false, .2f)); }
            g.restoreState(); g.setColour(cLine.withMultipliedAlpha(al)); g.drawRoundedRectangle(r.reduced(.5f), 5.f, 1.f);
            break;
        }
        case 't': { const bool on = b.valid() && b.get() >= .5; paintBox(g, r, on ? cSelBg : cBtn, on ? cLilac : cLine); paintText(g, c ? juce::String::fromUTF8(c->label) : b.label, r, on ? cMist : cText, font(on ? 11.f : 12.f)); break; }
        case 'l': { const bool on = b.valid() && b.get() >= .5; juce::ColourGradient gr(on ? juce::Colour(0xffb8ffc9) : juce::Colour(0xffffb8b8), r.getX() + r.getWidth() * .35f, r.getY() + r.getHeight() * .35f, on ? juce::Colour(0xff2fe07a) : juce::Colour(0xffd92c2c), r.getRight(), r.getBottom(), true);
            if (on) { g.setColour(juce::Colour(0x553be07a)); g.fillEllipse(r.expanded(3)); } g.setGradientFill(gr); g.fillEllipse(r); break; }
        case 'a':
        {
            const int id = c->a; juce::String t = juce::String::fromUTF8(c->label); bool lit = t == "Save"; float a2 = 1.f; auto& P = ed.proc;
            if (id == 27) { lit = P.demoOn.load(); t = lit ? "Stop demo" : "Play demo"; } else if (id == 28) lit = P.muted[juce::jlimit(0, 6, c->b)].load(); else if (id == 29) lit = P.solo[juce::jlimit(0, 3, c->b)].load();
            else if (id == 21) a2 = P.histPos > 0 ? 1.f : .35f; else if (id == 22) a2 = P.histPos + 1 < (int) P.hist.size() ? 1.f : .35f;
            paintBox(g, r, lit ? (id == 28 ? cPink.withAlpha(.35f) : id == 29 ? cGold.withAlpha(.3f) : cSelBg) : cBtn, lit ? (id == 28 ? cPink : id == 29 ? cGold : cLilac) : cLine);
            const float cx = r.getCentreX(), cy = r.getCentreY();
            if (id == 20) { const float q = 6.5f; juce::Path h; h.startNewSubPath(cx, cy + q * .95f); h.cubicTo(cx - q * 1.7f, cy - q * .1f, cx - q * .8f, cy - q * 1.3f, cx, cy - q * .4f); h.cubicTo(cx + q * .8f, cy - q * 1.3f, cx + q * 1.7f, cy - q * .1f, cx, cy + q * .95f); h.closeSubPath(); if (P.isFav(P.patchName)) { g.setColour(cPink); g.fillPath(h); } else { g.setColour(cText); g.strokePath(h, juce::PathStrokeType(1.4f)); } }
            else if (id == 21 || id == 22) { const float m = id == 21 ? 1.f : -1.f; juce::Path p; p.startNewSubPath(cx + m * 6, cy + 5); p.quadraticTo(cx + m * 6, cy - 3, cx - m * 3, cy - 3); g.setColour(cText.withAlpha(a2)); g.strokePath(p, juce::PathStrokeType(1.7f)); juce::Path hd; hd.addTriangle(cx - m * 7.5f, cy - 3, cx - m * 3, cy - 7, cx - m * 3, cy + 1); g.fillPath(hd); }
            else paintText(g, t, r, lit ? cMist : cText, font(r.getHeight() < 19 ? 11.f : 12.f));
            break;
        }
        case 'b': { const bool on = ed.page == c->a; g.setColour(on ? cBtn : cPanel); g.fillRoundedRectangle(r, 6.f); g.setColour(on ? cLilac : cLine); g.drawRoundedRectangle(r.reduced(.5f), 6.f, 1.f);
            static const char* names[8] = {"SOUND", "FILTER", "MOD + MATRIX", "FX", "MIXER", "ARP", "WAVE LAB", "PRESETS"}; paintText(g, names[c->a], r, on ? cAcc : cDim, font(14, 700, false, 1.2f)); break; }
        case 'n': { paintBox(g, r, cDisp, cLine); paintText(g, ed.proc.patchName, r.reduced(6, 0), cGold, font(14, 400, false, .2f)); break; }
        case 'f':
        {
            if (!b.valid()) return; const float tx = r.getCentreX(), top = r.getY(), h = r.getHeight(); g.setColour(cDisp); g.fillRoundedRectangle(tx - 3, top, 6, h, 3); g.setColour(cLine); g.drawRoundedRectangle(tx - 3, top, 6, h, 3, 1);
            const double db = b.get(); const float y = top + (float) ((6.0 - juce::jlimit(-60.0, 6.0, db)) / 66.0) * h;
            juce::ColourGradient gr(juce::Colour(0xffe8e8ec), tx, y - 7, juce::Colour(0xff8f9098), tx, y + 7, false); g.setGradientFill(gr); g.fillRoundedRectangle(tx - 12.5f, y - 7, 25, 14, 2.5f); g.setColour(juce::Colour(0xff111111)); g.drawLine(tx - 9, y, tx + 9, y, 1.f);
            break;
        }
        case 'q':
        {
            const auto& sq = ed.proc.seq; const int i = c->b; const bool act = i < sq.len; const float a2 = act ? 1.f : .3f; g.setColour(cDisp.withMultipliedAlpha(a2)); g.fillRoundedRectangle(r, 3); g.setColour(cLine.withMultipliedAlpha(a2)); g.drawRoundedRectangle(r.reduced(.5f), 3, 1);
            if (c->a == 0) { if (sq.on[i] >= .5) { g.setColour(cAcc.withMultipliedAlpha(a2)); g.fillRoundedRectangle(r.reduced(1), 3); } }
            else if (c->a == 1) { g.setColour(juce::Colour(0xff8a2be2).withMultipliedAlpha(a2)); g.fillRoundedRectangle(r.reduced(1).withTrimmedTop((r.getHeight() - 2) * (float) (1 - sq.vel[i])), 3); paintText(g, juce::String((int) std::lround(sq.vel[i] * 127)), r.withHeight(18), cText.withMultipliedAlpha(a2), font(10, 400, true)); }
            else if (c->a == 2) { paintText(g, juce::String((int) std::lround(sq.semi[i])), r.withHeight(18), cText.withMultipliedAlpha(a2), font(10, 400, true)); const float mid = r.getCentreY() + 6, hh = (float) (sq.semi[i] / 24.0) * (r.getHeight() / 2 - 10); g.setColour(juce::Colour(0xff8a2be2).withMultipliedAlpha(a2)); if (std::abs(hh) > .5f) g.fillRect(r.getX() + 2, hh > 0 ? mid - hh : mid, r.getWidth() - 4, std::abs(hh)); }
            else { paintText(g, juce::String((int) std::lround(sq.rat[i])) + "x", r.withHeight(18), cText.withMultipliedAlpha(a2), font(10, 400, true)); g.setColour(juce::Colour(0xff8a2be2).withMultipliedAlpha(a2)); const float hh = 12.f * (float) sq.rat[i] / 1.f; g.fillRect(r.getX() + 1, r.getBottom() - 1 - std::min(hh, r.getHeight() - 20), r.getWidth() - 2, std::min(hh, r.getHeight() - 20)); }
            break;
        }
        case 'w':
        {
            juce::Path clip; clip.addRoundedRectangle(r, 8.f); g.saveState(); g.reduceClipRegion(clip); g.setColour(juce::Colour(0xff15161a)); g.fillRect(r);
            for (float y = r.getY(); y < r.getBottom(); y += 7.f) { g.setColour(juce::Colour(0xff3c3e46)); g.fillRect(r.getX(), y + 1, r.getWidth(), 2.f); g.setColour(juce::Colour(0xff0b0b0e)); g.fillRect(r.getX(), y + 5, r.getWidth(), 2.f); }
            juce::ColourGradient sh(juce::Colour(0xeb000000), 0, r.getY(), juce::Colour(0xeb000000), 0, r.getBottom(), false); sh.addColour(.14, juce::Colour(0x59000000)); sh.addColour(.46, juce::Colour(0x33ffffff)); sh.addColour(.52, juce::Colour(0x47ffffff)); sh.addColour(.84, juce::Colour(0x4d000000)); g.setGradientFill(sh); g.fillRect(r);
            const float y = c->a == 0 ? r.getCentreY() - (float) wheelV * (r.getHeight() / 2 - 6) : r.getBottom() - 6 - (float) wheelV * (r.getHeight() - 12); g.setColour(cAcc.withAlpha(.3f)); g.fillRect(r.getX(), y - 4, r.getWidth(), 8.f); g.setColour(cAcc); g.fillRect(r.getX(), y - 1.5f, r.getWidth(), 3.f);
            g.restoreState(); g.setColour(juce::Colour(0xff050506)); g.drawRoundedRectangle(r.reduced(1), 8.f, 2.f); break;
        }
        case 'h':
        {
            const juce::String src(c->key); const auto col = srcColour(src); const bool round = c->a == 1;
            const auto cc = round ? r : rc(r.getX() + 5, r.getCentreY() - 7, 14, 14); const bool used = ed.useCount(src) > 0;
            if (!round) { g.setColour(used ? col : cDisp); g.fillEllipse(cc); g.setColour(col); g.drawEllipse(cc.reduced(.8f), 1.6f); }
            g.setColour(round || used ? juce::Colour(0xff0b0b0d) : col); const float cx = cc.getCentreX(), cy = cc.getCentreY(), q = cc.getWidth() * .26f; g.fillRect(cx - q, cy - .9f, q * 2, 1.8f); g.fillRect(cx - .9f, cy - q, 1.8f, q * 2);
            if (const int n = ed.useCount(src); n > 0 && !round) { const auto br = rc(r.getRight() - 15, r.getCentreY() - 6, 12, 12); paintText(g, juce::String(n), br, cMist, font(9, 600, true)); }
            break;
        }
        case 'D': { paintBox(g, r, cBtn, cLine); paintText(g, "Assign to...", r.withTrimmedLeft(8).withTrimmedRight(18), cText, font(12), juce::Justification::centredLeft); juce::Path ch; const float ax = r.getRight() - 12, ay = r.getCentreY() - 2; ch.startNewSubPath(ax - 4, ay); ch.lineTo(ax, ay + 4); ch.lineTo(ax + 4, ay); g.setColour(cText); g.strokePath(ch, juce::PathStrokeType(1.8f)); break; }
        case 'M':
        {
            const float px = c->lfs, py = c->vfs, cw = c->cw, ch = c->ch; const juce::StringArray ids = juce::StringArray::fromTokens("e1 e2 e3 e4 e5 e6 e7 e8 e9 e10 e11 e12 e13 e14 e15 e16 l1 l2 l3 l4 m1 m2 m3 m4 m5 m6 m7 m8 vel key wheel bend at rnd", " ", "");
            float amt[15][34] = {}; int cnt[15][34] = {}; for (auto& s2 : ed.proc.slots) { const int col = ids.indexOf(s2.s), row = Ed::rowOf(s2.d); if (col < 0 || row < 0 || row >= c->a || col >= c->b) continue; amt[row][col] += (float) std::abs(s2.a) * (s2.b ? .25f : 1.f); cnt[row][col]++; }
            for (int row = 0; row < c->a; ++row) for (int col = 0; col < c->b; ++col)
            {
                const auto cr = rc(ox() + col * px, oy() + row * py, cw, ch); const bool hot = row == hotR && col == hotC;
                if (cnt[row][col] > 0) { const auto sc = srcColour(ids[col]); g.setColour(sc.withAlpha(juce::jlimit(.25f, 1.f, .25f + amt[row][col] * .75f))); g.fillRoundedRectangle(cr, 3); if (cnt[row][col] > 1) paintText(g, juce::String(cnt[row][col]), cr, juce::Colour(0xff0b0b0d), font(9, 600, true)); }
                else { g.setColour(hot ? cSelBg : cBtn); g.fillRoundedRectangle(cr, 3); }
                g.setColour(hot ? cLilac : cLine); g.drawRoundedRectangle(cr.reduced(.5f), 3, 1);
            }
            break;
        }
        case 'c': paintDisplay(g, r); break;
        default: break;
    }
}

void Ed::Widget::paintDisplay(juce::Graphics& g, juce::Rectangle<float> r)
{
    paintBox(g, r, cDisp, cLine, 4); auto& P = ed.proc; g.saveState(); g.reduceClipRegion(r.reduced(1).getSmallestIntegerContainer());
    const int kind = c->a;
    if (kind == 1) // header meter with dB scale
    {
        const float x0 = r.getX() + 4, w = r.getWidth() - 8; auto xdb = [&](double db) { return x0 + (float) juce::jlimit(0.0, 1.0, (db + 60.0) / 66.0) * w; };
        const double l = toDb(P.outL.load()), rr = toDb(P.outR.load());
        for (int ch = 0; ch < 2; ++ch) { const double db = ch ? rr : l; const float y = r.getY() + 5 + ch * 8.f; g.setColour(cGrid); g.fillRect(x0, y, w, 6.f); if (db > -60) { juce::ColourGradient gr(meterColour(-60), x0, 0, meterColour(6), x0 + w, 0, false); gr.addColour(26.0 / 66, meterColour(-34)); gr.addColour(38.0 / 66, meterColour(-22)); gr.addColour(52.0 / 66, meterColour(-8)); gr.addColour(59.0 / 66, meterColour(-1)); g.setGradientFill(gr); g.fillRect(x0, y, xdb(db) - x0, 6.f); } }
        for (int db : { -48, -36, -24, -12, -6, 0 }) { g.setColour(cDim); g.setFont(font(7, 400, true)); g.drawText(juce::String(db), juce::Rectangle<float>(xdb(db) - 12, r.getBottom() - 12, 24, 10), juce::Justification::centred, false); g.setColour(cLine); g.fillRect(xdb(db), r.getY() + 4, 1.f, 16.f); }
    }
    else if (kind == 2) // scope
    {
        const float* sc = P.engine->scope; const int sp = P.engine->sp; juce::Path p; const int n = 512; for (int i = 0; i < n; ++i) { const float v = sc[(sp - n + i + 2048) & 2047]; const float x = r.getX() + r.getWidth() * i / (n - 1.f), y = r.getCentreY() - juce::jlimit(-1.f, 1.f, v) * (r.getHeight() / 2 - 4); if (i) p.lineTo(x, y); else p.startNewSubPath(x, y); }
        g.setColour(cGrid); g.fillRect(r.getX(), r.getCentreY(), r.getWidth(), 1.f); g.setColour(cAcc); g.strokePath(p, juce::PathStrokeType(1.4f));
    }
    else if (kind == 3) // spectrum, -80 to -20 dB
    {
        static juce::dsp::FFT fft(10); static juce::dsp::WindowingFunction<float> win(1024, juce::dsp::WindowingFunction<float>::hann); float buf[2048] = {}; const float* sc = P.engine->scope; const int sp = P.engine->sp;
        for (int i = 0; i < 1024; ++i) buf[i] = sc[(sp - 1024 + i + 2048) & 2047]; win.multiplyWithWindowingTable(buf, 1024); fft.performFrequencyOnlyForwardTransform(buf);
        const double sr = P.getSampleRate() > 0 ? P.getSampleRate() : 44100.0; auto xf = [&](double f) { return r.getX() + 22 + (float) (std::log(f / 30.0) / std::log(20000.0 / 30.0)) * (r.getWidth() - 26); }; auto yd = [&](double db) { return r.getY() + 4 + (float) juce::jlimit(0.0, 1.0, (-20.0 - db) / 60.0) * (r.getHeight() - 16); };
        g.setFont(font(7, 400, true)); for (int db : { -20, -40, -60, -80 }) { g.setColour(cGrid); g.fillRect(r.getX() + 20, yd(db), r.getWidth() - 22, 1.f); g.setColour(cDim); g.drawText(juce::String(db), juce::Rectangle<float>(r.getX() + 1, yd(db) - 5, 18, 10), juce::Justification::centredRight, false); }
        for (auto f : { 100.0, 1000.0, 10000.0 }) { g.setColour(cGrid); g.fillRect(xf(f), r.getY() + 3, 1.f, r.getHeight() - 14); g.setColour(cDim); g.drawText(f >= 1000 ? juce::String((int) (f / 1000)) + "k" : juce::String((int) f), juce::Rectangle<float>(xf(f) - 12, r.getBottom() - 10, 24, 9), juce::Justification::centred, false); }
        juce::Path p; bool st = false; for (int k = 1; k < 512; ++k) { const double f = k * sr / 1024.0; if (f < 30 || f > 20000) continue; const double db = toDb(buf[k] / 256.0); const float x = xf(f), y = yd(db); if (st) p.lineTo(x, y); else { p.startNewSubPath(x, y); st = true; } }
        g.setColour(cPurple); g.strokePath(p, juce::PathStrokeType(1.2f));
    }
    else if (kind == 4) // wavetable: every frame stacked towards the back, the playing frame lit (same geometry as the mockup)
    {
        const int o = ed.oscOf(c->grp); const auto& I = idx(); const Table* t = P.tablePtr(o); if (t == nullptr) t = P.tables.get(juce::jlimit(0, kNumTables - 1, P.tableOf(o)), P.paramValue(I.osc[o].sw), P.paramValue(I.osc[o].sk));
        const float W = r.getWidth(), H = r.getHeight(), A = H * .2f, base = H - 6 - A - 3, rise = H - 12 - 2 * A - 8, w = W * .78f, sx = W * .18f; const int nf = kTableFrames;
        const float fp = P.paramValue(I.osc[o].pos) * (nf - 1); const int f0 = juce::jlimit(0, nf - 1, (int) fp), f1 = juce::jmin(nf - 1, f0 + 1); const float fx = fp - f0;
        const float lv = P.voicesOn.load() > 0 ? juce::jlimit(0.f, 1.f, P.outL.load() * 2.f) : 0.f;
        if (t != nullptr)
        {
            for (int f = nf - 1; f >= 0; --f)
            {
                const float d = f - fp, near = std::exp(-d * d / 5), oxx = r.getX() + 8 + ((float) f / nf) * sx, oyy = r.getY() + base - ((float) f / nf) * rise; const float* fr = t->frame(0, f);
                juce::Path p; for (int i = 0; i <= 128; ++i) { const float x = oxx + i / 128.f * w, y = oyy - fr[(i * 2047) / 128] * A; if (i) p.lineTo(x, y); else p.startNewSubPath(x, y); }
                g.setColour(cLilac.withAlpha(juce::jmin(1.f, .2f + .35f * f / nf + .55f * near * (.5f + .5f * lv)))); g.strokePath(p, juce::PathStrokeType(1.f));
            }
            const float oxx = r.getX() + 8 + (fp / nf) * sx, oyy = r.getY() + base - (fp / nf) * rise; const float* a = t->frame(0, f0); const float* b2 = t->frame(0, f1);
            juce::Path p; for (int i = 0; i <= 128; ++i) { const int q = (i * 2047) / 128; const float x = oxx + i / 128.f * w, y = oyy - (a[q] * (1 - fx) + b2[q] * fx) * A; if (i) p.lineTo(x, y); else p.startNewSubPath(x, y); }
            g.setColour(cAcc.withAlpha(.16f + .2f * lv)); g.strokePath(p, juce::PathStrokeType(6.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setColour(cAcc); g.strokePath(p, juce::PathStrokeType(1.8f));
        }
        g.setFont(font(9, 400, true)); g.setColour(cDim); g.drawText(P.tableName(o), r.withTrimmedLeft(5).withHeight(14), juce::Justification::centredLeft, false); g.drawText("frame " + juce::String(fp + 1, 1) + "/" + juce::String(nf), r.withTrimmedRight(6).withHeight(14), juce::Justification::centredRight, false);
    }
    else if (kind == 5 && ed.envMode() == 1) { se.key = drawKey(); se.paint(g, r, false); } // a drawn shape: edit it right here
    else if (kind == 5 && ed.envMode() >= 2) // LFO or random source: what one stretch of it looks like
    {
        static const int RS[9] = {5, 6, 8, 9, 10, 11, 12, 13, 14}; const juce::String e = "e" + juce::String(ed.envSel) + "."; const bool rnd = ed.envMode() == 3; const int sh = rnd ? RS[juce::jlimit(0, 8, (int) pvk(e + "rsh"))] : (int) pvk(e + "lsh"); const double ph0 = pvk(e + "lph");
        const auto& cu = P.custom[juce::jlimit(0, 19, 3 + ed.envSel)]; double rv[65]; { juce::int64 sd = 4711 + sh * 131; for (auto& v : rv) { sd = (sd * 16807) % 2147483647; v = (double) sd / 2147483647.0 * 2 - 1; } }
        auto val = [&](double x) -> double { const double p = std::fmod(x * 2 + ph0, 1.0); switch (sh) {
            case 0: return std::sin(kTau * p); case 1: return 1 - 4 * std::abs(p - .5); case 2: return 2 * p - 1; case 3: return 1 - 2 * p; case 4: return p < .5 ? 1.0 : -1.0;
            case 5: return rv[(int) (x * 8)]; case 6: { const double q = x * 8; const int i = (int) q; const double t = (1 - std::cos((q - i) * kPi)) / 2; return rv[i] * (1 - t) + rv[i + 1] * t; }
            case 7: return cu.empty() ? 0.0 : (double) cu[(size_t) juce::jmin((int) cu.size() - 1, (int) (p * cu.size()))];
            case 8: return rv[(int) (x * 8) % 4]; case 9: return rv[(int) (x * 16) % 8]; case 10: { const double q = x * 8; const int i = (int) q; return rv[i] + (rv[i + 1] - rv[i]) * (q - i); }
            case 11: { double a = 0; const int n = (int) (x * 32); for (int i = 0; i <= n; ++i) a = juce::jlimit(-1.0, 1.0, a + rv[i] * .35); return a; } case 12: return rv[(int) (x * 64)]; case 13: return rv[(int) (x * 8)] > 0 ? 1.0 : -1.0;
            default: { const double q = x * 8; const int i = (int) q; return rv[i] * (2 * (q - i) - 1); } } };
        g.setColour(cGrid); g.fillRect(r.getX(), r.getCentreY(), r.getWidth(), 1.f); for (int i = 1; i < 4; ++i) g.fillRect(r.getX() + r.getWidth() * i / 4, r.getY(), 1.f, r.getHeight());
        juce::Path p; const int n = juce::jmax(2, (int) r.getWidth() - 4); for (int i = 0; i < n; ++i) { const double x = (double) i / n; const float X = r.getX() + 2 + i, Y = r.getCentreY() - (float) juce::jlimit(-1.0, 1.0, val(std::min(x, .9999))) * (r.getHeight() / 2 - 5); if (i) p.lineTo(X, Y); else p.startNewSubPath(X, Y); }
        g.setColour((rnd ? cPink : juce::Colour(0xff6CC9F5)).withAlpha(.9f)); g.strokePath(p, juce::PathStrokeType(1.8f));
        if (!rnd && sh == 7) paintText(g, "Custom shape: click to edit", r.reduced(6, 2).withHeight(12), cDim, font(9, 400, true), juce::Justification::centredRight);
    }
    else if (kind == 5 || kind == 10) // envelope shape, traced with the real envelope code (kind 10: the envelope a filter follows)
    {
        int en = ed.envSel; if (kind == 10) en = (int) pvk("f" + juce::String(c->b) + ".es");
        g.setColour(cGrid); for (int i = 1; i < 4; ++i) g.fillRect(r.getX(), r.getY() + r.getHeight() * i / 4, r.getWidth(), 1.f);
        if (en >= 1)
        {
            const juce::String e = "e" + juce::String(en) + "."; const double a = pvk(e + "a"), hd = pvk(e + "h"), d = pvk(e + "d"), sv = pvk(e + "s"), rl = pvk(e + "r"), ca = pvk(e + "ca"), cv = pvk(e + "c");
            const double ea = std::min(a, 4000.0), ed2 = std::min(d, 4000.0), er = std::min(rl, 4000.0), eh = std::min(hd, 2000.0), sus = std::max(120.0, (ea + eh + ed2) * .35), T = ea + eh + ed2 + sus + er;
            Env env; env.on(); bool off = false; const int w = juce::jmax(2, (int) r.getWidth()); const float H = r.getHeight(); juce::Path p;
            for (int i = 0; i < w; ++i) { const double tt = i / (w - 1.0) * T; if (!off && tt >= ea + eh + ed2 + sus) { env.off(); off = true; } const float v = (float) env.tick(T / w / 1000, a, hd, d, sv, rl, ca, cv), x = r.getX() + i, y = r.getY() + H - 4 - v * (H - 8); if (i) p.lineTo(x, y); else p.startNewSubPath(x, y); }
            juce::Path fill = p; fill.lineTo(r.getRight(), r.getBottom()); fill.lineTo(r.getX(), r.getBottom()); fill.closeSubPath(); g.setColour(cGold.withAlpha(.12f)); g.fillPath(fill); g.setColour(cGold); g.strokePath(p, juce::PathStrokeType(2.f));
        }
        else paintText(g, "No envelope", r, cDim, font(10));
    }
    else if (kind == 6 || kind == 8) // filter curve measured from the real filter code, with dB and Hz scales (kind 8: both filters together)
    {
        const float W = r.getWidth(), H = r.getHeight(); auto fmtHz = [](double f) { return f >= 10000 ? juce::String((int) (f / 1000)) + "k" : f >= 1000 ? juce::String(f / 1000, 1) + "k" : juce::String((int) f); };
        g.setFont(font(9, 400, true));
        for (int db : { -48, -36, -24, -12, 0, 12, 24 }) { const float y = r.getY() + H - (db + 60) / 96.f * H; g.setColour(cGrid); g.fillRect(r.getX() + 24, y, W - 24, 1.f); g.setColour(cDim); g.drawText(juce::String(db), juce::Rectangle<float>(r.getX() + 2, y - 5, 22, 10), juce::Justification::centredLeft, false); }
        for (double f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 }) { const float x = r.getX() + 24 + (float) (std::log(f / 20) / std::log(1000.0)) * (W - 24); g.setColour(cGrid); g.fillRect(x, r.getY(), 1.f, H - 10); g.setColour(cDim); g.drawText(fmtHz(f), juce::Rectangle<float>(x - 14, r.getBottom() - 10, 28, 10), juce::Justification::centred, false); }
        const int n = juce::jmax(2, (int) W - 24); juce::Path p; juce::String label; juce::Colour col = cAcc;
        if (kind == 6)
        {
            const juce::String k = "f" + juce::String(c->b) + "."; const int ty = (int) pvk(k + "type"); const double cut = pvk(k + "cut"); const auto& rs = ed.filterResp(ty, cut, pvk(k + "res"), pvk(k + "sh"), n);
            for (int i = 0; i < n; ++i) { const float y = r.getY() + juce::jlimit(0.f, H, H - (rs[(size_t) i] + 60) / 96.f * H), x = r.getX() + 24 + i; if (i) p.lineTo(x, y); else p.startNewSubPath(x, y); }
            const float cx = r.getX() + 24 + (float) (std::log(cut / 20) / std::log(1000.0)) * (W - 24); g.setColour(cPink); for (float y = r.getY(); y < r.getBottom() - 10; y += 6) g.fillRect(cx, y, 1.f, 3.f);
            label = juce::String(kFilterNames[juce::jlimit(0, kNumFilterTypes - 1, ty)]) + "  " + fmtHz(cut) + "Hz";
        }
        else
        {
            const int t1 = (int) pvk("f1.type"), t2 = (int) pvk("f2.type"); const bool ser = pvk("frt") == 0; const auto r1 = ed.filterResp(t1, pvk("f1.cut"), pvk("f1.res"), pvk("f1.sh"), n); const auto& r2 = ed.filterResp(t2, pvk("f2.cut"), pvk("f2.res"), pvk("f2.sh"), n);
            for (int i = 0; i < n; ++i) { const double a = std::pow(10.0, r1[(size_t) i] / 20), b2 = std::pow(10.0, r2[(size_t) i] / 20), m = (t1 == 0 && t2 == 0) ? 1 : ser ? a * b2 : (t2 == 0 ? a : t1 == 0 ? b2 : (a + b2) * .5);
                const float y = r.getY() + juce::jlimit(0.f, H, H - (float) (20 * std::log10(m + 1e-6) + 60) / 96.f * H), x = r.getX() + 24 + i; if (i) p.lineTo(x, y); else p.startNewSubPath(x, y); }
            col = cGold; label = juce::String("Combined, ") + (ser ? "serial" : "parallel");
        }
        g.setColour(col); g.strokePath(p, juce::PathStrokeType(2.f)); g.setColour(cGold); g.setFont(font(9, 400, true)); g.drawText(label, juce::Rectangle<float>(r.getX() + 30, r.getY() + 3, 220, 11), juce::Justification::centredLeft, false);
    }
    else if (kind == 9) // cutoff and resonance pad
    {
        const float W = r.getWidth(), H = r.getHeight(); g.setFont(font(9, 400, true));
        for (double f : { 100.0, 1000.0, 10000.0 }) { const float x = r.getX() + (float) (std::log(f / 20) / std::log(1000.0)) * W; g.setColour(cGrid); g.fillRect(x, r.getY(), 1.f, H); g.setColour(cDim); g.drawText(f >= 10000 ? "10k" : f >= 1000 ? "1.0k" : "100", juce::Rectangle<float>(x + 3, r.getBottom() - 12, 30, 10), juce::Justification::centredLeft, false); }
        for (float q : { .25f, .5f, .75f }) { g.setColour(cGrid); g.fillRect(r.getX(), r.getBottom() - q * H, W, 1.f); }
        g.setColour(cDim); g.drawText("Resonance", juce::Rectangle<float>(r.getX() + 4, r.getY() + 2, 80, 10), juce::Justification::centredLeft, false); g.drawText("Cutoff", juce::Rectangle<float>(r.getRight() - 40, r.getBottom() - 24, 38, 10), juce::Justification::centredLeft, false);
        for (int f = 1; f <= 2; ++f) { const juce::String k = "f" + juce::String(f) + "."; const bool on = (int) pvk(k + "type") != 0; const float x = r.getX() + (float) (std::log(pvk(k + "cut") / 20) / std::log(1000.0)) * W, y = r.getBottom() - (float) pvk(k + "res") * H, rad = on ? 7.f : 5.f;
            g.setColour((f == 1 ? cGold : juce::Colour(0xff6CC9F5)).withAlpha(on ? 1.f : .35f)); g.fillEllipse(x - rad, y - rad, rad * 2, rad * 2); paintText(g, juce::String(f), rc(x - rad, y - rad, rad * 2, rad * 2), juce::Colour(0xff111111), font(9, 600, true)); }
    }
    else if (kind == 7) // mixer meter with dB scale positions matching the fader
    {
        const auto& m = P.engine->meter[juce::jlimit(0, 7, c->b)]; const double db[2] = { toDb(m.l), toDb(m.r) };
        for (int ch = 0; ch < 2; ++ch) { const float x = r.getX() + 4 + ch * (r.getWidth() / 2 - 1), w = r.getWidth() / 2 - 7, top = r.getY() + 4, h = r.getHeight() - 8; const float lv = (float) juce::jlimit(0.0, 1.0, (db[ch] + 60.0) / 66.0); if (lv > 0) { juce::ColourGradient gr(meterColour(-60), 0, top + h, meterColour(6), 0, top, false); gr.addColour(26.0 / 66, meterColour(-34)); gr.addColour(38.0 / 66, meterColour(-22)); gr.addColour(52.0 / 66, meterColour(-8)); gr.addColour(59.0 / 66, meterColour(-1)); g.setGradientFill(gr); g.fillRect(x, top + h * (1 - lv), w, h * lv); } }
    }
    g.restoreState();
}

double Ed::Widget::dispSig() const
{
    auto& P = ed.proc; double sg = c->a * 1000.0 + ed.envSel * 7 + ed.oscSel[0] + ed.oscSel[1] * 2 + ed.oscSel[2] * 4;
    if (c->a == 4) { const int o = ed.oscOf(c->grp); const auto& I = idx(); sg += P.tableOf(o) * 13 + P.userTabVer[o] * 7.5 + P.paramValue(I.osc[o].pos) * 311 + P.paramValue(I.osc[o].sw) * 17 + P.paramValue(I.osc[o].sk) * 19 + P.paramValue(I.osc[o].on) + (P.voicesOn.load() > 0 ? std::round(P.outL.load() * 40) : 0); }
    else if (c->a == 5 || c->a == 10) { const int en = c->a == 5 ? ed.envSel : (int) pvk("f" + juce::String(c->b) + ".es"); sg += en * 3; if (c->a == 5) { const juce::String e = "e" + juce::String(en) + "."; sg += ed.envMode() * 31 + ed.shapeVer * 17 + pvk(e + "lsh") * 5 + pvk(e + "rsh") * 3 + pvk(e + "lph"); } if (en >= 1) { const juce::String e = "e" + juce::String(en) + "."; for (auto k : { "a", "h", "d", "s", "r", "ca", "c" }) sg = sg * 1.0001 + pvk(e + k); } }
    else { for (auto k : { "f1.type", "f1.cut", "f1.res", "f1.sh", "f2.type", "f2.cut", "f2.res", "f2.sh", "frt" }) sg = sg * 1.0001 + pvk(k); sg += ed.padSel; }
    return sg;
}
void Ed::Widget::padDrag(const juce::MouseEvent& e)
{
    const auto r = area(); const double x = juce::jlimit(0.0, 1.0, (double) ((e.position.x - r.getX()) / r.getWidth())), y = juce::jlimit(0.0, 1.0, 1.0 - (double) ((e.position.y - r.getY()) / r.getHeight()));
    if (c->a == 9) { for (int f = 1; f <= 2; ++f) if (ed.padSel == 2 || ed.padSel == f - 1) { setK("f" + juce::String(f) + ".cut", 20 * std::pow(1000.0, x)); setK("f" + juce::String(f) + ".res", y); } }
    else if (c->a == 6) setK("f" + juce::String(c->b) + ".cut", 20 * std::pow(1000.0, juce::jlimit(0.0, 1.0, (double) ((e.position.x - r.getX() - 24) / (r.getWidth() - 24)))));
}
void Ed::Widget::gridClick()
{
    if (hotR < 0 || hotC < 0 || hotR >= c->a || hotC >= c->b) return; const int row = hotR, col = hotC; const juce::String src = srcId(col);
    juce::PopupMenu m; m.addSectionHeader(juce::String(srcName(col)) + " to ..."); int k = 0; for (auto& s2 : ed.proc.slots) { if (s2.s == src && Ed::rowOf(s2.d) == row) m.addItem(1000 + k, "Remove: " + ed.destName(s2.d) + " (" + juce::String((int) std::lround(s2.a * 100)) + "%)"); ++k; }
    auto fxIds = std::make_shared<juce::StringArray>(); m.addSubMenu("Add route to", ed.destMenu(*fxIds, row));
    juce::Component::SafePointer<Widget> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(rc(ox() + col * c->lfs, oy() + row * c->vfs, c->cw, c->ch).toNearestInt())), [self, src, fxIds](int r2) { if (self == nullptr || r2 <= 0) return; auto& sl = self->ed.proc.slots;
        if (r2 >= 50000) self->ed.addRoute(src, (*fxIds)[r2 - 50000]); else if (r2 >= 10000) self->ed.addRoute(src, kParams[r2 - 10000].key); else if (r2 >= 1000 && r2 - 1000 < (int) sl.size()) { sl.erase(sl.begin() + (r2 - 1000)); self->ed.proc.commitSlots(); } self->repaint(); });
}
void Ed::Widget::mouseDown(const juce::MouseEvent& e)
{
    switch (type)
    {
        case 'k': case 'f':
            if (!b.valid()) return;
            if (e.mods.isPopupMenu() && c != nullptr && type == 'k' && !b.key.startsWith("fx:"))
            {
                juce::PopupMenu m, src; for (int i = 0; i < kNumSrc; ++i) src.addItem(100 + i, srcName(i)); m.addItem(1, "Reset to default"); m.addSubMenu("Modulate with", src);
                int k = 0; for (auto& s : ed.proc.slots) { if (s.d == b.key) m.addItem(1000 + k, "Remove " + juce::String(srcName(juce::jmax(0, juce::StringArray(juce::StringArray::fromTokens("e1 e2 e3 e4 e5 e6 e7 e8 e9 e10 e11 e12 e13 e14 e15 e16 l1 l2 l3 l4 m1 m2 m3 m4 m5 m6 m7 m8 vel key wheel bend at rnd", " ", "")).indexOf(s.s))))); ++k; }
                juce::Component::SafePointer<Widget> self(this);
                m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [self](int r) { if (self == nullptr || r <= 0) return; auto& w = *self; if (r == 1) { w.b.begin(); w.b.set(w.b.def); w.b.end(); } else if (r >= 1000) { const int ix = r - 1000; if (ix < (int) w.ed.proc.slots.size()) { w.ed.proc.slots.erase(w.ed.proc.slots.begin() + ix); w.ed.proc.commitSlots(); } } else if (r >= 100) { SlotDesc s; s.s = srcId(r - 100); s.d = w.b.key; s.a = .5; w.ed.proc.slots.push_back(s); w.ed.proc.commitSlots(); } w.repaint(); });
                return;
            }
            b.begin(); dragging = true; startN = type == 'f' ? 0 : b.toN(b.get()); if (type == 'f') mouseDrag(e); break;
        case 's': if (b.valid()) { juce::Component::SafePointer<Widget> self(this); menuFor(b.items, (int) std::lround(b.get()), [self](int i) { if (self == nullptr) return; self->b.begin(); self->b.set(i); self->b.end(); const auto k = self->b.key;
                if (i == 7 && k.endsWith(".lsh")) self->ed.showShapeEditor("l" + juce::String(3 + k.substring(1).getIntValue())); else if (i == 7 && k.startsWithChar('l') && k.endsWith(".shape")) self->ed.showShapeEditor("l" + juce::String(k.substring(1).getIntValue() - 1)); }); } break;
        case 'd': { juce::Component::SafePointer<Widget> self(this); juce::StringArray n; for (auto& d : ed.proc.demos) n.add(d.name); menuFor(n, ed.proc.demoSel.load(), [self](int i) { if (self != nullptr) { self->ed.proc.demoSel.store(i); self->repaint(); } }); break; }
        case 'T': { juce::Component::SafePointer<Widget> self(this); juce::StringArray n; for (int i = 0; i < kNumTables; ++i) n.add(kTableNames[i]); menuFor(n, ed.proc.userTab[ed.oscOf(c->grp)].empty() ? tabIdx() : -1, [self](int i) { if (self == nullptr) return; self->ed.proc.clearUserTable(self->ed.oscOf(self->c->grp)); if (auto* p = self->ed.proc.apvts.getParameter(juce::String("abcdef").substring(self->ed.oscOf(self->c->grp), self->ed.oscOf(self->c->grp) + 1) + "_tab")) p->setValueNotifyingHost(p->convertTo0to1((float) i)); }); break; }
        case 'h': ed.dragMove(c->key, e.getEventRelativeTo(getParentComponent()).position); break;
        case 'M': gridClick(); break;
        case 'D': { auto fxIds = std::make_shared<juce::StringArray>(); auto m = ed.destMenu(*fxIds); juce::Component::SafePointer<Widget> self(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [self, fxIds](int r2) { if (self == nullptr || r2 <= 0) return; const juce::String src = "e" + juce::String(self->ed.envSel); if (r2 >= 50000) self->ed.addRoute(src, (*fxIds)[r2 - 50000]); else if (r2 >= 10000) self->ed.addRoute(src, kParams[r2 - 10000].key); }); break; }
        case 'c': if (c->a == 9 || c->a == 6) padDrag(e); else if (drawMode()) { se.key = drawKey(); se.down(e, area(), this); repaint(); } else if (c->a == 5 && ed.envMode() == 2 && (int) pvk("e" + juce::String(ed.envSel) + ".lsh") == 7) ed.showShapeEditor("l" + juce::String(3 + ed.envSel)); break;
        case 'g': case 'G': case 'N': case 'L': case 'X': case 'V':
            for (int i = c->a; i < c->b; ++i) if (rc(kCells[i].x - (float) getX(), kCells[i].y - (float) getY(), kCells[i].w, kCells[i].h).contains(e.position))
            { const int k = i - c->a; if (type == 'g' && b.valid()) { b.begin(); b.set(k); b.end(); } else if (type == 'G') { ed.oscSel[c->grp - 1] = k; ed.rebindAll(); } else if (type == 'N') { ed.envSel = k + 1; ed.rebindAll(); } else if (type == 'L') { ed.proc.seq.len = (k + 1) * 4; ed.proc.commitShapes(); } else if (type == 'X') { ed.padSel = k; repaint(); } else if (type == 'V') { ed.matrixList = k == 1; ed.setPage(ed.page); } }
            break;
        case 't': case 'l': if (b.valid()) { b.begin(); b.set(b.get() >= .5 ? 0 : 1); b.end(); } break;
        case 'a': if (c->a == 23) ed.historyMenu(this); else if (c->a == 26) ed.settingsMenu(this); else if (c->a == 30) ed.shapesMenu(this, drawKeyOf());
            else if (c->a == 28) { auto& m = ed.proc.muted[juce::jlimit(0, 6, c->b)]; m.store(!m.load()); repaint(); } else if (c->a == 29) { auto& m = ed.proc.solo[juce::jlimit(0, 3, c->b)]; m.store(!m.load()); repaint(); } else ed.action(c->a, c->grp); break;
        case 'b': ed.setPage(c->a); break;
        case 'n': ed.showPresetMenu(this); break;
        case 'q': { auto& sq = ed.proc.seq; const int i = c->b; if (c->a == 0) sq.on[i] = sq.on[i] >= .5 ? 0 : 1; else if (c->a == 3) sq.rat[i] = sq.rat[i] >= 4 ? 1 : sq.rat[i] + 1; else mouseDrag(e); ed.proc.commitShapes(); repaint(); break; }
        case 'w': mouseDrag(e); break;
        default: break;
    }
}
void Ed::Widget::mouseDrag(const juce::MouseEvent& e)
{
    const auto r = area();
    if (type == 'h') { ed.dragMove(c->key, e.getEventRelativeTo(getParentComponent()).position); return; }
    if (type == 'c') { if (c->a == 9 || c->a == 6) padDrag(e); else if (drawMode()) { se.key = drawKey(); se.dragTo(e, area()); repaint(); } return; }
    if (type == 'k' && dragging) b.set(b.fromN(startN - e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 900.0 : 170.0)));
    else if (type == 'f' && dragging) b.set(6.0 - juce::jlimit(0.0, 1.0, (double) ((e.position.y - r.getY()) / r.getHeight())) * 66.0);
    else if (type == 'q' && (c->a == 1 || c->a == 2)) { auto& sq = ed.proc.seq; const double q = juce::jlimit(0.0, 1.0, 1.0 - (double) ((e.position.y - r.getY()) / r.getHeight())); if (c->a == 1) sq.vel[c->b] = q; else sq.semi[c->b] = std::round((q * 2 - 1) * 24); ed.proc.commitShapes(); repaint(); }
    else if (type == 'w') { const double q = juce::jlimit(0.0, 1.0, 1.0 - (double) ((e.position.y - r.getY()) / r.getHeight())); if (c->a == 0) { wheelV = q * 2 - 1; ed.proc.midiFromUi(juce::MidiMessage::pitchWheel(1, juce::jlimit(0, 16383, 8192 + (int) (wheelV * 8191)))); } else { wheelV = q; ed.proc.midiFromUi(juce::MidiMessage::controllerEvent(1, 1, (int) (q * 127))); } repaint(); }
}

// ================================================================= keyboard
struct Ed::Keyboard : public juce::Component
{
    Ed& ed; int down = -1; juce::Rectangle<float> bounds;
    explicit Keyboard(Ed& e) : ed(e) { for (int i = 0; i < kNumKeys; ++i) { const auto r = rc(kKeys[i].x, kKeys[i].y, kKeys[i].w, kKeys[i].h); bounds = i ? bounds.getUnion(r) : r; } setBounds(bounds.getSmallestIntegerContainer()); }
    int keyAt(juce::Point<float> p) const { const auto q = p + getPosition().toFloat(); for (int pass = 1; pass >= 0; --pass) for (int i = 0; i < kNumKeys; ++i) if (kKeys[i].black == pass && rc(kKeys[i].x, kKeys[i].y, kKeys[i].w, kKeys[i].h).contains(q)) return i; return -1; }
    void paint(juce::Graphics& g) override
    {
        for (int pass = 0; pass < 2; ++pass) for (int i = 0; i < kNumKeys; ++i) if (kKeys[i].black == pass)
        {
            const auto r = rc(kKeys[i].x - (float) getX(), kKeys[i].y - (float) getY(), kKeys[i].w, kKeys[i].h); const bool on = i == down;
            if (pass == 0) { juce::ColourGradient gr(juce::Colour(0xfff4f4f4), 0, r.getY(), juce::Colour(0xffcfcfcf), 0, r.getBottom(), false); if (on) g.setColour(cAcc); else g.setGradientFill(gr); g.fillRoundedRectangle(r.reduced(.5f, 0), 2); g.setColour(juce::Colour(0xff222222)); g.drawRoundedRectangle(r.reduced(.5f, 0), 2, 1);
                if (kKeys[i].note % 12 == 0) { g.setColour(juce::Colour(0xff333333)); g.setFont(font(9)); g.drawText("C" + juce::String(kKeys[i].note / 12 - 1), r.withTrimmedTop(r.getHeight() - 14).translated(3, 0), juce::Justification::centredLeft, false); } }
            else { juce::ColourGradient gr(juce::Colour(0xff333333), 0, r.getY(), juce::Colour(0xff000000), 0, r.getBottom(), false); if (on) g.setColour(cAcc.darker(.3f)); else g.setGradientFill(gr); g.fillRoundedRectangle(r, 2); }
        }
    }
    void press(int k, float vel) { if (k == down) return; if (down >= 0) ed.proc.noteFromUi(kKeys[down].note, 0, false); down = k; if (k >= 0) ed.proc.noteFromUi(kKeys[k].note, vel, true); repaint(); }
    void mouseDown(const juce::MouseEvent& e) override { const int k = keyAt(e.position); press(k, k >= 0 ? juce::jlimit(.2f, 1.f, (e.position.y + (float) getY() - kKeys[k].y) / kKeys[k].h * .8f + .3f) : .8f); }
    void mouseDrag(const juce::MouseEvent& e) override { press(keyAt(e.position), .8f); }
    void mouseUp(const juce::MouseEvent&) override { press(-1, 0); }
};

// ================================================================= FX page: chains per track, each effect as often as you like
#include "EditorFx.inc"

// ================================================================= modulation matrix as a list (the grid view of the mockup is not ported yet)
struct Ed::MatrixPage : public juce::Component
{
    Ed& ed; int first = 0; int dragRow = -1; static constexpr int kRows = 12;
    explicit MatrixPage(Ed& e) : ed(e) { setBounds(331, 268, 937, 470); }
    float PW() const { return (float) getWidth(); }
    juce::Rectangle<float> row(int i) const { return rc(14, 44 + i * 33.f, PW() - 28, 28); }
    juce::Rectangle<float> segRect() const { return rc(710, 7, 76, 20); }
    juce::String destName(const juce::String& d) const { return ed.destName(d); }
    void paint(juce::Graphics& g) override
    {
        paintBox(g, getLocalBounds().toFloat(), cPanel, cLine, 7); paintText(g, "MODULATION MATRIX", rc(14, 10, 240, 18), cMist, font(13, 700, false, 1.f), juce::Justification::centredLeft);
        auto& sl = ed.proc.slots; paintText(g, juce::String((int) sl.size()) + " / 64 routes. Right click any knob to modulate it, or add a route here.", rc(200, 10, 500, 18), cDim, font(11), juce::Justification::centredLeft);
        { const auto sr = segRect(); paintBox(g, sr, cBtn, cLine); paintText(g, "Grid", sr.withWidth(38), cDim, font(11, 600)); g.setColour(cSelBg); g.fillRect(sr.withTrimmedLeft(38).reduced(1)); paintText(g, "List", sr.withTrimmedLeft(38), cMist, font(11, 600)); }
        paintBox(g, rc(PW() - 146, 8, 70, 20), cSelBg, cLilac); paintText(g, "+ Add route", rc(PW() - 146, 8, 70, 20), cMist, font(11)); paintBox(g, rc(PW() - 72, 8, 60, 20), cBtn, cLine); paintText(g, "Clear all", rc(PW() - 72, 8, 60, 20), cText, font(11));
        for (int i = 0; i < kRows; ++i) { const int k = first + i; if (k >= (int) sl.size()) break; const auto r = row(i); const auto& s = sl[(size_t) k]; paintBox(g, r, cBtn, cLine);
            const int si = juce::StringArray::fromTokens("e1 e2 e3 e4 e5 e6 e7 e8 e9 e10 e11 e12 e13 e14 e15 e16 l1 l2 l3 l4 m1 m2 m3 m4 m5 m6 m7 m8 vel key wheel bend at rnd", " ", "").indexOf(s.s);
            g.setColour(srcColour(s.s)); g.fillEllipse(r.getX() + 8, r.getCentreY() - 5, 10, 10); paintText(g, si >= 0 ? srcName(si) : s.s, rc(r.getX() + 26, r.getY(), 150, r.getHeight()), cText, font(12, 600), juce::Justification::centredLeft);
            paintText(g, "to", rc(r.getX() + 180, r.getY(), 20, r.getHeight()), cDim, font(11)); paintText(g, destName(s.d), rc(r.getX() + 206, r.getY(), 190, r.getHeight()), cText, font(12), juce::Justification::centredLeft);
            const auto bar = rc(r.getX() + 400, r.getCentreY() - 4, 210, 8); g.setColour(cDisp); g.fillRoundedRectangle(bar, 4); g.setColour(cLine); g.fillRect(bar.getCentreX(), bar.getY() - 3, 1.f, 14.f); const float ax = bar.getCentreX() + (float) s.a * bar.getWidth() / 2; g.setColour(s.b ? cLine : srcColour(s.s)); g.fillRect(std::min(ax, bar.getCentreX()), bar.getY(), std::abs(ax - bar.getCentreX()), 8.f); g.setColour(cText); g.fillEllipse(ax - 5, bar.getCentreY() - 5, 10, 10);
            paintText(g, juce::String((int) std::lround(s.a * 100)) + "%", rc(r.getX() + 616, r.getY(), 46, r.getHeight()), cGold, font(10, 400, true));
            const auto ub = rc(r.getRight() - 236, r.getY() + 4, 70, 20); paintBox(g, ub, s.u ? cSelBg : cPanel, s.u ? cLilac : cLine); paintText(g, s.u ? "One way" : "Two way", ub, s.u ? cMist : cDim, font(10));
            const auto bb = rc(r.getRight() - 160, r.getY() + 4, 60, 20); paintBox(g, bb, s.b ? cSelBg : cPanel, s.b ? cLilac : cLine); paintText(g, s.b ? "Bypassed" : "Active", bb, s.b ? cMist : cDim, font(10));
            const auto xb = rc(r.getRight() - 30, r.getY() + 4, 20, 20); paintBox(g, xb, cPanel, cLine); paintText(g, "x", xb, cDim, font(10, 400, true)); }
        if ((int) sl.size() > kRows) { paintBox(g, rc(14, getHeight() - 30.f, 60, 20), cBtn, cLine); paintText(g, "< Prev", rc(14, getHeight() - 30.f, 60, 20), cText, font(11)); paintBox(g, rc(80, getHeight() - 30.f, 60, 20), cBtn, cLine); paintText(g, "Next >", rc(80, getHeight() - 30.f, 60, 20), cText, font(11)); }
        if (sl.empty()) paintText(g, "No modulation yet.", row(0), cDim, font(12));
    }
    juce::PopupMenu destMenu() { return ed.destMenu(fxIds); }
    juce::StringArray fxIds;
    void pickDest(int k) { auto m = destMenu(); juce::Component::SafePointer<MatrixPage> self(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [self, k](int r) { if (self == nullptr || r <= 0) return; auto& sl = self->ed.proc.slots; if (k >= (int) sl.size()) return; if (r >= 50000) sl[(size_t) k].d = self->fxIds[r - 50000]; else sl[(size_t) k].d = kParams[r - 10000].key; self->ed.proc.commitSlots(); self->repaint(); }); }
    void pickSrc(int k) { juce::PopupMenu m; for (int i = 0; i < kNumSrc; ++i) m.addItem(i + 1, srcName(i)); juce::Component::SafePointer<MatrixPage> self(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [self, k](int r) { if (self == nullptr || r <= 0) return; auto& sl = self->ed.proc.slots; if (k >= (int) sl.size()) return; sl[(size_t) k].s = srcId(r - 1); self->ed.proc.commitSlots(); self->repaint(); }); }
    void mouseDown(const juce::MouseEvent& e) override
    {
        const auto p = e.position; auto& sl = ed.proc.slots; dragRow = -1;
        if (segRect().contains(p)) { if (p.x < segRect().getX() + 38) { ed.matrixList = false; ed.setPage(ed.page); } return; }
        if (rc(PW() - 146, 8, 70, 20).contains(p)) { if (sl.size() < 64) { SlotDesc s; s.s = "l1"; s.d = "f1.cut"; s.a = .25; sl.push_back(s); ed.proc.commitSlots(); first = juce::jmax(0, (int) sl.size() - kRows); repaint(); } return; }
        if (rc(PW() - 72, 8, 60, 20).contains(p)) { sl.clear(); first = 0; ed.proc.commitSlots(); repaint(); return; }
        if ((int) sl.size() > kRows) { if (rc(14, getHeight() - 30.f, 60, 20).contains(p)) { first = juce::jmax(0, first - kRows); repaint(); return; } if (rc(80, getHeight() - 30.f, 60, 20).contains(p)) { if (first + kRows < (int) sl.size()) first += kRows; repaint(); return; } }
        for (int i = 0; i < kRows; ++i) { const int k = first + i; if (k >= (int) sl.size()) break; const auto r = row(i); if (!r.contains(p)) continue; const float x = p.x - r.getX();
            if (x < 180) pickSrc(k); else if (x < 395) pickDest(k); else if (x < 616) { dragRow = k; mouseDrag(e); }
            else if (p.x > r.getRight() - 32) { sl.erase(sl.begin() + k); ed.proc.commitSlots(); } else if (p.x > r.getRight() - 162 && p.x < r.getRight() - 98) { sl[(size_t) k].b = !sl[(size_t) k].b; ed.proc.commitSlots(); } else if (p.x > r.getRight() - 238 && p.x < r.getRight() - 164) { sl[(size_t) k].u = !sl[(size_t) k].u; ed.proc.commitSlots(); }
            repaint(); return; }
    }
    void mouseDrag(const juce::MouseEvent& e) override { auto& sl = ed.proc.slots; if (dragRow < 0 || dragRow >= (int) sl.size()) return; const auto r = row(dragRow - first); const auto bar = rc(r.getX() + 400, r.getCentreY() - 4, 210, 8); sl[(size_t) dragRow].a = juce::jlimit(-1.0, 1.0, (double) ((e.position.x - bar.getCentreX()) / (bar.getWidth() / 2))); if (std::abs(sl[(size_t) dragRow].a) < .02) sl[(size_t) dragRow].a = 0; ed.proc.commitSlots(); repaint(); }
};

// ================================================================= presets page
struct Ed::PresetPage : public juce::Component
{
    Ed& ed; int filter = 0; juce::Array<juce::File> user; int first = 0; static constexpr int kPer = 72;
    explicit PresetPage(Ed& e) : ed(e) { setBounds((int) kPageX, (int) kPageY, (int) kPageW, (int) kPageH); }
    juce::StringArray types() const { return { "All", "Lead", "Pluck", "Bass", "Keys", "Pad", "Arp", "FX", "My presets" }; }
    juce::Rectangle<float> typeRect(int i) const { return rc(14 + i * 86.f, 34, 82, 22); }
    juce::Rectangle<float> cell(int i) const { return rc(14 + (i / 18) * 312.f, 70 + (i % 18) * 31.f, 304, 27); }
    std::vector<int> shown() const { std::vector<int> v; const auto t = types()[filter]; for (int i = 0; i < ed.proc.numFactory(); ++i) if (filter == 0 || ed.proc.factoryInfo(i)["type"].toString() == t) v.push_back(i); return v; }
    void refreshUser() { user = ed.proc.userPresetDir().findChildFiles(juce::File::findFiles, false, "*.wwpreset"); user.sort(); }
    void paint(juce::Graphics& g) override
    {
        paintBox(g, getLocalBounds().toFloat().withTrimmedTop(4), cPanel, cLine, 7); paintText(g, "PRESETS", rc(14, 12, 200, 16), cMist, font(13, 700, false, 1.f), juce::Justification::centredLeft);
        paintText(g, "Click a preset to load it. Save keeps your own sound in My presets. Presets use the same format as the web mockup.", rc(220, 12, 760, 16), cDim, font(11), juce::Justification::centredLeft);
        const auto ty = types(); for (int i = 0; i < ty.size(); ++i) { const bool on = i == filter; paintBox(g, typeRect(i), on ? cSelBg : cBtn, on ? cLilac : cLine); paintText(g, ty[i], typeRect(i), on ? cMist : cDim, font(11, 600)); }
        if (filter == 8) { if (user.isEmpty()) paintText(g, "No own presets yet. Press Save at the top to keep the current sound.", rc(14, 76, 600, 20), cDim, font(12), juce::Justification::centredLeft);
            for (int i = 0; i < juce::jmin(kPer, user.size() - first); ++i) { const auto r = cell(i); const auto nm = user[first + i].getFileNameWithoutExtension(); const bool on = nm == ed.proc.patchName; paintBox(g, r, on ? cSelBg : cBtn, on ? cAcc : cLine); paintText(g, nm, r.reduced(10, 0), on ? cGold : cText, font(12, 600), juce::Justification::centredLeft); } return; }
        const auto v = shown(); for (int i = 0; i < juce::jmin(kPer, (int) v.size()); ++i) { const auto r = cell(i); const auto info = ed.proc.factoryInfo(v[(size_t) i]); const bool on = info["name"].toString() == ed.proc.patchName; paintBox(g, r, on ? cSelBg : cBtn, on ? cAcc : cLine);
            paintText(g, info["name"].toString(), r.reduced(10, 0).withTrimmedRight(110), on ? cGold : cText, font(12, 600), juce::Justification::centredLeft); paintText(g, info["type"].toString() + "  " + info["genre"].toString(), r.reduced(10, 0), cDim, font(10), juce::Justification::centredRight); }
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        const auto p = e.position; for (int i = 0; i < types().size(); ++i) if (typeRect(i).contains(p)) { filter = i; first = 0; if (i == 8) refreshUser(); repaint(); return; }
        if (filter == 8) { for (int i = 0; i < juce::jmin(kPer, user.size() - first); ++i) if (cell(i).contains(p)) { ed.proc.loadUserPreset(user[first + i]); repaint(); return; } return; }
        const auto v = shown(); for (int i = 0; i < juce::jmin(kPer, (int) v.size()); ++i) if (cell(i).contains(p)) { ed.proc.setCurrentProgram(v[(size_t) i]); repaint(); return; }
    }
};
#include "EditorWave.inc"

// ================================================================= the stage: static look of the mockup plus the live controls
struct Ed::Stage : public juce::Component
{
    Ed& ed; juce::OwnedArray<Widget> widgets; std::unique_ptr<juce::Drawable> logo; std::unique_ptr<Keyboard> kb; std::unique_ptr<FxPage> fx; std::unique_ptr<MatrixPage> matrix; std::unique_ptr<PresetPage> presets; std::unique_ptr<WavePage> wave; std::unique_ptr<Overlay> over;
    explicit Stage(Ed& e) : ed(e)
    {
        setBounds(0, 0, (int) kW, (int) kH); setOpaque(true); logo = juce::Drawable::createFromImageData(WhiskerBinary::logo_svg, (size_t) WhiskerBinary::logo_svgSize);
        for (int i = 0; i < kNumCtls; ++i) { auto* w = widgets.add(new Widget(ed, &kCtls[i])); addChildComponent(w); }
        kb = std::make_unique<Keyboard>(ed); addAndMakeVisible(*kb); fx = std::make_unique<FxPage>(ed); addChildComponent(*fx); matrix = std::make_unique<MatrixPage>(ed); addChildComponent(*matrix); presets = std::make_unique<PresetPage>(ed); addChildComponent(*presets); wave = std::make_unique<WavePage>(ed); addChildComponent(*wave); over = std::make_unique<Overlay>(ed); addChildComponent(*over);
        showPage();
    }
    void syncVars() { for (auto* w : widgets) w->setVisible((w->c->page < 0 || w->c->page == ed.page) && ed.varOn(w->c->var, w->c->grp)); repaint(); }
    void showPage() { for (auto* w : widgets) w->setVisible((w->c->page < 0 || w->c->page == ed.page) && ed.varOn(w->c->var, w->c->grp)); fx->setVisible(ed.page == 3); matrix->setVisible(ed.page == 2 && ed.matrixList); matrix->toFront(false); presets->setVisible(ed.page == 7); wave->setVisible(ed.page == 6); if (ed.page == 3) fx->rebuild(); if (ed.page == 7) presets->refreshUser(); repaint(); }
    bool dimmed(int grp) const { return grp >= 1 && grp <= 3 && ed.proc.paramValue(pidx(std::string(1, "abcdef"[ed.oscOf(grp)]) + ".on")) < .5f; }
    void paint(juce::Graphics& g) override
    {
        g.fillAll(cBg); const auto& th = Theme::get();
        for (int i = 0; i < kNumBoxes; ++i) { const auto& b = kBoxes[i]; if ((b.page >= 0 && b.page != ed.page) || !ed.varOn(b.var, b.grp)) continue; const float a = b.op * (dimmed(b.grp) ? .45f : 1.f); paintBox(g, rc(b.x, b.y, b.w, b.h), juce::Colour(th.themed(b.bg)).withMultipliedAlpha(a), juce::Colour(th.themed(b.bc)).withMultipliedAlpha(a), b.rad, b.bw); }
        if (logo != nullptr) logo->drawWithin(g, rc(12, 5, 48, 44), juce::RectanglePlacement::centred, 1.f); else catui::drawCatHead(g, rc(14, 6, 46, 46), cPink);
        for (int i = 0; i < kNumTexts; ++i)
        {
            const auto& t = kTexts[i]; if ((t.page >= 0 && t.page != ed.page) || !ed.varOn(t.var, t.grp)) continue; juce::String s = juce::String::fromUTF8(t.s);
            if (t.dyn == 7) { g.setColour(juce::Colour(th.themed(t.col))); g.setFont(font(t.fs, t.fw, t.mono != 0, t.ls)); g.drawText(juce::String(juce::roundToInt(ed.getHeight() / kH * 100)) + "%  " + juce::String(ed.getWidth()) + " x " + juce::String(ed.getHeight()), juce::Rectangle<float>(t.x - 60, t.y - 2, t.w + 60, t.h + 4), juce::Justification::centredRight, false); continue; }
            if (t.dyn == 4) s = juce::String((int) ed.proc.slots.size()) + " / 64"; else if (t.dyn == 5 || t.dyn == 6) s = kFilterTips[juce::jlimit(0, kNumFilterTypes - 1, (int) ed.proc.paramValue(pidx(t.dyn == 5 ? "f1.type" : "f2.type")))];
            if (t.dyn == 2) s = "LIM " + juce::String(-std::abs(ed.proc.limGr.load()), 1) + " dB"; else if (t.dyn == 3) s = juce::String(ed.proc.voicesOn.load()); else if (t.dyn >= 10) { const int bi = t.dyn - 10; static const char* bn[8] = {"t0", "t1", "t2", "t3", "x1", "x2", "fx", "mst"}; const int pi = pidx(std::string("bus.") + bn[bi] + ".vol"); const float v = pi >= 0 ? ed.proc.paramValue(pi) : 0.f; s = v <= -59.9f ? juce::String("-inf dB") : juce::String(v, 1) + " dB"; }
            if (t.page < 0 && s.startsWith("Macro ") && s.length() == 7) { const int mi = s.getLastCharacter() - '1'; if (mi >= 0 && mi < ed.proc.macroNames.size()) s = ed.proc.macroNames[mi]; }
            if (t.up) s = s.toUpperCase();
            const float a = t.op * (dimmed(t.grp) ? .45f : 1.f); const auto f = font(t.fs, t.fw, t.mono != 0, t.ls); g.setColour(juce::Colour(th.themed(t.col)).withMultipliedAlpha(a)); g.setFont(f);
            if (t.h > t.fs * 1.9f) g.drawFittedText(s, juce::Rectangle<float>(t.x, t.y, t.w + 6, t.h + 2).toNearestInt(), juce::Justification::topLeft, 12, 1.f);
            else g.drawText(s, juce::Rectangle<float>(t.x - 1, t.y - 2, (t.dyn == 5 || t.dyn == 6) ? 380.f : t.w + 30, t.h + 4), juce::Justification::centredLeft, false);
        }
    }
    void paintOverChildren(juce::Graphics& g) override
    {
        if (ed.dragSrc.isEmpty()) return; const auto col = srcColour(ed.dragSrc); const auto p = ed.dragPos; int si = 0; for (int i = 0; i < kNumSrc; ++i) if (ed.dragSrc == srcId(i)) si = i;
        g.setColour(col.withAlpha(.9f)); g.fillEllipse(p.x - 9, p.y - 9, 18, 18); g.setColour(juce::Colour(0xff0b0b0d)); g.fillRect(p.x - 5, p.y - 1, 10.f, 2.f); g.fillRect(p.x - 1, p.y - 5, 2.f, 10.f);
        const auto lab = rc(p.x + 14, p.y - 9, 150, 18); paintBox(g, lab, cPanel, col, 4); paintText(g, juce::String(srcName(si)) + ": drop on a knob", lab, cText, font(10));
    }
};

// ================================================================= editor
Ed::WhiskerwaveEditor(WhiskerwaveProcessor& p) : juce::AudioProcessorEditor(&p), proc(p)
{
    setLookAndFeel(&laf); tip.setLookAndFeel(&laf); Theme::get().apply(proc.theme()); tip.setMillisecondsBeforeTipAppears(proc.tipsOn() ? 500 : 100000000); setWantsKeyboardFocus(true);
    stage = std::make_unique<Stage>(*this); addAndMakeVisible(*stage);
    const float aspect = (kW + 2 * kCheek) / kH; limits.setFixedAspectRatio(aspect); limits.setSizeLimits((int) ((kW + 2 * kCheek) * .55f), (int) (kH * .55f), (int) ((kW + 2 * kCheek) * 2.f), (int) (kH * 2.f));
    setConstrainer(&limits); setResizable(true, true);
    if (proc.editorW > 300 && proc.editorH > 200) setSize(proc.editorW, proc.editorH); else defaultSize(); // the window opens at its default size, or the size you left it at
    proc.patchChanged.addChangeListener(this); startTimerHz(30);
    // Development aid: with WW_SNAPSHOT_DIR set, the standalone app saves a picture of every page there and quits (used by CI to check the window).
    const auto snapDir = juce::SystemStats::getEnvironmentVariable("WW_SNAPSHOT_DIR", {});
    if (snapDir.isNotEmpty())
    {
        juce::Component::SafePointer<Ed> self(this);
        juce::Timer::callAfterDelay(1500, [self, snapDir] {
            if (self == nullptr) return; self->tip.setMillisecondsBeforeTipAppears(10000000); self->tip.hideTip(); juce::File dir(snapDir); dir.createDirectory(); self->setSize((int) (kW + 2 * kCheek), (int) kH);
            auto shot = [&](const juce::String& name) { const auto img = self->createComponentSnapshot(self->getLocalBounds(), true, 1.f); juce::FileOutputStream os(dir.getChildFile(name + ".png")); if (os.openedOk()) { os.setPosition(0); os.truncate(); juce::PNGImageFormat().writeImageToStream(img, os); } };
            static const char* names[8] = {"sound", "filter", "mod", "fx", "mixer", "arp", "wave", "presets"};
            for (int i = 0; i < 8; ++i) { self->setPage(i); shot(names[i]); }
            self->proc.setCurrentProgram(4); self->rebindAll(); self->setPage(3); self->stage->fx->bus = 0; self->stage->fx->rebuild(); shot("fx_preset"); self->setPage(0); shot("sound_preset"); self->setPage(1); shot("filter_preset"); self->addRoute("l1", "f1.cut", .4); self->addRoute("e2", "a.pos", -.6); self->addRoute("m1", "f1.res", .3); self->setPage(2); shot("mod_preset"); self->matrixList = true; self->setPage(2); shot("mod_list"); self->dragMove("l2", { 400.f, 300.f }); self->matrixList = false; self->setPage(0); shot("sound_routes"); self->dragSrc.clear();
            auto setP = [&](const char* id, float v) { if (auto* q = self->proc.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
            self->envSel = 3; setP("e3_mode", 1); self->rebindAll(); self->stage->syncVars(); shot("sound_draw"); setP("e3_mode", 2); self->stage->syncVars(); shot("sound_lfo"); setP("e3_mode", 3); self->stage->syncVars(); shot("sound_random"); setP("e3_mode", 0); setP("a_eng", 1); self->stage->syncVars(); shot("sound_sample"); setP("a_eng", 0); self->stage->syncVars();
            self->showShapeEditor("e2"); shot("shape_editor"); self->stage->over->close(); self->showGuide(); shot("guide"); self->stage->over->close();
            { auto& fxp = *self->stage->fx; self->proc.chains[6].clear(); for (auto ty : { "deq", "mbc", "purr", "mbw", "wider", "voc", "dmaster", "mbdist", "squeeze", "fatcat", "chorus", "phaser" }) if (auto nd = self->proc.makeNode(ty)) self->proc.chains[6].push_back(nd); self->proc.commitChains(); self->setPage(3); fxp.bus = 6; fxp.rebuild(); shot("fx_rack"); fxp.vp.setViewPosition(0, 560); shot("fx_rack2"); fxp.vp.setViewPosition(0, 1150); shot("fx_rack3"); }
            self->stage->wave->click({ {}, {}, {}, Ed::WavePage::bSine, false }); self->stage->wave->frame = 31; self->stage->wave->click({ {}, {}, {}, Ed::WavePage::bFill, false }); self->setPage(6); shot("wave_user"); self->setPage(4); shot("mixer2");
            Theme::get().apply("c"); self->setPage(0); self->repaint(); shot("theme_synthwave"); Theme::get().apply("b");
            if (auto* app = juce::JUCEApplicationBase::getInstance()) app->systemRequestedQuit();
        });
    }
}
Ed::~WhiskerwaveEditor() { stopTimer(); proc.patchChanged.removeChangeListener(this); tip.setLookAndFeel(nullptr); setLookAndFeel(nullptr); }
void Ed::paint(juce::Graphics& g) { g.fillAll(cBg); const float s = getHeight() / kH; catui::drawWoodCheeks(g, getLocalBounds(), (int) std::ceil(kCheek * s)); }
void Ed::resized() { if (stage == nullptr) return; proc.editorW = getWidth(); proc.editorH = getHeight(); const float s = getHeight() / kH; stage->setTransform(juce::AffineTransform::scale(s).translated(kCheek * s, 0)); }
void Ed::timerCallback() { if (!isShowing()) return; if (auto* pr = getPeer()) if (pr->isMinimised()) return; // nothing is drawn while the window is hidden
    { int vs = envMode() + envSel * 8; for (int g2 = 1; g2 <= 3; ++g2) vs = vs * 4 + (int) proc.paramValue(pidx(std::string(1, "abcdef"[oscOf(g2)]) + ".eng")); if (vs != varSig) { varSig = vs; stage->syncVars(); } }
    if ((++histTick % 30) == 0 && !juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown()) proc.histCommit(); // one undo step per finished change
    for (auto* w : stage->widgets) if (w->isVisible()) w->tick(); if (page == 3) stage->fx->tick(); if (page == 6) stage->wave->tick(); static int n = 0; if ((++n % 3) == 0) stage->repaint(0, 0, (int) kW, 60); if ((n % 6) == 0 && (page == 4 || page == 1 || page == 2)) stage->repaint(); }
void Ed::changeListenerCallback(juce::ChangeBroadcaster*) { rebindAll(); stage->syncVars(); if (page == 3) stage->fx->rebuild(); stage->repaint(); }
void Ed::setPage(int p) { page = p; stage->showPage(); }
int Ed::rowOf(const juce::String& d)
{
    if (d.startsWith("fx:")) return 12; if (d.startsWith("bus.")) return 13; if (d.length() > 2 && d[1] == '.' && d[0] >= 'a' && d[0] <= 'f') return d[0] - 'a';
    if (d.startsWith("s.") || d.startsWith("sub.") || d.startsWith("nz.")) return 6; if (d.startsWith("f1.")) return 7; if (d.startsWith("f2.")) return 8;
    const auto head = d.upToFirstOccurrenceOf(".", false, false); if (head.length() >= 2 && head.substring(1).containsOnly("0123456789")) { if (head[0] == 'e' && d.containsChar('.')) return 9; if (head[0] == 'l' && d.containsChar('.')) return 10; if (head[0] == 'm' && !d.containsChar('.')) return 11; }
    return 14;
}
juce::String Ed::destName(const juce::String& d) const
{
    if (d.startsWith("fx:")) { const auto rest = d.substring(3), id = rest.upToFirstOccurrenceOf(":", false, false), key = rest.fromFirstOccurrenceOf(":", false, false); std::function<juce::String(const std::vector<NodeP>&)> find = [&](const std::vector<NodeP>& l) -> juce::String { for (auto& n : l) { if (juce::String(n->id) == id) { const auto& sp = kFx[n->type]; for (int i = 0; i < sp.np; ++i) if (key == sp.ps[i].key) return juce::String(sp.name) + ": " + sp.ps[i].label; } for (auto& b : n->bands) { auto r = find(b); if (r.isNotEmpty()) return r; } } return {}; };
        for (auto& c : proc.chains) { auto r = find(c); if (r.isNotEmpty()) return r; } return "Effect (removed)"; }
    const int i = pidx(d.toStdString()); return i >= 0 ? groupOf(kParams[i].key) + ": " + kParams[i].label : d;
}
juce::PopupMenu Ed::destMenu(juce::StringArray& fxIds, int onlyRow) const
{
    juce::PopupMenu m; juce::StringArray groups; std::vector<juce::PopupMenu> subs;
    for (int i = 0; i < kNumParams; ++i) { if (kParams[i].kind == PK::List) continue; if (onlyRow >= 0 && rowOf(kParams[i].key) != onlyRow) continue; const auto gname = groupOf(kParams[i].key); int gi = groups.indexOf(gname); if (gi < 0) { groups.add(gname); subs.emplace_back(); gi = groups.size() - 1; } subs[(size_t) gi].addItem(10000 + i, kParams[i].label); }
    if (groups.size() == 1) m = subs[0]; else for (int i = 0; i < groups.size(); ++i) m.addSubMenu(groups[i], subs[(size_t) i]);
    if (onlyRow >= 0 && onlyRow != 12) return m;
    juce::PopupMenu fxm; fxIds.clear(); std::function<void(const std::vector<NodeP>&, juce::PopupMenu&)> walk = [&](const std::vector<NodeP>& l, juce::PopupMenu& into) { for (auto& n : l) { juce::PopupMenu nm; const auto& sp = kFx[n->type]; for (int i = 0; i < sp.np; ++i) if (sp.ps[i].kind != PK::List) { fxIds.add("fx:" + juce::String(n->id) + ":" + sp.ps[i].key); nm.addItem(50000 + fxIds.size() - 1, sp.ps[i].label); } into.addSubMenu(sp.name, nm); for (auto& b : n->bands) walk(b, into); } };
    static const char* bn[7] = {"A + D", "B + E", "C + F", "Sub + Noise", "FX 1", "FX 2", "Main"}; for (int c = 0; c < 7; ++c) if (!proc.chains[c].empty()) { juce::PopupMenu bm; walk(proc.chains[c], bm); fxm.addSubMenu(bn[c], bm); }
    if (onlyRow == 12) { if (fxm.getNumItems() == 0) fxm.addItem(1, "No effects yet: add one on the FX page", false); return fxm; }
    if (fxm.getNumItems() > 0) m.addSubMenu("Effects", fxm);
    return m;
}
void Ed::addRoute(const juce::String& src, const juce::String& dest, double amt)
{
    for (auto& s : proc.slots) if (s.s == src && s.d == dest) { stage->repaint(); return; }
    if (proc.slots.size() >= 64) return; SlotDesc s; s.s = src; s.d = dest; s.a = amt; proc.slots.push_back(s); proc.commitSlots(); stage->repaint();
}
int Ed::useCount(const juce::String& src) const
{
    int n = 0; for (auto& s : proc.slots) if (s.s == src && !s.b) ++n;
    if (src.startsWithChar('e')) { const int en = src.substring(1).getIntValue(); if (en > 1) for (auto k : { "f1.es", "f2.es" }) if ((int) proc.paramValue(pidx(k)) == en && (int) proc.paramValue(pidx(std::string(k, 2) + ".type")) != 0) ++n; }
    return n;
}
void Ed::dragMove(const juce::String& src, juce::Point<float> pos) { dragSrc = src; dragPos = pos; stage->repaint(); }
void Ed::dragEnd(juce::Point<float> pos)
{
    const juce::String src = dragSrc; dragSrc.clear(); stage->repaint();
    for (juce::Component* t = stage->getComponentAt(pos.toInt()); t != nullptr && t != stage.get(); t = t->getParentComponent())
        if (auto* w = dynamic_cast<Widget*>(t)) { if ((w->type == 'k' || w->type == 'f') && w->b.valid() && w->b.key.isNotEmpty() && w->b.kind != PK::List) addRoute(src, w->b.key); return; }
}
const std::vector<float>& Ed::filterResp(int type, double cut, double res, double sh, int w)
{
    const juce::String key = juce::String(type) + "|" + juce::String(cut, 1) + "|" + juce::String(res, 3) + "|" + juce::String(sh, 2) + "|" + juce::String(w);
    auto it = respCache.find(key); if (it != respCache.end()) return it->second; if (respCache.size() > 200) respCache.clear();
    const double sr = 44100; const int N = 4096; VFilt f; f.set(type, cut, res, 0, 1, sr, sh, 0); std::vector<double> x((size_t) N), im((size_t) N, 0.0); double o[2];
    for (int i = 0; i < N; ++i) { f.proc(i == 0 ? .01 : 0, 0, o); x[(size_t) i] = o[0] * 100; } fftInPlace(x, im, false);
    std::vector<float> out((size_t) w); for (int i = 0; i < w; ++i) { const double fr = 20 * std::pow(1000.0, i / (w - 1.0)); const int b0 = juce::jlimit(0, N / 2, (int) std::floor(fr / sr * N)); out[(size_t) i] = (float) (20 * std::log10(std::hypot(x[(size_t) b0], im[(size_t) b0]) + 1e-6)); }
    return respCache[key] = std::move(out);
}
void Ed::rebindAll() { for (auto* w : stage->widgets) w->rebind(); stage->repaint(); }
juce::String Ed::keyFor(const char* key, int grp) const
{
    juce::String k(key); if (k.isEmpty()) return k;
    if (grp >= 1 && grp <= 3 && k.length() > 2 && k[1] == '.') return juce::String::charToString((juce::juce_wchar) "abcdef"[oscOf(grp)]) + k.substring(1);
    if (grp == 4 && k.startsWith("e1.")) return "e" + juce::String(envSel) + k.substring(2);
    return k;
}
void Ed::showPresetMenu(juce::Component* at)
{
    juce::PopupMenu m; juce::StringArray types { "Lead", "Pluck", "Bass", "Keys", "Pad", "Arp", "FX" };
    for (auto& t : types) { juce::PopupMenu sub; for (int i = 0; i < proc.numFactory(); ++i) if (proc.factoryInfo(i)["type"].toString() == t) sub.addItem(i + 1, proc.factoryName(i), true, proc.factoryName(i) == proc.patchName); if (sub.getNumItems() > 0) m.addSubMenu(t, sub); }
    { juce::PopupMenu fm; for (int i = 0; i < proc.numFactory(); ++i) if (proc.isFav(proc.factoryName(i))) fm.addItem(i + 1, proc.factoryName(i), true, proc.factoryName(i) == proc.patchName); if (fm.getNumItems() > 0) { m.addSeparator(); m.addSubMenu("Favourites", fm); } }
    juce::PopupMenu um; auto files = proc.userPresetDir().findChildFiles(juce::File::findFiles, false, "*.wwpreset"); files.sort(); for (int i = 0; i < files.size(); ++i) um.addItem(5000 + i, files[i].getFileNameWithoutExtension()); if (um.getNumItems() > 0) m.addSubMenu("My presets", um);
    juce::Component::SafePointer<Ed> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(at), [self, files](int r) { if (self == nullptr || r <= 0) return; if (r >= 5000) self->proc.loadUserPreset(files[r - 5000]); else self->proc.setCurrentProgram(r - 1); });
}
void Ed::action(int id, int grp)
{
    const int o = oscOf(grp);
    auto stepParam = [&](const juce::String& pid, int delta, int n) { if (auto* p = proc.apvts.getParameter(pid)) { const float v = p->convertFrom0to1(p->getValue()); p->setValueNotifyingHost(p->convertTo0to1((float) juce::jlimit(0, n, (int) std::lround(v) + delta))); } };
    switch (id)
    {
        case 1: proc.setCurrentProgram((proc.getCurrentProgram() + proc.getNumPrograms() - 1) % proc.getNumPrograms()); break;
        case 2: proc.setCurrentProgram((proc.getCurrentProgram() + 1) % proc.getNumPrograms()); break;
        case 3:
        {
            auto* aw = new juce::AlertWindow("Save preset", "Name of your preset:", juce::MessageBoxIconType::NoIcon, this); aw->addTextEditor("n", proc.patchName); aw->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey)); aw->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
            juce::Component::SafePointer<Ed> self(this); aw->enterModalState(true, juce::ModalCallbackFunction::create([self, aw](int r) { if (r == 1 && self != nullptr) { const auto nm = aw->getTextEditorContents("n").trim(); if (nm.isNotEmpty()) self->proc.saveUserPreset(nm); } }), true); break;
        }
        case 4:
            juce::AlertWindow::showAsync(juce::MessageBoxOptions().withIconType(juce::MessageBoxIconType::NoIcon).withTitle("WhiskerWave").withMessage(juce::String("Version ") + JucePlugin_VersionString + "\nWavetable synth by Studio 87.\n\nFree and open source (AGPL-3.0-or-later).\nCollects nothing: no telemetry, no accounts, no network use.\n\nIf you like it, you can leave a tip on Ko-fi.").withButton("Open Ko-fi").withButton("Close").withAssociatedComponent(this),
                                         [](int r) { if (r == 1) juce::URL("https://ko-fi.com/studio87").launchInDefaultBrowser(); });
            break;
        case 5: proc.panicFromUi(); break;
        case 6: proc.clearUserTable(o); stepParam(juce::String("abcdef").substring(o, o + 1) + "_tab", -1, kNumTables - 1); break;
        case 7: proc.clearUserTable(o); stepParam(juce::String("abcdef").substring(o, o + 1) + "_tab", 1, kNumTables - 1); break;
        case 8: case 9: if (auto* p = proc.apvts.getParameter(juce::String("abcdef").substring(o, o + 1) + "_semi")) { const float v = p->convertFrom0to1(p->getValue()); p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(-48.f, 48.f, v + (id == 8 ? -12.f : 12.f)))); } break;
        case 10: { auto& r = juce::Random::getSystemRandom(); for (int i = 0; i < 16; ++i) { proc.seq.on[i] = r.nextFloat() < .8f ? 1 : 0; proc.seq.vel[i] = .5 + .5 * r.nextFloat(); proc.seq.semi[i] = r.nextFloat() < .7f ? 0 : (double) (r.nextInt(5) - 2) * 12 / 2; proc.seq.rat[i] = r.nextFloat() < .85f ? 1 : 2; } proc.commitShapes(); break; }
        case 11: proc.seq = ArpSeq(); proc.commitShapes(); break;
        case 12: case 13: case 14: case 15: // filter tools: copy 1 to 2, copy 2 to 1, swap, reset both
            for (int i = 0; i < kNumParams; ++i) { const juce::String k(kParams[i].key); if (!k.startsWith("f1.")) continue; const int j = pidx(("f2." + k.substring(3)).toStdString()); if (j < 0) continue;
                auto* p1 = proc.apvts.getParameter(kParams[i].id); auto* p2 = proc.apvts.getParameter(kParams[j].id); if (p1 == nullptr || p2 == nullptr) continue; const float a = p1->getValue(), b2 = p2->getValue();
                if (id == 12) p2->setValueNotifyingHost(a); else if (id == 13) p1->setValueNotifyingHost(b2); else if (id == 14) { p1->setValueNotifyingHost(b2); p2->setValueNotifyingHost(a); } else { p1->setValueNotifyingHost(p1->getDefaultValue()); p2->setValueNotifyingHost(p2->getDefaultValue()); } }
            break;
        case 16: case 17: { const int en = (int) proc.paramValue(pidx(id == 16 ? "f1.es" : "f2.es")); if (en >= 1) envSel = en; setPage(0); rebindAll(); break; }
        case 18: if (proc.slots.size() < 64) { SlotDesc s; s.s = "l1"; s.d = "f1.cut"; s.a = .25; bool has = false; for (auto& q : proc.slots) if (q.s == s.s && q.d == s.d) has = true; if (!has) { proc.slots.push_back(s); proc.commitSlots(); } matrixList = true; setPage(page); } break;
        case 19: proc.slots.clear(); proc.commitSlots(); break;
        case 20: proc.toggleFav(proc.patchName); break;
        case 21: proc.undo(); break;
        case 22: proc.redo(); break;
        case 24: { auto& T = Theme::get(); setTheme(T.ids[(T.cur + 1) % T.ids.size()]); break; }
        case 25: showGuide(); break;
        case 27: proc.demoOn.store(!proc.demoOn.load()); break;
        case 31: showShapeEditor("e" + juce::String(envSel - 1)); break;
        default: break;
    }
    stage->repaint();
}

// ================================================================= panel variants, themes, menus, window size
int Ed::envMode() const { return juce::jlimit(0, 3, (int) proc.paramValue(pidx(("e" + juce::String(envSel) + ".mode").toStdString()))); }
bool Ed::varOn(int var, int grp) const
{
    if (var == 0) return true;
    if (var & 0x100) { if (grp < 1 || grp > 3) return true; const int eng = (int) proc.paramValue(pidx(std::string(1, "abcdef"[oscOf(grp)]) + ".eng")); return (var & (eng == 0 ? 1 : 2)) != 0; }
    if (var & 0x10) return (var & (1 << envMode())) != 0;
    return true;
}
void Ed::defaultSize()
{
    float s = 1.f; if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) if (d->userBounds.getHeight() < 1000) s = juce::jmax(.6f, (float) (d->userBounds.getHeight() - 90) / kH);
    setSize((int) ((kW + 2 * kCheek) * s), (int) (kH * s));
}
void Ed::mouseDoubleClick(const juce::MouseEvent&) { defaultSize(); } // only the wood sides belong to the editor itself
bool Ed::keyPressed(const juce::KeyPress& k)
{
    if (k == juce::KeyPress('z', juce::ModifierKeys::commandModifier, 0)) { proc.undo(); return true; }
    if (k == juce::KeyPress('z', juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier, 0) || k == juce::KeyPress('y', juce::ModifierKeys::commandModifier, 0)) { proc.redo(); return true; }
    return false;
}
void Ed::setTheme(const juce::String& id) { Theme::get().apply(id); proc.setSetting("theme", id); respCache.clear(); if (page == 3) stage->fx->rebuild(); repaint(); }
void Ed::showGuide() { stage->over->open(1); }
void Ed::showShapeEditor(const juce::String& key) { stage->over->open(2, key); }
void Ed::historyMenu(juce::Component* at)
{
    proc.histCommit(); juce::PopupMenu m; m.addSectionHeader("Your last steps, newest first"); if (proc.hist.empty()) m.addItem(1, "Nothing yet", false);
    for (int i = (int) proc.hist.size() - 1; i >= 0; --i) m.addItem(i + 1, proc.hist[(size_t) i].time + "   " + proc.hist[(size_t) i].label, true, i == proc.histPos);
    juce::Component::SafePointer<Ed> self(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(at), [self](int r) { if (self != nullptr && r > 0) self->proc.histJump(r - 1); });
}
void Ed::settingsMenu(juce::Component* at)
{
    juce::PopupMenu m, th; auto& T = Theme::get(); for (int i = 0; i < T.names.size(); ++i) th.addItem(100 + i, T.names[i], true, i == T.cur);
    m.addSubMenu("Colour theme", th); m.addItem(1, "Info bubbles when you hover a control", true, proc.tipsOn()); m.addItem(2, "Window: back to the default size"); m.addItem(3, "Open my presets folder"); m.addItem(4, "Clear the undo history");
    juce::Component::SafePointer<Ed> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(at), [self](int r) { if (self == nullptr || r <= 0) return; auto& e = *self;
        if (r >= 100) e.setTheme(Theme::get().ids[r - 100]); else if (r == 1) { e.proc.setSetting("tips", !e.proc.tipsOn()); e.tip.setMillisecondsBeforeTipAppears(e.proc.tipsOn() ? 500 : 100000000); e.tip.hideTip(); }
        else if (r == 2) e.defaultSize(); else if (r == 3) { e.proc.userPresetDir().createDirectory(); e.proc.userPresetDir().revealToUser(); } else if (r == 4) { e.proc.hist.clear(); e.proc.histPos = -1; e.proc.histCommit("Start"); } });
}
void Ed::shapesMenu(juce::Component* at, const juce::String& key)
{
    juce::PopupMenu m; auto list = std::make_shared<std::vector<juce::var>>();
    if (auto* o = Theme::get().shapes.getDynamicObject()) for (auto& cat : o->getProperties()) { juce::PopupMenu sub; if (auto* so = cat.value.getDynamicObject()) for (auto& sh : so->getProperties()) { list->push_back(sh.value); sub.addItem((int) list->size(), sh.name.toString()); } m.addSubMenu(cat.name.toString(), sub); }
    juce::Component::SafePointer<Ed> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(at), [self, list, key](int r) { if (self == nullptr || r <= 0 || r > (int) list->size()) return; ShapeEdit se(*self); se.key = key; se.loadPreset((*list)[(size_t) r - 1]); self->stage->repaint(); self->stage->over->repaint(); });
}
