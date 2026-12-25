#include "SampleEdit.h"
#include <optional>
#include "PluginEditor.h"
#include "Studio87Link.h"
#include "SeedGen.h"
#include <juce_dsp/juce_dsp.h>
#include <set>
#include <iostream>
#include <map>
#include <functional>
#include <cstring>
#include "melody_gen.h"
using namespace whisker; using namespace wwui; using namespace wwl;
namespace {
// header wordmark: "Whisker" in the title lilac, "Wave" in a teal to purple gradient, a small wave line and STUDIO 87 spaced out (same as the mockup)
void paintWordmark(juce::Graphics& g, float x, float y)
{
    const auto f = font(25, 800); juce::GlyphArrangement ga; ga.addLineOfText(f, "Whisker", 0, 0); const float w1 = ga.getBoundingBox(0, -1, true).getWidth();
    juce::GlyphArrangement gb; gb.addLineOfText(f, "Wave", 0, 0); const float w2 = gb.getBoundingBox(0, -1, true).getWidth();
    g.setFont(f); g.setColour(juce::Colour(0xffe1cbf4)); g.drawText("Whisker", juce::Rectangle<float>(x, y, w1 + 4, 32), juce::Justification::centredLeft, false);
    const float x2 = x + w1 + 1; juce::ColourGradient gr(juce::Colour(0xff02ebba), x2, 0, juce::Colour(0xffa43dff), x2 + w2, 0, false); gr.addColour(.45, juce::Colour(0xff6cc9f5));
    g.setGradientFill(gr); g.drawText("Wave", juce::Rectangle<float>(x2, y, w2 + 4, 32), juce::Justification::centredLeft, false);
    juce::Path wv; const float wy = y + 37; wv.startNewSubPath(x, wy); for (int k = 0; k < 4; ++k) wv.quadraticTo(x + k * 11 + 5.5f, wy + (k % 2 ? 4.f : -4.f), x + (k + 1) * 11.f, wy);
    juce::ColourGradient wg(juce::Colour(0xff02ebba), x, 0, juce::Colour(0xffa43dff), x + 44, 0, false); g.setGradientFill(wg); g.strokePath(wv, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(juce::Colour(0xffa9adb8)); g.setFont(font(9.5f, 600, false, 3.f)); g.drawText("STUDIO 87", juce::Rectangle<float>(x + 50, wy - 7, 120, 14), juce::Justification::centredLeft, false);
}
}
namespace { constexpr int kCheek = 36; constexpr float kPageX = 10.f, kPageY = 96.f, kPageW = kW - 20.f, kPageH = kH - 304.f; // pages fill the space between the tabs and the scopes
juce::Rectangle<float> rc(float x, float y, float w, float h) { return { x, y, w, h }; } }
using Ed = WhiskerwaveEditor;
// index of a source id ("e3", "y2", "out"), -1 if unknown
static int srcIdxOf(const juce::String& id) { for (int i = 0; i < kNumSrc; ++i) if (id == srcId(i)) return i; return -1; }
// a Path Y source (y1..y16) is listed only when its modulator is in Path mode or a route already uses it
static bool srcShown(WhiskerwaveProcessor& P, int i)
{
    const juce::String id = srcId(i); for (auto& s : P.slots) if (s.s == id) return true;
    if (id.startsWithChar('q') && id.length() == 2) { const int k = id.getTrailingIntValue() - 1; for (int j = 0; j < 64; ++j) if (P.seq.lane[k][j] != 0) return true; return false; } // a lane shows once it has values
    if (id.startsWithChar('r') && id.length() == 2 && id != "rnd") return P.rollLaneHas[id.getTrailingIntValue() - 1].load();
    if (! id.startsWithChar('y')) return true; const int n = id.substring(1).getIntValue();
    if ((int) P.paramValue(idx().env[juce::jlimit(1, 16, n) - 1].mode) == 5) return true; for (auto& s : P.slots) if (s.s == id) return true; return false;
}
#include "EditorShape.inc"

// ================================================================= one control of the mockup
static const whisker::SZone* smpShown(const whisker::Sample* b) { int best = 0; double bd = 1e9; for (int i = 0; i < (int) b->z.size(); ++i) { const auto& z = b->z[(size_t) i]; const double dd = (60 >= z.lo && 60 <= z.hi ? 0 : std::abs(60 - z.root) * 4) + (z.vlo > 100 ? 1 : 0); if (dd < bd) { bd = dd; best = i; } } return &b->z[(size_t) best]; }
struct Ed::Widget : public juce::Component, public juce::SettableTooltipClient
{
    Ed& ed; const Ctl* c = nullptr; char type; Bind b; double last = -1.0e30, startN = 0; int lastAux = -1; juce::String lastText; bool over = false;
    int smpDrag = -1; double smpA = 0, smpB = 1; const void* pkFor = nullptr; int pkW = 0; std::vector<float> pk; // sampler display: the marker being dragged, the waveform picture
    bool smpMode() const { if (type != 'c' || c->a != 4) return false; const int e2 = (int) ed.proc.paramValue(idx().osc[ed.oscOf(c->grp)].eng); return e2 == 1 || e2 == 2; }
    void smpMenu(); void smpDown(const juce::MouseEvent& e); void smpTo(const juce::MouseEvent& e); void smpEnd(); juce::String smpKey(int i) const { static const char* K[5] = { "sst", "sen", "sls", "sle", "gp" }; return juce::String("abcdef").substring(ed.oscOf(c->grp), ed.oscOf(c->grp) + 1) + "_" + K[i]; }
    Widget(Ed& e, const Ctl* ctl) : ed(e), c(ctl), type(ctl->type), se(e) { setBounds(juce::Rectangle<float>(c->x, c->y, c->w, c->h + (juce::String(c->key) == "master" ? 6.f : 0.f)).getSmallestIntegerContainer()); rebind(); }
    Widget(Ed& e, char t, Bind bb) : ed(e), type(t), b(std::move(bb)), se(e) { setTooltip(b.tip); }
    float ox() const { return c ? c->x - (float) getX() : 0.f; } float oy() const { return c ? c->y - (float) getY() : 0.f; }
    juce::Rectangle<float> area() const { return c ? rc(ox(), oy(), c->w, c->h) : getLocalBounds().toFloat(); }
    // the modulator panel's drag circles follow the selected modulator (the layout was read with modulator 1 selected)
    bool pathManual() const { return c->a == 5 && ed.envMode() == 5 && (int) pvk("e" + juce::String(ed.envSel) + ".pth") == 7; }
    void pathSet(const juce::MouseEvent& e) // Path Manual XY: the point follows the mouse (a joystick for two targets)
    {
        const auto r = area(); const juce::String k = "e" + juce::String(ed.envSel) + "_";
        if (auto* p = ed.proc.apvts.getParameter(k + "px")) p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(0.f, 1.f, (e.position.x - r.getX() - 6) / (r.getWidth() - 12))));
        if (auto* p = ed.proc.apvts.getParameter(k + "py")) p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(0.f, 1.f, (r.getBottom() - 3 - e.position.y) / (r.getHeight() - 6))));
        repaint();
    }
    juce::String hkey() const { const juce::String k(c->key); if ((c->var & 0x1000) && (k == "e1" || k == "y1")) return k.substring(0, 1) + juce::String(ed.envSel); return k; }
    void rebind()
    {
        if (c == nullptr) return;
        if (type == 'k' || type == 's' || type == 'g' || type == 't' || type == 'l' || type == 'f' || type == 'P') b = bindParam(ed.proc, ed.keyFor(c->key, c->grp));
        if (c->grp == 5 && type == 'k' && b.valid())
        {   // FILTER module with ALL on: the same knob on the other two filters follows (frequencies keep their ratio, the rest move by the same step)
            const juce::String key = b.key; const auto orig = b.set; auto get = b.get; Ed* e = &ed;
            b.set = [e, key, orig, get](double v) {
                const double old = get(); orig(v); if (!e->fLink || key.length() < 4 || key[0] != 'f') return; const juce::String rest = key.substring(2);
                if (!juce::StringArray({ "cut", "res", "env", "drv", "kt", "sh", "mix", "hpf", "lpf" }).contains(rest)) return; const bool ratio = rest == "cut" || rest == "hpf" || rest == "lpf";
                for (int fi = 1; fi <= 3; ++fi) { const juce::String ok = "f" + juce::String(fi) + "." + rest; if (ok == key) continue; auto ob = bindParam(e->proc, ok); if (!ob.valid()) continue; const double cur = ob.get(); const int fmi = pidx("flm"), lm = fmi >= 0 ? (int) e->proc.paramValue(fmi) : 0; const double ex = lm == 1 ? -1.0 : lm == 2 ? .5 : 1.0; ob.set(juce::jlimit(ob.mn, ob.mx, ratio ? cur * std::pow(v / std::max(old, 1.0e-6), ex) : cur + (v - old) * ex)); } // link mode: Together, Opposite or Half
            };
        }
        juce::String t = juce::String::fromUTF8(c->tip); if (t.isEmpty()) t = b.tip; setTooltip(t); last = -1.0e30; repaint();
    }
    int tabIdx() const { return ed.proc.tableOf(ed.oscOf(c->grp)); }
    void tick()
    {
        if (type == 'c') { const int kd = c->a; if (kd == 1 || kd == 2 || kd == 3 || kd == 7) { repaint(); return; } const double sg = dispSig(); if (sg != last) { last = sg; repaint(); } return; }
        if (type == 'h') { const int n = ed.useCount(hkey()) + ed.envSel * 1000; if (n != lastAux) { lastAux = n; repaint(); } return; }
        if (type == 'M' || type == 'X' || type == 'V') { double sg = ed.padSel + (ed.matrixList ? 10 : 0); for (auto& s2 : ed.proc.slots) sg += s2.a * 3.1 + s2.s.hashCode() % 97 + s2.d.hashCode() % 89 + (s2.b ? .5 : 0); sg += (double) ed.proc.slots.size() * 1000; if (sg != last) { last = sg; repaint(); } return; }
        if (type == 'n') { if (lastText != ed.proc.patchName) { lastText = ed.proc.patchName; repaint(); } return; }
        if (type == 'T') { const int t = tabIdx() + 100 * ed.proc.userTabVer[ed.oscOf(c->grp)]; if (t != lastAux) { lastAux = t; repaint(); } return; }
        if (type == 'd') { const int t = ed.proc.demoSel.load(); if (t != lastAux) { lastAux = t; repaint(); } return; }
        if (type == 'I') { const int t = ed.proc.smpVer.load() * 8 + ed.oscOf(c->grp); if (t != lastAux) { lastAux = t; repaint(); } return; }
        if (type == 'a') { int s2 = 0; switch (c->a) { case 20: s2 = ed.proc.isFav(ed.proc.patchName) ? 1 : 0; break; case 21: s2 = ed.proc.histPos > 0; break; case 22: s2 = ed.proc.histPos + 1 < (int) ed.proc.hist.size(); break; case 27: s2 = ed.proc.demoOn.load(); break; case 28: s2 = ed.proc.muted[juce::jlimit(0, 6, c->b)].load(); break; case 29: s2 = ed.proc.solo[juce::jlimit(0, kNTk - 1, c->b)].load(); break; default: return; } if (s2 != lastAux) { lastAux = s2; repaint(); } return; }
        if (type == 'q' || type == 'L') { repaint(); return; }
        if (b.valid()) { const double v = b.get(); if (v != last) { last = v; repaint(); } }
    }
    juce::String getTooltip() override { const auto t = juce::SettableTooltipClient::getTooltip(); const auto w = t.isEmpty() ? juce::String() : unused(); return w.isEmpty() ? t : w + " " + t; }
    void picked(int was) /* a new engine was chosen: Classic with Shape untouched starts on the picked wave, HyperSaw with the style untouched starts on its own unison style */
    {
        if (b.key.length() != 5 || ! b.key.endsWith(".eng")) return; const int now = (int) std::lround(b.get()); if (now == was || (now != 4 && now != 8)) return;
        const int ci = pidx((b.key.substring(0, 1) + (now == 4 ? ".csh" : ".us")).toStdString()); if (ci < 0) return; const float cur = ed.proc.paramValue(ci); if (now == 4 ? std::abs(cur - .5f) > 1e-6f : cur > .5f) return;
        if (auto* q = ed.proc.apvts.getParameter(kParams[ci].id)) { q->beginChangeGesture(); q->setValueNotifyingHost(q->convertTo0to1(now == 4 ? 0.f : 6.f)); q->endChangeGesture(); }
    }
    juce::String unused() const /* why this control does nothing with the chosen engine, style or mod type; empty when it works */
    {
        if (c == nullptr || c->grp < 1 || c->grp > 3 || b.key.length() < 4 || b.key[1] != '.') return {}; const auto k = b.key.substring(2); if (k != "uv" && k != "ud" && k != "us" && k != "usp" && k != "ub" && k != "ma" && k != "ms" && k != "fb") return {};
        auto pv = [this](const char* n) { return (int) ed.proc.paramValue(pidx((b.key.substring(0, 2) + n).toStdString())); }; const int e = pv("eng"), us = pv("us"), m = pv("mm"); const bool uni = ! (e == 2 || e == 3 || e == 5 || e == 6), fmNo = (m == 1 || m == 4) && (e == 2 || e == 3);
        if (k == "ub") return ! uni ? "Not used by this engine." : us == 1 || us == 2 || us == 6 ? "" : "Blend works in the Supersaw, JP Super and HyperSaw styles only.";
        if (k == "ma") return fmNo ? "FM does nothing on this engine: use AM or Ring mod." : m == 0 ? "Pick a Mod type first." : "";
        if (k == "ms") return m == 0 || fmNo ? "Pick a Mod type first." : "";
        if (k == "fb") return e == 0 || e == 4 || e >= 7 ? "" : "Not used by this engine.";
        return uni ? "" : "Not used by this engine: it plays one voice per note. Use Stack for more.";
    }
    void setV(double v) { if (b.valid()) { b.set(juce::jlimit(b.mn, b.mx, v)); } }
    void paint(juce::Graphics& g) override;
    void paintDisplay(juce::Graphics& g, juce::Rectangle<float> r);
    juce::Point<float> envNode[3]; double envT = 0, envDragT = 0; int envHov = 0, envDrag = 0; juce::Rectangle<float> envR; // ADSR nodes for dragging
    static juce::String fmtMs(double ms) { return ms >= 1000 ? (ms >= 10000 ? juce::String((int) std::lround(ms / 1000)) : juce::String(ms / 1000, 2)) + " s" : ms < 10 ? juce::String(ms, 1) + " ms" : juce::String((int) std::lround(ms)) + " ms"; }
    static juce::String fmtBeat(double ms, double bpm) { const double q = 60000.0 / std::max(20.0, bpm > 0 ? bpm : 120.0) / 16; int u = (int) std::lround(ms / q); if (u <= 0) return "0"; if (u % 64 == 0) return juce::String(u / 64) + (u == 64 ? " bar" : " bars"); int d = 64; while (u % 2 == 0 && d > 1) { u /= 2; d /= 2; } return juce::String(u) + "/" + juce::String(d); }
    bool adsrEditable() const { return c != nullptr && c->a == 5 && ed.envMode() == 0 && ed.envSel >= 1; }
    int envNear(juce::Point<float> q) const { int best = 0; float bd = 10; for (int k = 0; k < 3; ++k) { const float dd = envNode[k].getDistanceFrom(q); if (dd < bd) { bd = dd; best = k + 1; } } return best; }
    void envDragTo(juce::Point<float> q)
    {
        const juce::String e = "e" + juce::String(ed.envSel) + "."; const double ms = std::max(0.0, (q.x - envR.getX()) / std::max(1.f, envR.getWidth() - 1) * envDragT);
        auto lim = [&](const juce::String& k, double v) { if (auto* pp = ed.proc.apvts.getParameter((e + k).replaceCharacter('.', '_'))) { const auto rg = pp->getNormalisableRange(); return juce::jlimit((double) rg.start, (double) rg.end, v); } return v; };
        const double a = pvk(e + "a"), hd = pvk(e + "h"), d = pvk(e + "d");
        if (envDrag == 1) setK(e + "a", lim("a", ms));
        else if (envDrag == 2) { setK(e + "d", lim("d", ms - a - hd)); setK(e + "s", juce::jlimit(0.0, 1.0, (double) ((envR.getBottom() - 11 - q.y) / std::max(1.f, envR.getHeight() - 27)))); }
        else if (envDrag == 3) { const double ea = std::min(a, 4000.0), eh = std::min(hd, 2000.0), ed2 = std::min(d, 4000.0), sus = std::max(120.0, (ea + eh + ed2) * .35); setK(e + "r", lim("r", ms - (ea + eh + ed2 + sus))); }
        repaint();
    }
    double pvk(const juce::String& k) const { const int i = pidx(k.toStdString()); return i >= 0 ? (double) ed.proc.paramValue(i) : 0.0; }
    double dispSig() const; // changes when the picture of a display has to be drawn again
    void setK(const juce::String& k, double v) { if (auto* p = ed.proc.apvts.getParameter(k.replaceCharacter('.', '_'))) p->setValueNotifyingHost(p->convertTo0to1((float) v)); }
    void padDrag(const juce::MouseEvent& e);
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override { if (type == 'c' && smpDrag >= 0) { smpEnd(); return; } if (type == 'c') { envDrag = 0; envDragT = 0; se.up(); return; } if (type == 'h') { if (ed.dragSrc.isNotEmpty()) ed.dragEnd(e.getEventRelativeTo(getParentComponent()).position); return; }
        if ((type == 'k' || type == 'f') && b.valid() && dragging) { b.end(); dragging = false; } if (type == 'w' && c && c->a == 0) { wheelV = 0; ed.proc.midiFromUi(juce::MidiMessage::pitchWheel(1, 8192)); repaint(); } }
    static std::optional<double>& clipVal() { static std::optional<double> v; return v; } // value copied with the right-click menu, shared by all controls
    void typeValue()
    {   // double click on a knob's value: type a number (units and k for thousands are understood)
        if (!b.valid()) return; auto* aw = new juce::AlertWindow(b.label.isNotEmpty() ? b.label : juce::String("Value"), "Type a value (now " + b.text(b.get()) + "):", juce::MessageBoxIconType::NoIcon, this);
        aw->addTextEditor("v", b.text(b.get())); aw->addButton("Set", 1, juce::KeyPress(juce::KeyPress::returnKey)); aw->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
        juce::Component::SafePointer<Widget> self(this);
        aw->enterModalState(true, juce::ModalCallbackFunction::create([self, aw](int r) { if (self == nullptr || r != 1) return; auto& B = self->b; const auto t = aw->getTextEditorContents("v").trim().toLowerCase(); if (t.isEmpty()) return;
            double v = t.retainCharacters("-0123456789.").getDoubleValue(); const juce::String rest = t.removeCharacters("-0123456789. ");
            if (rest.startsWith("k")) v *= 1000; else if (rest == "s" && B.unit == " ms") v *= 1000; else if (rest.startsWith("%") || (B.mx - B.mn <= 2 && B.unit.isEmpty() && std::abs(v) > 2)) v /= 100;
            B.begin(); B.set(juce::jlimit(B.mn, B.mx, v)); B.end(); self->repaint(); }), true);
    }
    void mouseDoubleClick(const juce::MouseEvent& e) override { if (type == 'k' && b.valid() && c->b > 0 && e.position.y >= c->b / 10.f - 2) { typeValue(); return; } if (smpMode()) { ed.showSampleEditor(ed.oscOf(c->grp)); return; } if (drawMode()) { se.key = drawKey(); se.dbl(e, area()); repaint(); return; } if ((type == 'k' || type == 'f') && b.valid()) { b.begin(); b.set(b.def); b.end(); } }
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w) override {
        if (type == 'M' && hotR >= 0 && hotC >= 0) { bool any = false; for (auto& s2 : ed.proc.slots) if (Ed::rowOf(s2.d) == hotR && s2.s == srcId(hotC)) { s2.a = juce::jlimit(-1.0, 1.0, s2.a + (w.deltaY > 0 ? .05 : -.05)); any = true; } if (any) { ed.proc.commitSlots(); repaint(); } return; }
        if ((type == 'k' || type == 'f') && b.valid()) { b.begin(); b.set(b.fromN(b.toN(b.get()) + w.deltaY * .15)); b.end(); } }
    void menuFor(juce::StringArray items, int current, std::function<void(int)> fn)
    {
        juce::PopupMenu m; for (int i = 0; i < items.size(); ++i) m.addItem(i + 1, items[i], true, i == current);
        m.setLookAndFeel(&getLookAndFeel()); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [fn](int r) { if (r > 0) fn(r - 1); });
    }
    float hoverX = -1; // mouse x over a frequency display, -1 when the mouse is elsewhere
    void mouseMove(const juce::MouseEvent& e) override { if (type == 'c' && adsrEditable()) { const int h = envNear(e.position); if (h != envHov) { envHov = h; setMouseCursor(h ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor); repaint(); } } if (type == 'c' && (c->a == 3 || c->a == 6 || c->a == 8)) { hoverX = e.position.x; repaint(); } if (drawMode()) { se.key = drawKey(); if (se.move(e.position, area())) repaint(); return; } if (type == 'M') { const int cc2 = (int) ((e.position.x - ox()) / c->lfs), rr2 = (int) ((e.position.y - oy()) / c->vfs); if (cc2 != hotC || rr2 != hotR) { hotC = cc2; hotR = rr2; repaint(); } } }
    void mouseExit(const juce::MouseEvent&) override { if (hoverX >= 0) { hoverX = -1; repaint(); } if (type == 'M') { hotC = hotR = -1; repaint(); } }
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
    const bool soft = type != 'l' && unused().isNotEmpty(); // does nothing right now: dimmed, the info bubble says why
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
            paintText(g, (c ? juce::String::fromUTF8(c->label) : b.label).toUpperCase(), rc(-10, ly - 1, (float) getWidth() + 20, fpx(lfs) + 3), cDim.interpolatedWith(cText, .72f).withMultipliedAlpha(al), font(lfs, 400, false, .1f));
            paintText(g, b.text(v).removeCharacters(" "), rc(-10, vy - 1, (float) getWidth() + 20, fpx(vfs) + 3), cGold.withMultipliedAlpha(al), font(vfs, 600));
            break;
        }
        case 's': case 'T': case 'd': case 'I':
        {
            paintBox(g, r, cBtn.withMultipliedAlpha(al), cLine.withMultipliedAlpha(al));
            juce::String t = type == 'I' ? (ed.proc.smp[ed.oscOf(c->grp)] ? (ed.proc.smpPath[ed.oscOf(c->grp)].startsWith("builtin:") ? juce::String("") : juce::String("File: ")) + juce::String(ed.proc.smp[ed.oscOf(c->grp)]->name) : juce::String("No sample")) : type == 'T' ? ((int) ed.proc.paramValue(idx().osc[ed.oscOf(c->grp)].eng) == 3 ? juce::String(kAlgNames[juce::jlimit(0, kAlgCount - 1, (int) ed.proc.paramValue(idx().osc[ed.oscOf(c->grp)].alg))]) : ed.proc.tableName(ed.oscOf(c->grp))) : type == 'd' ? (ed.proc.demos.empty() ? juce::String("No demo") : ed.proc.demos[(size_t) juce::jlimit(0, (int) ed.proc.demos.size() - 1, ed.proc.demoSel.load())].name) : (b.valid() ? b.text(b.get()) : juce::String());
            if (type == 's' && b.key.endsWith(".ms")) t = "by " + t; if (b.key == "bendr") t = "Bend " + t;
            paintText(g, t, r.withTrimmedLeft(8).withTrimmedRight(18), cText.withMultipliedAlpha(al), font(12), juce::Justification::centredLeft);
            juce::Path ch; const float ax = r.getRight() - 12, ay = r.getCentreY() - 2; ch.startNewSubPath(ax - 4, ay); ch.lineTo(ax, ay + 4); ch.lineTo(ax + 4, ay); g.setColour(cText.withMultipliedAlpha(al)); g.strokePath(ch, juce::PathStrokeType(1.8f));
            break;
        }
        case 'g': case 'G': case 'N': case 'L': case 'X': case 'V': case 'F':
        {
            int cur = 0; if (type == 'g' && b.valid()) cur = (int) std::lround(b.get()); else if (type == 'F') cur = ed.fSel - 1; else if (type == 'G') cur = ed.oscSel[c->grp - 1]; else if (type == 'N') cur = ed.envSel - 1; else if (type == 'L') cur = ed.proc.seq.len / 4 - 1; else if (type == 'X') cur = ed.padSel; else if (type == 'V') cur = ed.matrixList ? 1 : 0;
            g.saveState(); juce::Path clip; clip.addRoundedRectangle(r, 5.f); g.reduceClipRegion(clip);
            for (int i = c->a; i < c->b; ++i) { const auto& ce = kCells[i]; const auto cr = rc(ce.x - (float) getX(), ce.y - (float) getY(), ce.w, ce.h); const bool on = i - c->a == cur; g.setColour((on ? cSelBg : cBtn).withMultipliedAlpha(al)); g.fillRect(cr); paintText(g, juce::String::fromUTF8(ce.s), cr, (on ? cMist : cDim).withMultipliedAlpha(al), font(11, 600, false, .2f)); }
            g.restoreState(); g.setColour(cLine.withMultipliedAlpha(al)); g.drawRoundedRectangle(r.reduced(.5f), 5.f, 1.f);
            break;
        }
        case 'P': { paintBox(g, r, cBtn, cLine); paintText(g, c->a < 0 ? "<" : ">", r, cText, font(12)); break; } // step a menu one item back or forward
        case 't': { const bool on = b.valid() && b.get() >= .5; paintBox(g, r, on ? cSelBg : cBtn, on ? cLilac : cLine); paintText(g, c ? juce::String::fromUTF8(c->label) : b.label, r, on ? cMist : cText, font(on ? 11.f : 12.f)); break; }
        case 'l': { const bool on = b.valid() && b.get() >= .5; juce::ColourGradient gr(on ? juce::Colour(0xffb8ffc9) : juce::Colour(0xffffb8b8), r.getX() + r.getWidth() * .35f, r.getY() + r.getHeight() * .35f, on ? juce::Colour(0xff2fe07a) : juce::Colour(0xffd92c2c), r.getRight(), r.getBottom(), true);
            if (on) { g.setColour(juce::Colour(0x553be07a)); g.fillEllipse(r.expanded(3)); } g.setGradientFill(gr); g.fillEllipse(r); break; }
        case 'a':
        {
            const int id = c->a; juce::String t = juce::String::fromUTF8(c->label); bool lit = t == "Save"; float a2 = 1.f; auto& P = ed.proc;
            if (id == 40) lit = ed.fLink; else if (id == 27) { lit = P.demoOn.load(); t = lit ? "Stop demo" : "Play demo"; } else if (id == 28) lit = P.muted[juce::jlimit(0, 10, c->b)].load(); else if (id == 29) lit = P.solo[juce::jlimit(0, kNTk - 1, c->b)].load();
            else if (id == 42) t = "Say: " + P.sayText[ed.oscOf(c->grp)];
            else if (id == 21) a2 = P.histPos > 0 ? 1.f : .35f; else if (id == 22) a2 = P.histPos + 1 < (int) P.hist.size() ? 1.f : .35f;
            paintBox(g, r, lit ? (id == 28 ? cPink.withAlpha(.35f) : id == 29 ? cGold.withAlpha(.3f) : cSelBg) : cBtn, lit ? (id == 28 ? cPink : id == 29 ? cGold : cLilac) : cLine);
            const float cx = r.getCentreX(), cy = r.getCentreY();
            if (id == 20) { const float q = 6.5f; juce::Path h; h.startNewSubPath(cx, cy + q * .95f); h.cubicTo(cx - q * 1.7f, cy - q * .1f, cx - q * .8f, cy - q * 1.3f, cx, cy - q * .4f); h.cubicTo(cx + q * .8f, cy - q * 1.3f, cx + q * 1.7f, cy - q * .1f, cx, cy + q * .95f); h.closeSubPath(); if (P.isFav(P.patchName)) { g.setColour(cPink); g.fillPath(h); } else { g.setColour(cText); g.strokePath(h, juce::PathStrokeType(1.4f)); } }
            else if (id == 21 || id == 22) { const float m = id == 21 ? 1.f : -1.f; juce::Path p; p.startNewSubPath(cx + m * 6, cy + 5); p.quadraticTo(cx + m * 6, cy - 3, cx - m * 3, cy - 3); g.setColour(cText.withAlpha(a2)); g.strokePath(p, juce::PathStrokeType(1.7f)); juce::Path hd; hd.addTriangle(cx - m * 7.5f, cy - 3, cx - m * 3, cy - 7, cx - m * 3, cy + 1); g.fillPath(hd); }
            else if (id == 48) { g.setColour(cText.withAlpha(.85f)); g.drawEllipse(cx - 6, cy - 6, 9, 9, 1.7f); g.drawLine(cx + 2, cy + 2, cx + 6, cy + 6, 2.f); }
            else paintText(g, t, r, lit ? cMist : cText, font(r.getHeight() < 19 ? 11.f : 12.f));
            break;
        }
        case 'b': { const bool on = ed.page == c->a; g.setColour(on ? cBtn : cPanel); g.fillRoundedRectangle(r, 6.f); g.setColour(on ? cLilac : cLine); g.drawRoundedRectangle(r.reduced(.5f), 6.f, 1.f);
            static const char* names[8] = {"SOUND", "FILTER", "MATRIX", "FX", "MIXER", "ARP", "WAVE LAB", "PRESETS"}; paintText(g, names[c->a], r, on ? cAcc : cDim, font(14, 700, false, 1.2f)); break; }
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
            const juce::String src(hkey()); const auto col = srcColour(src); const bool round = c->a == 1;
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
    else if (kind == 2) // scope: steady trigger on a rising zero crossing, fine grid, filled glow trace, right channel ghost, peak in dB (same as the mockup)
    {
        const float mid = r.getCentreY(), amp = r.getHeight() / 2 - 5, W = r.getWidth(); const int sp = P.engine->sp; const float* L = P.engine->scL; const float* R = P.engine->scR; const int n = 1024;
        auto at = [&](const float* a, int i) { return a[(sp - n + i + 4096) & 2047]; };
        { juce::ColourGradient bg(cDisp, 0, r.getY(), cDisp, 0, r.getBottom(), false); bg.addColour(.5, juce::Colour::fromRGBA(40, 44, 60, 90)); g.setGradientFill(bg); g.fillRect(r); }
        g.setColour(cGrid.withMultipliedAlpha(.55f)); for (int i = 1; i < 8; ++i) g.fillRect(r.getX() + std::round(W * i / 8), r.getY(), 1.f, r.getHeight()); for (float q : { -.5f, .5f }) g.fillRect(r.getX(), std::round(mid - q * amp), W, 1.f);
        g.setColour(cGrid); g.fillRect(r.getX(), std::round(mid), W, 1.f); for (float x = 0; x < W; x += 4) g.fillRect(r.getX() + x, std::round(mid) - 1, 1.f, 3.f);
        int t0 = 0; for (int i = 1; i < n / 2; ++i) if (at(L, i - 1) <= 0 && at(L, i) > 0) { t0 = i; break; } const int span = std::min(n - t0, 384);
        auto trace = [&](const float* a) { juce::Path p; for (int x = 0; x < (int) W; ++x) { const float v = at(a, t0 + (int) (x / W * span)); const float y = mid - juce::jlimit(-1.f, 1.f, v) * amp; if (x) p.lineTo(r.getX() + x, y); else p.startNewSubPath(r.getX(), y); } return p; };
        float pk = 0; for (int i = 0; i < n; ++i) pk = std::max({ pk, std::abs(at(L, i)), std::abs(at(R, i)) });
        g.setColour(cLilac.withAlpha(.35f)); g.strokePath(trace(R), juce::PathStrokeType(1.f));
        auto pl = trace(L); { juce::Path f = pl; f.lineTo(r.getRight(), mid); f.lineTo(r.getX(), mid); f.closeSubPath(); juce::ColourGradient fg(cAcc.withAlpha(.22f), 0, mid - amp, cAcc.withAlpha(.22f), 0, mid + amp, false); fg.addColour(.5, cAcc.withAlpha(.02f)); g.setGradientFill(fg); g.fillPath(f); }
        g.setColour(cAcc.withAlpha(.25f)); g.strokePath(pl, juce::PathStrokeType(4.f)); g.setColour(cAcc); g.strokePath(pl, juce::PathStrokeType(1.4f));
        static float hold = 0; static juce::uint32 holdT = 0; const auto now = juce::Time::getMillisecondCounter(); if (pk >= hold || now - holdT > 900) { hold = pk; holdT = now; }
        g.setFont(font(8, 400, true)); g.setColour(hold > .98f ? cPink : cDim); g.drawText(hold > 1.0e-4f ? juce::String(20 * std::log10(hold), 1) + " dB" : juce::String("-inf"), juce::Rectangle<float>(r.getRight() - 60, r.getY() + 1, 57, 10), juce::Justification::centredRight, false);
        g.setColour(cDim); g.drawText("L", juce::Rectangle<float>(r.getX() + 3, r.getY() + 1, 8, 10), juce::Justification::centredLeft, false); g.setColour(cLilac); g.drawText("R", juce::Rectangle<float>(r.getX() + 11, r.getY() + 1, 8, 10), juce::Justification::centredLeft, false);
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
    else if (kind == 4 && smpMode()) // engine Sample or Granular: the waveform of the zone C4 plays, Start and End, the loop part, the grain position (same as the mockup)
    {
        const int o = ed.oscOf(c->grp); const auto& I = idx(); const whisker::Sample* sb = P.smp[o].get(); const float W = r.getWidth(), H = r.getHeight();
        if (sb == nullptr || sb->z.empty()) paintText(g, "Drop audio files here, or pick a sample in the menu below", r, cDim, font(11, 400, true), juce::Justification::centred);
        else
        {
            const whisker::SZone& Z = *smpShown(sb); const int n = (int) Z.d.size(); const float mid = r.getY() + H / 2 + 6, amp = H / 2 - 10; const int iw = (int) W;
            if (pkFor != (const void*) &Z || pkW != iw) { pkFor = &Z; pkW = iw; pk.assign((size_t) iw * 2, 0.f); for (int x = 0; x < iw; ++x) { float lo = 0, hi = 0; const int a = (int) std::floor((double) x * n / iw), e2 = std::max(a + 1, (int) std::floor((double) (x + 1) * n / iw)); for (int i = a; i < e2 && i < n; ++i) { lo = std::min(lo, Z.d[(size_t) i]); hi = std::max(hi, Z.d[(size_t) i]); } pk[(size_t) x * 2] = lo; pk[(size_t) x * 2 + 1] = hi; } }
            const int eng = (int) P.paramValue(I.osc[o].eng), lp = (int) P.paramValue(I.osc[o].sloop); const auto M = whisker::smpRegion(Z, P.paramValue(I.osc[o].sst), P.paramValue(I.osc[o].sen), P.paramValue(I.osc[o].sls), P.paramValue(I.osc[o].sle));
            auto X = [&](double p) { return r.getX() + (float) (p / (n - 1) * W); };
            if (eng == 1) { g.setColour(juce::Colours::black.withAlpha(.35f)); g.fillRect(juce::Rectangle<float>(r.getX(), r.getY(), X(M.st) - r.getX(), H)); g.fillRect(juce::Rectangle<float>(X(M.en), r.getY(), r.getRight() - X(M.en), H));
                if (lp > 0 && M.lp) { g.setColour(juce::Colour(32, 210, 170).withAlpha(.13f)); g.fillRect(juce::Rectangle<float>(X(M.ls), r.getY() + 12, X(M.le) - X(M.ls), H - 12)); } }
            g.setColour(cAcc); for (int x = 0; x < iw; ++x) g.fillRect(r.getX() + x, mid - pk[(size_t) x * 2 + 1] * amp, 1.f, std::max(1.f, (pk[(size_t) x * 2 + 1] - pk[(size_t) x * 2]) * amp + 1));
            auto ln = [&](double p, juce::Colour col, const char* lab) { const float x = std::round(X(p)); g.setColour(col); g.fillRect(x, r.getY() + 12, 1.f, H - 12); g.setFont(font(9, 400, true)); g.drawText(lab, juce::Rectangle<float>(std::min(r.getRight() - 10, x + 2), r.getY() + 13, 10, 10), juce::Justification::centredLeft, false); };
            if (eng == 1) { ln(M.st, juce::Colours::white, "S"); ln(M.en, juce::Colours::white, "E"); if (lp > 0) { ln(M.ls, juce::Colour(32, 210, 170), "L"); ln(M.le, juce::Colour(32, 210, 170), "L"); } }
            else ln(P.paramValue(I.osc[o].gp) * (n - 1), juce::Colour(255, 95, 176), "G");
            paintText(g, juce::String(sb->name) + (sb->z.size() > 1 ? "  " + juce::String((int) sb->z.size()) + " zones" : juce::String()) + "  " + juce::String(n / Z.sr, 2) + " s", rc(r.getX() + 6, r.getY() + 2, W - 12, 11), cDim, font(10, 400, true), juce::Justification::centredLeft);
        }
    }
    else if (kind == 4 && ((int) P.paramValue(idx().osc[ed.oscOf(c->grp)].eng) == 4 || (int) P.paramValue(idx().osc[ed.oscOf(c->grp)].eng) == 8) && P.clsTabs[0] && P.clsTabs[1] && P.clsTabs[2]) // engine Classic: two cycles of the wave it plays (same tables and maths as the engine; mockup drawClassic)
    {
        const int o = ed.oscOf(c->grp); const auto& I = idx(); const double sh = P.paramValue(I.osc[o].csh), pw = P.paramValue(I.osc[o].cpw) / 100; const int wv = juce::jlimit(0, 63, (int) P.paramValue(I.osc[o].cwv) - 1);
        const whisker::Table* TS = wv < 32 ? P.clsTabs[0] : P.clsTabs[1]; const whisker::Table* SW = P.clsTabs[2];
        auto rd = [](const whisker::Table* T, int f, double q) { const float* A = T->frame(3, f); const double ix = q * 2048; const int i0 = (int) ix; const double fq = ix - i0; return A[i0] + (A[i0 + 1] - A[i0]) * fq; };
        g.setColour(cGrid.withAlpha(.6f)); g.fillRect(r.getX(), r.getCentreY(), r.getWidth(), 1.f); juce::Path pth;
        const bool hs = (int) P.paramValue(I.osc[o].eng) == 8; const double hr = 1 + P.paramValue(I.osc[o].hsy) * 7, hb = P.paramValue(I.osc[o].hsb), hg = 1 / (1 + .5 * hb); /* HyperSaw: one saw with its sync and sub */
        for (int i = 0; i < 512; ++i) { const double q = std::fmod(i / 512.0 * 2, 1.0), sw = rd(SW, 31, q); double y;
            if (hs) y = (rd(SW, 31, std::fmod(q * hr, 1.0)) + hb * rd(SW, 31, i / 512.0)) * hg; else if (sh <= .5) { const double sp = rd(TS, wv & 31, q), x = sh * 2; y = sp + (sw - sp) * x * x * x; } else { const double pl = (sw - rd(SW, 31, std::fmod(q + pw, 1.0))) * .5; y = sw + (pl - sw) * (sh - .5) * 2; }
            const float X = r.getX() + 6 + i / 511.f * (r.getWidth() - 12), Y = r.getCentreY() - (float) y * (r.getHeight() / 2 - 14); if (i) pth.lineTo(X, Y); else pth.startNewSubPath(X, Y); }
        g.setColour(cAcc); g.strokePath(pth, juce::PathStrokeType(1.5f));
        const int wn = wv + 1, pwi = juce::roundToInt(pw * 100);
        const juce::String lab = sh < .02 ? "wave " + juce::String(wn) : sh < .48 ? "wave " + juce::String(wn) + " to saw" : sh <= .52 ? juce::String("saw") : sh > .98 ? "pulse " + juce::String(pwi) + "%" : "saw to pulse " + juce::String(pwi) + "%";
        g.setColour(cText.withAlpha(.6f)); g.setFont(font(9)); g.drawText(hs ? "HyperSaw: sync " + juce::String(juce::roundToInt(P.paramValue(I.osc[o].hsy) * 100)) + "%, sub " + juce::String(juce::roundToInt(hb * 100)) + "%" : "Classic: " + lab, r.withTrimmedLeft(5).withHeight(14), juce::Justification::centredLeft);
    }
    else if (kind == 4 && (int) P.paramValue(idx().osc[ed.oscOf(c->grp)].eng) >= 9) /* engines VA Algo and Retro Chip: two cycles of the real engine code, kept until a knob moves (mockup drawVa) */
    {
        const int o = ed.oscOf(c->grp); const auto& I = idx(); const bool chip = (int) P.paramValue(I.osc[o].eng) == 10; const int al = chip ? whisker::kVaBase + juce::jlimit(0, whisker::kChipCount - 1, (int) P.paramValue(I.osc[o].chp)) : juce::jlimit(0, whisker::kVaBase - 1, (int) P.paramValue(I.osc[o].vat)); const double A = P.paramValue(chip ? I.osc[o].cha : I.osc[o].vaa), B = P.paramValue(chip ? I.osc[o].chb : I.osc[o].vab);
        static thread_local juce::String lastV[6]; static thread_local std::vector<float> wv[6]; const juce::String key = juce::String(al) + "|" + juce::String(A, 3) + "|" + juce::String(B, 3);
        if (lastV[o] != key || wv[o].empty()) { lastV[o] = key; auto V = std::make_unique<whisker::VaState>(); std::vector<float> w(512); double ph[16] = {}, inc[16], gg[16]; for (int i = 0; i < 16; ++i) { inc[i] = 1 / 256.0; gg[i] = 1; }
            V->ctl(al, A, B, 1 / 256.0, 44100); V->ctl(al, A, B, 1 / 256.0, 44100); for (int i = 0; i < 1024 + 19; ++i) { V->run(ph, inc, 1, gg, gg, 1, 0, 44100); if (i >= 512 + 19) w[(size_t) (i - 531)] = (float) V->L; } float m = 1; for (float v : w) m = std::max(m, std::abs(v)); for (float& v : w) v /= m; wv[o] = w; }
        g.setColour(cGrid.withAlpha(.6f)); g.fillRect(r.getX(), r.getCentreY(), r.getWidth(), 1.f); juce::Path pth;
        for (int i = 0; i < 512; ++i) { const float X = r.getX() + 6 + i / 511.f * (r.getWidth() - 12), Y = r.getCentreY() - wv[o][(size_t) i] * (r.getHeight() / 2 - 14); if (i) pth.lineTo(X, Y); else pth.startNewSubPath(X, Y); }
        g.setColour(cAcc); g.strokePath(pth, juce::PathStrokeType(1.5f));
        g.setColour(cText.withAlpha(.6f)); g.setFont(font(9)); g.drawText(juce::String(whisker::kVaNames[al]) + (chip ? juce::String(" (") + whisker::kChipCon[al - whisker::kVaBase] + ")" : juce::String()) + ": A " + whisker::kVaAB[al][0] + ", B " + whisker::kVaAB[al][1], r.withTrimmedLeft(5).withHeight(14), juce::Justification::centredLeft);
    }
    else if (kind == 4 && (int) P.paramValue(idx().osc[ed.oscOf(c->grp)].eng) == 3 && (int) P.paramValue(idx().osc[ed.oscOf(c->grp)].alg) == 7) // Speech: the loudness of the whole text said once at a low note (real engine code)
    {
        const int o = ed.oscOf(c->grp); const auto& I = idx(); const double sh = P.paramValue(I.osc[o].ash), md = P.paramValue(I.osc[o].amd); const juce::String key = P.sayText[o] + "|" + juce::String(sh, 3) + "|" + juce::String(md, 3);
        static thread_local juce::String lastKey[6]; static thread_local std::vector<float> cache[6];
        if (lastKey[o] != key || cache[o].empty()) { lastKey[o] = key; const double sr = 44100, f = sr / 256; auto Pg = spCompile(P.sayText[o].toStdString()); SpVoice V; V.start(&Pg, &Pg.segA[0], 48, 0); std::vector<float> w(512, 0.f); int n = 0;
            for (int i = 0; i < (int) (sr * 4) && V.i < V.b; ++i) { const float v = (float) std::abs(V.tick(&Pg, sh, md, f / sr, sr, false)); ++n; const int j = std::min(511, (int) std::floor(i / (sr * 4) * 512)); if (v > w[(size_t) j]) w[(size_t) j] = v; }
            const int used = std::max(1, (int) std::ceil(n / (sr * 4) * 512)); std::vector<float> out(512); float m = 1e-9f; for (int i = 0; i < 512; ++i) { out[(size_t) i] = w[(size_t) std::min(used - 1, i * used / 512)]; m = std::max(m, out[(size_t) i]); } for (auto& v : out) v /= m; cache[o] = out; }
        g.setColour(cAcc); const float bw = std::max(1.f, (r.getWidth() - 12) / 512.f);
        for (int i = 0; i < 512; ++i) { const float hh = cache[o][(size_t) i] * (r.getHeight() / 2 - 14); g.fillRect(r.getX() + 6 + i * (r.getWidth() - 12) / 512.f, r.getCentreY() - hh, bw, std::max(1.f, hh * 2)); }
        g.setColour(cText.withAlpha(.6f)); g.setFont(font(9)); g.drawText("Speech: " + P.sayText[o], r.withTrimmedLeft(5).withHeight(14), juce::Justification::centredLeft);
    }
    else if (kind == 4 && (int) P.paramValue(idx().osc[ed.oscOf(c->grp)].eng) == 3) // engine Algorithm: what it plays, run with the real engine code (4 cycles at a low note; String and Modal show their decay)
    {
        const int o = ed.oscOf(c->grp); const auto& I = idx(); const int a = (int) P.paramValue(I.osc[o].alg); const double sh = P.paramValue(I.osc[o].ash), md = P.paramValue(I.osc[o].amd);
        static thread_local std::unique_ptr<AlgState> st; if (st == nullptr) st = std::make_unique<AlgState>(); const double sr = 44100, f = sr / 256; st->init(48, 0); st->ctl(a, sh, md, f, sr);
        std::vector<float> w(1024); float m = 1e-9f; for (auto& v : w) { v = (float) st->tick(a, sh, md, f / sr); m = std::max(m, std::abs(v)); }
        g.setColour(cGrid); g.fillRect(r.getX(), r.getCentreY(), r.getWidth(), 1.f); juce::Path p;
        for (int i = 0; i < 1024; ++i) { const float X = r.getX() + 6 + i / 1023.f * (r.getWidth() - 12), Y = r.getCentreY() - w[(size_t) i] / m * (r.getHeight() / 2 - 14); if (i) p.lineTo(X, Y); else p.startNewSubPath(X, Y); }
        g.setColour(cAcc); g.strokePath(p, juce::PathStrokeType(1.5f));
        g.setColour(cText.withAlpha(.6f)); g.setFont(font(9)); g.drawText(juce::String("Algorithm: ") + kAlgNames[juce::jlimit(0, kAlgCount - 1, a)], r.withTrimmedLeft(5).withHeight(14), juce::Justification::centredLeft);
    }
    else if (kind == 4) // wavetable: every frame stacked towards the back, the playing frame lit (same geometry as the mockup)
    {
        const int o = ed.oscOf(c->grp); const auto& I = idx(); const Table* t = P.tablePtr(o); if (t == nullptr) t = P.tables.get(juce::jlimit(0, kNumTables - 1, P.tableOf(o)), P.paramValue(I.osc[o].sw), P.paramValue(I.osc[o].sk));
        const float W = r.getWidth(), H = r.getHeight(), A = H * .2f, base = H - 6 - A - 3, rise = H - 12 - 2 * A - 8, w = W * .78f, sx = W * .18f; const int nf = kTableFrames;
        const float fp = P.paramValue(I.osc[o].pos) * (nf - 1); const int f0 = juce::jlimit(0, nf - 1, (int) fp), f1 = juce::jmin(nf - 1, f0 + 1); const float fx = fp - f0;
        const float lv = P.voicesOn.load() > 0 ? juce::jlimit(0.f, 1.f, P.outL.load() * 2.f) : 0.f;
        // what the oscillator plays: the warps on top of the table (Spec and Smear are already in the table), then the unison ghosts
        const int w1 = (int) P.paramValue(I.osc[o].w1), w2 = (int) P.paramValue(I.osc[o].w2); const double a1 = P.paramValue(I.osc[o].w1a), a2 = P.paramValue(I.osc[o].w2a);
        auto rd = [&](const float* fr, int i) { double q = std::min(.99999, i / 128.0); if (wIsPh(w1) && a1 > 0) q = wph(w1, a1, q); if (wIsPh(w2) && a2 > 0) q = wph(w2, a2, q); q -= std::floor(q); double s = fr[(int) (q * 2047)]; if (wIsAmp(w1) && a1 > 0) s = wamp(w1, a1, s, q); if (wIsAmp(w2) && a2 > 0) s = wamp(w2, a2, s, q); s *= wwin(w1, a1, i / 128.0) * wwin(w2, a2, i / 128.0); return (float) s; };
        if (t != nullptr)
        {
            for (int f = nf - 1; f >= 0; --f)
            {
                const float d = f - fp, near = std::exp(-d * d / 5), oxx = r.getX() + 8 + ((float) f / nf) * sx, oyy = r.getY() + base - ((float) f / nf) * rise; const float* fr = t->frame(0, f);
                juce::Path p; for (int i = 0; i <= 128; ++i) { const float x = oxx + i / 128.f * w, y = oyy - rd(fr, i) * A; if (i) p.lineTo(x, y); else p.startNewSubPath(x, y); }
                g.setColour(cLilac.withAlpha(juce::jmin(1.f, .2f + .35f * f / nf + .55f * near * (.5f + .5f * lv)))); g.strokePath(p, juce::PathStrokeType(1.f));
            }
            const float oxx = r.getX() + 8 + (fp / nf) * sx, oyy = r.getY() + base - (fp / nf) * rise; const float* a = t->frame(0, f0); const float* b2 = t->frame(0, f1);
            auto wv = [&](int i) { return rd(a, i) * (1 - fx) + rd(b2, i) * fx; };
            { const int nu = juce::jmin(8, (int) P.paramValue(I.osc[o].uv)); const double dt = P.paramValue(I.osc[o].ud); const double tt = juce::Time::getMillisecondCounterHiRes() * .001; if (nu > 1 && dt > 0) for (int u = 0; u < nu; ++u) { const double sh = ((double) u / (nu - 1) - .5) * dt * .35 * std::sin(tt * .7 + u * 1.3);
                juce::Path gp; for (int i = 0; i <= 128; ++i) { const int ii = (((int) std::lround(i + sh * 128)) % 128 + 128) % 128; const float x = oxx + i / 128.f * w, y = oyy - wv(ii) * A; if (i) gp.lineTo(x, y); else gp.startNewSubPath(x, y); } g.setColour(cAcc.withAlpha(.22f)); g.strokePath(gp, juce::PathStrokeType(1.f)); } } // unison: the detuned copies drift against each other
            juce::Path p; for (int i = 0; i <= 128; ++i) { const float x = oxx + i / 128.f * w, y = oyy - wv(i) * A; if (i) p.lineTo(x, y); else p.startNewSubPath(x, y); }
            g.setColour(cAcc.withAlpha(.16f + .2f * lv)); g.strokePath(p, juce::PathStrokeType(6.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setColour(cAcc); g.strokePath(p, juce::PathStrokeType(1.8f));
        }
        g.setFont(font(9, 400, true)); g.setColour(cDim); g.drawText(P.tableName(o), r.withTrimmedLeft(5).withHeight(14), juce::Justification::centredLeft, false); g.drawText("frame " + juce::String(fp + 1, 1) + "/" + juce::String(nf), r.withTrimmedRight(6).withHeight(14), juce::Justification::centredRight, false);
    }
    else if (kind == 5 && ed.envMode() == 1) { se.key = drawKey(); se.paint(g, r, false); } // a drawn shape: edit it right here
    else if (kind == 5 && ed.envMode() == 5) // Path: the shape the point travels on (real code); Manual XY: drag the point
    {
        const juce::String e = "e" + juce::String(ed.envSel) + "."; const int sh = (int) pvk(e + "pth"); const double px = pvk(e + "px"), py = pvk(e + "py"); const int n = sh == 6 ? 4 : 1;
        auto X = [&](double x) { return r.getX() + 6 + (float) x * (r.getWidth() - 12); }; auto Y = [&](double y) { return r.getBottom() - 3 - (float) y * (r.getHeight() - 6); };
        juce::Path p; for (int j = 0; j <= 400; ++j) { double x, y; pathXY(sh, j / 400.0 * n, px, py, x, y); if (j) p.lineTo(X(x), Y(y)); else p.startNewSubPath(X(x), Y(y)); }
        if (sh != 7) { g.setColour(cGold.withAlpha(.9f)); g.strokePath(p, juce::PathStrokeType(1.5f)); }
        double x, y; pathXY(sh, 0, px, py, x, y); g.setColour(cGold); g.fillEllipse(X(x) - 4, Y(y) - 4, 8, 8);
    }
    else if (kind == 5 && ed.envMode() == 4) // Komplex: two cycles of the blended step curves (real code)
    {
        const juce::String e = "e" + juce::String(ed.envSel) + "."; g.setColour(cGrid); g.fillRect(r.getX(), r.getCentreY(), r.getWidth(), 1.f); juce::Path p; const int n = juce::jmax(2, (int) r.getWidth() - 4);
        for (int i = 0; i < n; ++i) { const double v = komplexV(2.0 * i / n, (int) pvk(e + "ka"), (int) pvk(e + "kb"), (int) pvk(e + "ksa"), (int) pvk(e + "ksb"), (int) pvk(e + "kc"), pvk(e + "kbl"), pvk(e + "ken")) * 2 - 1; const float X = r.getX() + 2 + i, Y = r.getCentreY() - (float) v * (r.getHeight() / 2 - 5); if (i) p.lineTo(X, Y); else p.startNewSubPath(X, Y); }
        g.setColour(cGold.withAlpha(.9f)); g.strokePath(p, juce::PathStrokeType(1.8f));
    }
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
        Lfo chaos; const bool isChaos = !rnd && sh >= 15; if (isChaos) for (int k = 0; k < 200; ++k) chaos.tick(.01, 1, sh, 0, 0, nullptr, 0); // chaos shapes: run the real LFO code (it never repeats)
        juce::Path p; const int n = juce::jmax(2, (int) r.getWidth() - 4); for (int i = 0; i < n; ++i) { const double x = (double) i / n; const float X = r.getX() + 2 + i, Y = r.getCentreY() - (float) juce::jlimit(-1.0, 1.0, isChaos ? chaos.tick(2.0 / n, 1, sh, 0, 0, nullptr, 0) : val(std::min(x, .9999))) * (r.getHeight() / 2 - 5); if (i) p.lineTo(X, Y); else p.startNewSubPath(X, Y); }
        g.setColour((rnd ? cPink : juce::Colour(0xff6CC9F5)).withAlpha(.9f)); g.strokePath(p, juce::PathStrokeType(1.8f));
        if (!rnd && sh == 7) paintText(g, "Custom shape: click to edit", r.reduced(6, 2).withHeight(12), cDim, font(9, 400, true), juce::Justification::centredRight);
    }
    else if (kind == 5 || kind == 10) // envelope shape, traced with the real envelope code (kind 10: the envelope a filter follows)
    {
        int en = ed.envSel; if (kind == 10) en = (int) pvk("f" + juce::String(c->b) + ".es");
        g.setColour(cGrid); for (int i = 1; i < 4; ++i) g.fillRect(r.getX(), r.getY() + r.getHeight() * i / 4, r.getWidth(), 1.f);
        if (en >= 1)
        {
            // Serum style: time grid with labels, draggable nodes, values row on top; BPM mode snaps the times to 1/64 notes (same as drawEnv() in the mockup)
            const juce::String e = "e" + juce::String(en) + "."; const bool tb = pvk(e + "tb") >= .5; const double bpm = pvk("bpm");
            auto bs = [&](double x) { return tb ? bsnap(x, bpm) : x; };
            const double a = bs(pvk(e + "a")), hd = bs(pvk(e + "h")), d = bs(pvk(e + "d")), sv = pvk(e + "s"), rl = bs(pvk(e + "r")), ca = pvk(e + "ca"), cv = pvk(e + "c");
            const double ea = std::min(a, 4000.0), ed2 = std::min(d, 4000.0), er = std::min(rl, 4000.0), eh = std::min(hd, 2000.0), sus = std::max(120.0, (ea + eh + ed2) * .35), T = envDragT > 0 && envDrag ? envDragT : ea + eh + ed2 + sus + er;
            const bool big = r.getHeight() >= 40 && kind == 5; const float PT = big ? 16.f : 3.f, PB = big ? 11.f : 3.f, H = r.getHeight();
            auto Y = [&](double v) { return r.getY() + H - PB - (float) v * (H - PB - PT); }; auto X = [&](double ms) { return r.getX() + (float) (ms / T) * (r.getWidth() - 1); };
            envT = T; envR = r;
            if (tb) { double q = 60000.0 / std::max(20.0, bpm > 0 ? bpm : 120.0) / 4, st = q; while (T / st > 16) st *= 2; for (double t = st; t < T; t += st) { const bool beat = std::fmod(t / (q * 4), 1.0) < 1e-6; g.setColour(cGrid.withAlpha(beat ? .9f : .4f)); g.fillRect(X(t), r.getY() + PT, 1.f, H - PT - PB); } }
            else { const double C[] = {1, 2, 5, 10, 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000}; double st = 10000; for (double cc : C) if (T / cc <= 7) { st = cc; break; }
                for (double t = st; t < T; t += st) { g.setColour(cGrid.withAlpha(.5f)); g.fillRect(X(t), r.getY() + PT, 1.f, H - PT - PB); if (big) { g.setColour(cDim); g.setFont(font(8)); g.drawText(fmtMs(t).removeCharacters(" "), juce::Rectangle<float>(X(t) + 2, r.getBottom() - 10, 48, 10), juce::Justification::left, false); } } }
            Env env; env.an = pvk(e + "em") >= .5 ? 1 : 0; env.on(); bool off = false; const int w = juce::jmax(2, (int) r.getWidth()); juce::Path p;
            for (int i = 0; i < w; ++i) { const double tt = i / (w - 1.0) * T; if (!off && tt >= ea + eh + ed2 + sus) { env.off(); off = true; } const float v = (float) env.tick(T / w / 1000, a, hd, d, sv, rl, ca, cv), x = r.getX() + juce::jmax(1, i), y = Y(v); if (i == 0) p.startNewSubPath(r.getX() + 1, Y(0)); p.lineTo(x, y); } // starts at the floor, so a short attack shows as a straight vertical line
            juce::Path fill = p; fill.lineTo(r.getRight(), r.getBottom() - PB); fill.lineTo(r.getX(), r.getBottom() - PB); fill.closeSubPath(); g.setColour(cGold.withAlpha(.12f)); g.fillPath(fill); g.setColour(cGold); g.strokePath(p, juce::PathStrokeType(2.f));
            envNode[0] = {X(ea), Y(1)}; envNode[1] = {X(ea + eh + ed2), Y(sv)}; envNode[2] = {X(ea + eh + ed2 + sus + er), Y(0)};
            if (big)
            {
                for (int k = 0; k < 3; ++k) { const float rr = envHov == k + 1 ? 5.f : 3.5f; g.setColour(envHov == k + 1 ? cAcc : cText); g.fillEllipse(envNode[k].x - rr, envNode[k].y - rr, rr * 2, rr * 2); g.setColour(juce::Colours::black); g.drawEllipse(envNode[k].x - rr, envNode[k].y - rr, rr * 2, rr * 2, 1.f); }
                auto f = [&](double ms) { return tb ? fmtBeat(ms, bpm) : fmtMs(ms).removeCharacters(" "); };
                const juce::String db = sv <= .0001 ? juce::String("-inf") : juce::String(20 * std::log10(sv), 1) + "dB";
                g.setColour(cText); g.setFont(font(8.5f)); g.drawText("A " + f(a) + "  H " + f(hd) + "  D " + f(d) + "  S " + db + "  R " + f(rl), juce::Rectangle<float>(r.getX() + 3, r.getY() + 1, r.getWidth() - 6, 11), juce::Justification::left, false);
            }
        }
        else paintText(g, "No envelope", r, cDim, font(10));
    }
    else if (kind == 12 || kind == 13) // sub wave (1.5 cycles of the real sub code) or a stretch of the real noise code with its HP, LP and tone
    {
        const float H = r.getHeight(), W = r.getWidth(); g.setColour(cGrid); g.fillRect(r.getX(), r.getCentreY(), W, 1.f);
        if (kind == 12)
        {
            const int w = (int) pvk("s.sw"); const double pw = w == 2 ? .5 : pvk("s.spw"), th = pvk("s.sth"), dr = pvk("s.sdr"), ph = pvk("s.sph"); const bool on = pvk("s.sub") >= .5; juce::Path p;
            for (int x = 0; x < (int) W; ++x) { const double q = x / (double) W * 1.5; double v = subWave(w, std::fmod(q + ph + 4, 1.0), .004, pw); if (th > .001) { const double gg = th * .7; v = (v + gg * subWave(w, std::fmod(q * 1.004 + ph + 4, 1.0), .004, pw)) / (1 + gg); } if (dr > .001) { const double k = 1 + dr * 6; v = std::tanh(v * k) / std::tanh(k); }
                const float y = r.getCentreY() + 4 - (float) v * (H / 2 - 9); if (x) p.lineTo(r.getX() + x, y); else p.startNewSubPath(r.getX(), y); }
            g.setColour(on ? cAcc : cDim); g.strokePath(p, juce::PathStrokeType(2.f)); g.setColour(cDim); g.setFont(font(9)); g.drawText(juce::String(kList_subw[juce::jlimit(0, 8, w)]) + (on ? "" : "  (off)"), r.reduced(4, 1), juce::Justification::topLeft, false);
        }
        else
        {
            const int nt = (int) pvk("s.nt"); const double sr = 48000, nlp = pvk("s.nlp"), nhp = pvk("s.nhp"), nf = std::min(.45, (pvk("s.ntn") > 0 ? 1200.0 : 1000.0) / sr); const bool on = pvk("s.nz") >= .5;
            SubNzCache c{}; c.nd = pvk("s.nd"); c.nrp = sr / std::max(1.0, pvk("s.nr")); c.lpc = nlp >= 19000 ? 0 : 1 - std::exp(-kTau * nlp / sr); c.hpc = nhp <= 25 ? 0 : 1 - std::exp(-kTau * nhp / sr); c.ntn = pvk("s.ntn"); c.ng = 2 * std::sin(kPi * nf); c.tc = .25 / std::sqrt(std::max(1e-5, 2 * std::sin(kPi * nf) * .04));
            NzState S{}; Rng R; const int n = (int) W * 24; std::vector<float> buf((size_t) n); float pk = 1e-6f; for (int i = 0; i < 2000; ++i) Voice::nzGenR(S, nt, c, sr, R); for (int i = 0; i < n; ++i) { buf[(size_t) i] = (float) Voice::nzGenR(S, nt, c, sr, R); pk = std::max(pk, std::abs(buf[(size_t) i])); }
            const float sc = (H / 2 - 4) / std::max(.25f, pk); g.setColour((on ? cPink : cDim).withAlpha(.85f));
            for (int x = 0; x < (int) W; ++x) { float lo = 1e9f, hi = -1e9f; for (int j = 0; j < 24; ++j) { const float v = buf[(size_t) (x * 24 + j)]; lo = std::min(lo, v); hi = std::max(hi, v); } g.fillRect(r.getX() + x, r.getCentreY() - hi * sc, 1.f, std::max(1.f, (hi - lo) * sc)); }
            const auto nl = juce::String(kList_nzt[juce::jlimit(0, 23, nt)]) + (on ? "" : "  (off)"); juce::GlyphArrangement ga; ga.addLineOfText(font(9), nl, 0, 0); g.setColour(cDisp.withAlpha(.8f)); g.fillRect(r.getX() + 1, r.getY() + 1, ga.getBoundingBox(0, -1, true).getWidth() + 7, fpx(9) + 4); g.setColour(cText); g.setFont(font(9)); g.drawText(nl, r.reduced(4, 1), juce::Justification::topLeft, false);
        }
    }
    else if (kind == 11) // FILTER module: the filter being edited bright, the other two faint
    {
        const float W = r.getWidth(), H = r.getHeight(); auto toY = [&](double v) { return r.getY() + juce::jlimit(0.f, H, (float) (H - 10 - (v + 48) / 66.0 * (H - 14))); };
        g.setFont(font(8, 400, true)); for (int db : { -36, -12, 12 }) { g.setColour(cGrid); g.fillRect(r.getX() + 24, toY(db), W - 24, 1.f); g.setColour(cDim); g.drawText(juce::String(db), juce::Rectangle<float>(r.getX() + 2, toY(db) - 5, 22, 10), juce::Justification::centredLeft, false); }
        for (double f : { 100.0, 1000.0, 10000.0 }) { const float x = r.getX() + 24 + (float) (std::log(f / 20) / std::log(1000.0)) * (W - 24); g.setColour(cGrid); g.fillRect(x, r.getY(), 1.f, H - 10); g.setColour(cDim); g.drawText(f >= 1000 ? juce::String((int) (f / 1000)) + "k" : juce::String((int) f), juce::Rectangle<float>(x - 14, r.getBottom() - 10, 28, 10), juce::Justification::centred, false); }
        const int n = juce::jmax(2, (int) W - 24); const juce::Colour cols[3] = { cGold, juce::Colour(0xff6CC9F5), cPink };
        for (int fi = 1; fi <= 3; ++fi)
        {
            const juce::String k = "f" + juce::String(fi) + "."; if (pvk(k + "type") == 0 && pvk(k + "hps") == 0 && pvk(k + "lps") == 0) continue; const bool me = fi == ed.fSel;
            const auto rs = ed.filterRespFull(fi, n); juce::Path p; for (int i = 0; i < n; ++i) { const float y = toY(rs[(size_t) i]), x = r.getX() + 24 + i; if (i) p.lineTo(x, y); else p.startNewSubPath(x, y); }
            g.setColour(me ? cAcc : cols[fi - 1].withAlpha(.35f)); g.strokePath(p, juce::PathStrokeType(me ? 2.f : 1.f));
        }
        if (ed.fSel > 3) { g.setColour(cGold); g.setFont(font(8, 400, true)); const int sv = juce::jlimit(0, 11, (int) pvk("fsat")); static const char* SN[12] = {"Off", "Light", "Soft", "Medium", "Hard", "Digital", "Shaper", "Rectify", "Bit Reduce", "Rate Reduce", "Low Pass", "High Pass"};
            g.drawText(juce::String("Sat ") + SN[sv] + "  Balance " + juce::String(juce::roundToInt(pvk("fbal") * 100)) + "%", juce::Rectangle<float>(r.getX() + 30, r.getY() + 1, W - 40, 10), juce::Justification::centredLeft, false); }
        else { const juce::String k = "f" + juce::String(ed.fSel) + "."; const double cut = pvk(k + "cut"); g.setColour(cGold);
        g.drawText("F" + juce::String(ed.fSel) + "  " + juce::String(kFilterNames[juce::jlimit(0, kNumFilterTypes - 1, (int) pvk(k + "type"))]) + "  " + (cut >= 1000 ? juce::String(cut / 1000, 1) + "k" : juce::String((int) cut)) + "Hz", juce::Rectangle<float>(r.getX() + 30, r.getY() + 1, W - 40, 10), juce::Justification::centredLeft, false); }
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
        const auto& m = P.engine->meter[juce::jlimit(0, 11, c->b)]; const double db[2] = { toDb(m.l), toDb(m.r) };
        for (int ch = 0; ch < 2; ++ch) { const float x = r.getX() + 4 + ch * (r.getWidth() / 2 - 1), w = r.getWidth() / 2 - 7, top = r.getY() + 4, h = r.getHeight() - 8; const float lv = (float) juce::jlimit(0.0, 1.0, (db[ch] + 60.0) / 66.0); if (lv > 0) { juce::ColourGradient gr(meterColour(-60), 0, top + h, meterColour(6), 0, top, false); gr.addColour(26.0 / 66, meterColour(-34)); gr.addColour(38.0 / 66, meterColour(-22)); gr.addColour(52.0 / 66, meterColour(-8)); gr.addColour(59.0 / 66, meterColour(-1)); g.setGradientFill(gr); g.fillRect(x, top + h * (1 - lv), w, h * lv); } }
    }
    // hover readout on frequency displays, only while the mouse is there
    if ((kind == 3 || kind == 6 || kind == 8) && hoverX >= 0) paintFreqHover(g, r, hoverX, kind == 3 ? 30.0 * std::pow(20000.0 / 30.0, (hoverX - r.getX() - 22) / (r.getWidth() - 26)) : 20.0 * std::pow(1000.0, (hoverX - r.getX() - 24) / (r.getWidth() - 24)));
    g.restoreState();
}

// ---- sampler on the oscillator display: drag Start, End and the loop points (grain position in Granular), and the sample menu
void Ed::Widget::smpDown(const juce::MouseEvent& e)
{
    const int o = ed.oscOf(c->grp); const auto& I = idx(); const whisker::Sample* sb = ed.proc.smp[o].get(); if (sb == nullptr || sb->z.empty()) return;
    const auto& Z = *smpShown(sb); const double n = (double) Z.d.size(), x = juce::jlimit(0.0, 1.0, (double) (e.position.x - area().getX()) / area().getWidth());
    smpDrag = -1;
    if ((int) ed.proc.paramValue(I.osc[o].eng) == 2) smpDrag = 4;
    else { const auto M = whisker::smpRegion(Z, ed.proc.paramValue(I.osc[o].sst), ed.proc.paramValue(I.osc[o].sen), ed.proc.paramValue(I.osc[o].sls), ed.proc.paramValue(I.osc[o].sle)); const double pos[4] = { M.st / (n - 1), M.en / (n - 1), M.ls / (n - 1), M.le / (n - 1) };
        const int nk = (int) ed.proc.paramValue(I.osc[o].sloop) > 0 ? 4 : 2; double bd = .03; for (int i = 0; i < nk; ++i) { const double d = std::abs(pos[i] - x); if (d < bd) { bd = d; smpDrag = i; } } smpA = pos[0]; smpB = pos[1]; }
    if (smpDrag < 0) return; if (auto* p = ed.proc.apvts.getParameter(smpKey(smpDrag))) p->beginChangeGesture(); smpTo(e);
}
void Ed::Widget::smpTo(const juce::MouseEvent& e)
{
    double x = juce::jlimit(0.0, 1.0, (double) (e.position.x - area().getX()) / area().getWidth());
    if (smpDrag == 2 || smpDrag == 3) x = smpB > smpA ? juce::jlimit(0.0, 1.0, (x - smpA) / (smpB - smpA)) : 0.0;
    if (auto* p = ed.proc.apvts.getParameter(smpKey(smpDrag))) p->setValueNotifyingHost(p->convertTo0to1((float) x)); repaint();
}
void Ed::Widget::smpEnd() { if (auto* p = ed.proc.apvts.getParameter(smpKey(smpDrag))) p->endChangeGesture(); smpDrag = -1; }
double Ed::Widget::dispSig() const
{
    auto& P = ed.proc; double sg = c->a * 1000.0 + ed.envSel * 7 + ed.oscSel[0] + ed.oscSel[1] * 2 + ed.oscSel[2] * 4;
    if (c->a == 4) { const int o = ed.oscOf(c->grp); const auto& I = idx(); sg += P.smpVer.load() * 101.0 + P.paramValue(I.osc[o].sst) * 401 + P.paramValue(I.osc[o].sen) * 409 + P.paramValue(I.osc[o].sls) * 419 + P.paramValue(I.osc[o].sle) * 421 + P.paramValue(I.osc[o].sloop) * 431 + P.paramValue(I.osc[o].gp) * 433 + P.paramValue(I.osc[o].eng) * 439 + P.tableOf(o) * 13 + P.userTabVer[o] * 7.5 + P.paramValue(I.osc[o].pos) * 311 + P.paramValue(I.osc[o].csh) * 557 + P.paramValue(I.osc[o].cwv) * 563 + P.paramValue(I.osc[o].cpw) * 569 + P.paramValue(I.osc[o].sw) * 17 + P.paramValue(I.osc[o].sk) * 19 + P.paramValue(I.osc[o].on) + P.paramValue(I.osc[o].w1) * 23 + P.paramValue(I.osc[o].w1a) * 29 + P.paramValue(I.osc[o].w2) * 31 + P.paramValue(I.osc[o].w2a) * 37 + P.paramValue(I.osc[o].uv) * 41 + P.paramValue(I.osc[o].ud) * 43 + (P.paramValue(I.osc[o].uv) > 1 ? std::fmod(juce::Time::getMillisecondCounterHiRes() * .01, 1000.0) : 0) + (P.voicesOn.load() > 0 ? std::round(P.outL.load() * 40) : 0); }
    else if (c->a == 12) { for (auto k : { "s.sw", "s.spw", "s.sph", "s.sth", "s.sdr", "s.sub" }) sg = sg * 1.0001 + pvk(k); }
    else if (c->a == 13) { for (auto k : { "s.nt", "s.nd", "s.nhp", "s.nlp", "s.ntn", "s.nr", "s.nz" }) sg = sg * 1.0001 + pvk(k); }
    else if (c->a == 5 || c->a == 10) { const int en = c->a == 5 ? ed.envSel : (int) pvk("f" + juce::String(c->b) + ".es"); sg += en * 3; if (c->a == 5) { const juce::String e = "e" + juce::String(en) + "."; sg += ed.envMode() * 31 + ed.shapeVer * 17 + pvk(e + "lsh") * 5 + pvk(e + "rsh") * 3 + pvk(e + "lph"); } if (en >= 1) { const juce::String e = "e" + juce::String(en) + "."; for (auto k : { "a", "h", "d", "s", "r", "ca", "c", "tb", "em", "ka", "kb", "ksa", "ksb", "kc", "kbl", "ken", "pth", "px", "py" }) sg = sg * 1.0001 + pvk(e + k); sg += pvk("bpm") * .001 + envHov * 7; } }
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
            if (e.mods.isPopupMenu() && c != nullptr) // knobs and faders: reset, type a value, copy and paste the value, modulation (synth controls only)
            {
                juce::PopupMenu m, src; auto& sl = ed.proc.slots; const juce::String key = b.key; const juce::String own = key.upToFirstOccurrenceOf(".", false, false); // own: the modulator this control belongs to (e3.a -> Env 3, l1.rate -> LFO 1, m2 -> Macro 2)
                const int ownIx = srcIdxOf(own); const juce::String ownY = own.startsWithChar('e') ? "y" + own.substring(1) : juce::String();
                const bool modOk = ! (key == "bpm" || key == "poly" || key == "lim" || key.endsWith(".dest"));
                for (int i = 0; i < kNumSrc; ++i) if (srcShown(ed.proc, i)) { bool used = false; for (auto& s : sl) if (s.d == key && s.s == srcId(i)) used = true; if (! used) src.addItem(100 + i, srcName(i)); }
                auto pct = [](double a) { return (a >= 0 ? "+" : "") + juce::String(juce::roundToInt(a * 100)) + "%"; };
                auto routeSub = [&](int k, const SlotDesc& s) { juce::PopupMenu r; r.addItem(2000 + k, "Amount..."); r.addItem(3000 + k, "Invert (" + pct(-s.a) + ")"); r.addItem(4000 + k, s.b ? "Turn back on" : "Bypass (keep the route)"); r.addItem(1000 + k, "Remove"); return r; };
                m.addSectionHeader(ed.destName(key) + "   " + b.text(b.get()));
                bool any = false; int k = 0; for (auto& s : sl) { if (s.d == key) { if (! any) { m.addSectionHeader("Modulated by"); any = true; } m.addSubMenu(juce::String(srcName(juce::jmax(0, srcIdxOf(s.s)))) + "   " + pct(s.a) + (s.b ? "  (bypassed)" : ""), routeSub(k, s)); } ++k; }
                if (any) { m.addItem(5, "Bypass all modulation here"); m.addItem(6, "Turn all modulation here back on"); m.addItem(7, "Remove all modulation here"); }
                if (modOk) m.addSubMenu(any ? "Add another source" : "Modulate with", src);
                if (ownIx >= 0) { bool any2 = false; k = 0; for (auto& s : sl) { if (s.s == own || (ownY.isNotEmpty() && s.s == ownY)) { if (! any2) { m.addSectionHeader(juce::String(srcName(ownIx)) + " modulates"); any2 = true; } m.addSubMenu(ed.destName(s.d) + "   " + pct(s.a) + (s.s == ownY ? "  (Y)" : "") + (s.b ? "  (bypassed)" : ""), routeSub(k, s)); } ++k; }
                    if (! any2) { m.addSectionHeader(juce::String(srcName(ownIx)) + " modulates"); m.addItem(9, "Nothing yet: drag its circle onto a control, or right-click a control and pick it", false, false); } }
                m.addSeparator(); m.addItem(1, "Reset to default"); m.addItem(2, "Type a value..."); m.addItem(3, "Copy value"); m.addItem(4, "Paste value", clipVal().has_value());
                juce::Component::SafePointer<Widget> self(this);
                m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [self, key](int r) { if (self == nullptr || r <= 0) return; auto& w = *self; auto& P = w.ed.proc; auto& S = P.slots;
                    if (r == 1) { w.b.begin(); w.b.set(w.b.def); w.b.end(); } else if (r == 2) w.typeValue(); else if (r == 3) clipVal() = (double) w.b.get();
                    else if (r == 4) { if (clipVal()) { w.b.begin(); w.b.set(juce::jlimit(juce::jmin(w.b.mn, w.b.mx), juce::jmax(w.b.mn, w.b.mx), *clipVal())); w.b.end(); } }
                    else if (r >= 5 && r <= 7) { if (r == 7) S.erase(std::remove_if(S.begin(), S.end(), [&](const SlotDesc& s) { return s.d == key; }), S.end()); else for (auto& s : S) if (s.d == key) s.b = r == 5; P.commitSlots(); }
                    else if (r >= 1000) { const int ix = r % 1000, op = r / 1000; if (ix >= (int) S.size()) return;
                        if (op == 1) S.erase(S.begin() + ix); else if (op == 3) S[(size_t) ix].a = -S[(size_t) ix].a; else if (op == 4) S[(size_t) ix].b = ! S[(size_t) ix].b;
                        else if (op == 2) { auto* aw = new juce::AlertWindow("Modulation amount", "From -100 to 100 percent.", juce::MessageBoxIconType::NoIcon, &w.ed); aw->addTextEditor("v", juce::String(juce::roundToInt(S[(size_t) ix].a * 100)));
                            aw->addButton("Set", 1, juce::KeyPress(juce::KeyPress::returnKey)); aw->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey)); juce::Component::SafePointer<Widget> s2(&w);
                            aw->enterModalState(true, juce::ModalCallbackFunction::create([s2, aw, ix](int rr) { if (rr != 1 || s2 == nullptr) return; auto& PP = s2->ed.proc; if (ix >= (int) PP.slots.size()) return; const auto t = aw->getTextEditorContents("v").retainCharacters("-+.0123456789"); if (t.isEmpty()) return;
                                PP.slots[(size_t) ix].a = juce::jlimit(-1.0, 1.0, t.getDoubleValue() / 100.0); PP.commitSlots(); s2->ed.repaint(); }), true); return; }
                        P.commitSlots(); w.ed.repaint(); }
                    else if (r >= 100) { SlotDesc s; s.s = srcId(r - 100); s.d = w.b.key; s.a = .5; w.ed.proc.slots.push_back(s); w.ed.proc.commitSlots(); } w.repaint(); });
                return;
            }
            b.begin(); dragging = true; startN = type == 'f' ? 0 : b.toN(b.get()); if (type == 'f') mouseDrag(e); break;
        case 's': if (b.valid()) { juce::Component::SafePointer<Widget> self(this); menuFor(b.items, (int) std::lround(b.get()), [self](int i) { if (self == nullptr) return; const int was = (int) std::lround(self->b.get()); self->b.begin(); self->b.set(i); self->b.end(); const auto k = self->b.key;
                self->picked(was);
                if (i == 7 && k.endsWith(".lsh")) self->ed.showShapeEditor("l" + juce::String(3 + k.substring(1).getIntValue())); else if (i == 7 && k.startsWithChar('l') && k.endsWith(".shape")) self->ed.showShapeEditor("l" + juce::String(k.substring(1).getIntValue() - 1)); }); } break;
        case 'I': smpMenu(); break;
        case 'd': { juce::Component::SafePointer<Widget> self(this); juce::StringArray n; for (auto& d : ed.proc.demos) n.add(d.name); menuFor(n, ed.proc.demoSel.load(), [self](int i) { if (self != nullptr) { self->ed.proc.demoSel.store(i); self->repaint(); } }); break; }
        case 'T': { juce::Component::SafePointer<Widget> self(this); juce::StringArray n; for (int i = 0; i < kNumTables; ++i) n.add(kTableNames[i]); for (int i = 0; i < kAlgCount; ++i) n.add(juce::String("Algorithms: ") + kAlgNames[i]); // the Algorithms bank sits at the end of the browser
            const int o = ed.oscOf(c->grp); const bool isAlg = (int) ed.proc.paramValue(idx().osc[o].eng) == 3;
            menuFor(n, isAlg ? kNumTables + (int) ed.proc.paramValue(idx().osc[o].alg) : ed.proc.userTab[o].empty() ? tabIdx() : -1, [self](int i) { if (self == nullptr) return; const int oo = self->ed.oscOf(self->c->grp); const juce::String k = juce::String("abcdef").substring(oo, oo + 1);
                auto setP = [&](const juce::String& id, float v) { if (auto* p = self->ed.proc.apvts.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v)); };
                if (i >= kNumTables) { setP(k + "_alg", (float) (i - kNumTables)); setP(k + "_eng", 3.f); return; }
                if ((int) self->ed.proc.paramValue(idx().osc[oo].eng) == 3) setP(k + "_eng", 0.f);
                self->ed.proc.clearUserTable(oo); setP(k + "_tab", (float) i); }); break; }
        case 'h': ed.dragMove(hkey(), e.getEventRelativeTo(getParentComponent()).position); break;
        case 'M': gridClick(); break;
        case 'D': { auto fxIds = std::make_shared<juce::StringArray>(); auto m = ed.destMenu(*fxIds); juce::Component::SafePointer<Widget> self(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [self, fxIds](int r2) { if (self == nullptr || r2 <= 0) return; const juce::String src = "e" + juce::String(self->ed.envSel); if (r2 >= 50000) self->ed.addRoute(src, (*fxIds)[r2 - 50000]); else if (r2 >= 10000) self->ed.addRoute(src, kParams[r2 - 10000].key); }); break; }
        case 'c': if (smpMode() && e.mods.isPopupMenu()) { ed.sampleMenu(this, ed.oscOf(c->grp)); break; } if (smpMode()) { smpDown(e); break; } if (pathManual()) { pathSet(e); break; } if (adsrEditable() && (envDrag = envNear(e.position)) != 0) { envDragT = envT; break; } if (c->a == 9 || c->a == 6) padDrag(e); else if (drawMode()) { se.key = drawKey(); se.down(e, area(), this); repaint(); } else if (c->a == 5 && ed.envMode() == 2 && (int) pvk("e" + juce::String(ed.envSel) + ".lsh") == 7) ed.showShapeEditor("l" + juce::String(3 + ed.envSel)); break;
        case 'g': case 'G': case 'N': case 'L': case 'X': case 'V': case 'F':
            for (int i = c->a; i < c->b; ++i) if (rc(kCells[i].x - (float) getX(), kCells[i].y - (float) getY(), kCells[i].w, kCells[i].h).contains(e.position))
            { const int k = i - c->a; if (type == 'g' && b.valid()) { b.begin(); b.set(k); b.end(); } else if (type == 'F') { ed.fSel = k + 1; ed.rebindAll(); } else if (type == 'G') { ed.oscSel[c->grp - 1] = k; ed.rebindAll(); } else if (type == 'N') { ed.envSel = k + 1; ed.rebindAll(); } else if (type == 'L') { ed.proc.seq.len = (k + 1) * 4; ed.proc.commitShapes(); } else if (type == 'X') { ed.padSel = k; repaint(); } else if (type == 'V') { ed.matrixList = k == 1; ed.setPage(ed.page); } }
            break;
        case 't': case 'l': if (b.valid()) { b.begin(); b.set(b.get() >= .5 ? 0 : 1); b.end(); } break;
        case 'P': if (b.valid()) { const int n = (int) std::lround(b.mx - b.mn) + 1; int v = (int) std::lround(b.get() - b.mn) + (c->a < 0 ? -1 : 1); v = ((v % n) + n) % n; const int was = (int) std::lround(b.get()); b.begin(); b.set(b.mn + v); b.end(); picked(was); } break;
        case 'a': if (c->a == 47) { if (ed.zoomR.isEmpty()) ed.zoomTo(0); else ed.zoomOut(); } else if (c->a == 48) { if (ed.zoomR.isEmpty()) ed.zoomAt(getBounds().toFloat().getCentre()); else ed.zoomOut(); } else if (c->a == 23) ed.historyMenu(this); else if (c->a == 26) ed.settingsMenu(this); else if (c->a == 30) ed.shapesMenu(this, drawKeyOf());
            else if (c->a == 28) { auto& m = ed.proc.muted[juce::jlimit(0, 10, c->b)]; m.store(!m.load()); repaint(); } else if (c->a == 29) { auto& m = ed.proc.solo[juce::jlimit(0, kNTk - 1, c->b)]; m.store(!m.load()); repaint(); } else ed.action(c->a, c->grp); break;
        case 'b': ed.setPage(c->a); break;
        case 'n': ed.showPresetBrowser(); break;
        case 'q': { auto& sq = ed.proc.seq; const int i = c->b; if (c->a == 0) sq.on[i] = sq.on[i] >= .5 ? 0 : 1; else if (c->a == 3) sq.rat[i] = sq.rat[i] >= 4 ? 1 : sq.rat[i] + 1; else mouseDrag(e); ed.proc.commitShapes(); repaint(); break; }
        case 'w': mouseDrag(e); break;
        default: break;
    }
}
void Ed::Widget::mouseDrag(const juce::MouseEvent& e)
{
    const auto r = area();
    if (type == 'h') { ed.dragMove(hkey(), e.getEventRelativeTo(getParentComponent()).position); return; }
    if (type == 'c' && smpDrag >= 0) { smpTo(e); return; }
    if (type == 'c' && envDrag) { envDragTo(e.position); return; }
    if (type == 'c' && pathManual()) { pathSet(e); return; }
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
{   // MATRIX page: every route edited right in its row (Routes), or a source by target grid with the routes of the picked cell edited below it (Grid).
    // Each row: on/off, source, target, amount, direction, More (curve, smoothing and the source's own settings, no pop-up), x. Same as the mockup (ui2b.js).
    Ed& ed; int first = 0, selR = -1, selC = -1, hotR = -1, hotC = -1; juce::StringArray fxIds; std::vector<std::pair<int, juce::Rectangle<float>>> shown; std::set<int> open;
    struct Hit { enum Kind { Amt, Smooth, Knob } kind; int k; juce::Rectangle<float> r; juce::String key; }; std::vector<Hit> hits; int dragHit = -1; float dragY0 = 0, dragV0 = 0;
    static constexpr float kRowH = 30.f;
    static bool hasSrcSet(const juce::String& id) { return (id.startsWithChar('e') && id.length() >= 2 && id.substring(1).containsOnly("0123456789")) || (id.startsWithChar('m') && id.length() == 2); }
    float detH(int k) const { return k < (int) ed.proc.slots.size() && hasSrcSet(ed.proc.slots[(size_t) k].s) ? 92.f : 36.f; }
    explicit MatrixPage(Ed& e) : ed(e) { setBounds((int) kPageX, (int) kPageY, (int) kPageW, (int) kPageH); }
    static const char* groupName(int r) { static const char* g[15] = {"OSC A", "OSC B", "OSC C", "OSC D", "OSC E", "OSC F", "Sub + Noise", "Filter 1", "Filter 2", "Envelopes", "LFOs", "Macros", "Effects", "Mixer", "Voice + Arp"}; return g[juce::jlimit(0, 14, r)]; }
    juce::StringArray srcs() const { juce::StringArray v; for (int i = 0; i < kNumSrc; ++i) { const juce::String id = srcId(i); if (! srcShown(ed.proc, i)) continue; if (id.startsWithChar('l') && id.length() == 2) { bool used = false; for (auto& s : ed.proc.slots) if (s.s == id) used = true; if (!used) continue; } v.add(id); } return v; }
    static juce::String srcLabel(const juce::String& id) { for (int i = 0; i < kNumSrc; ++i) if (id == srcId(i)) return srcName(i); return id; }
    bool list() const { return ed.matrixList; }
    juce::Rectangle<float> segR(int k) const { return rc(getWidth() - 330.f + k * 62, 8, 60, 20); }
    juce::Rectangle<float> addR() const { return rc(getWidth() - 196.f, 8, 92, 20); } juce::Rectangle<float> plusR() const { return plusRect; } juce::Rectangle<float> plusRect; juce::Rectangle<float> clrR() const { return rc(getWidth() - 98.f, 8, 86, 20); }
    // ---- parameters of a source, by key ("e2.mode")
    juce::RangedAudioParameter* prm(const juce::String& k) const { return ed.proc.apvts.getParameter(k.replaceCharacter('.', '_')); }
    double pv(const juce::String& k) const { const int i = pidx(k.toStdString()); return i >= 0 ? (double) ed.proc.paramValue(i) : 0.0; }
    // ---- layout: Routes view is two columns (the first holds at least 8 rows), an open row adds a details strip under it
    struct Parts { juce::Rectangle<float> led, src, dst, bar, val, dir, more, x; };
    static Parts parts(juce::Rectangle<float> r, bool withSrc)
    {
        Parts p; float x = r.getX() + 6; p.led = rc(x, r.getCentreY() - 6, 12, 12); x += 18; if (withSrc) { p.src = rc(x, r.getY() + 4, 120, r.getHeight() - 8); x += 132; }
        const float right = r.getRight() - 6; p.x = rc(right - 24, r.getY() + 4, 24, r.getHeight() - 8); p.more = rc(right - 72, r.getY() + 4, 44, r.getHeight() - 8); p.dir = rc(right - 168, r.getY() + 4, 92, r.getHeight() - 8); p.val = rc(right - 216, r.getY(), 44, r.getHeight());
        const float dw = std::min(190.f, (right - 220 - x) * .5f); p.dst = rc(x, r.getY() + 4, dw, r.getHeight() - 8); p.bar = rc(x + dw + 10, r.getCentreY() - 4, right - 226 - (x + dw + 10), 8); return p;
    }
    void layoutRows(std::vector<int> ks, juce::Rectangle<float> area, int cols)
    {
        shown.clear(); const float w = (area.getWidth() - (cols - 1) * 12.f) / cols; const int n = (int) ks.size(), firstCol = cols == 1 ? n : juce::jmax(juce::jmin(8, n), (n + 1) / 2);
        float y[2] = { area.getY(), area.getY() }; for (int i = 0; i < n; ++i) { const int c = i < firstCol ? 0 : 1; const float h = kRowH + (open.count(ks[(size_t) i]) ? detH(ks[(size_t) i]) : 0); if (y[c] + kRowH > area.getBottom()) continue; shown.push_back({ ks[(size_t) i], rc(area.getX() + c * (w + 12), y[c], w, h) }); y[c] += h + 4; }
    }
    // ---- painting helpers
    void box(juce::Graphics& g, juce::Rectangle<float> b, const juce::String& t, juce::Colour edge, float al = 1) { paintBox(g, b, cBtn.withMultipliedAlpha(al), cLine); if (edge != juce::Colour()) { g.setColour(edge.withMultipliedAlpha(al)); g.fillRect(b.getX(), b.getY() + 1, 4.f, b.getHeight() - 2); }
        paintText(g, t, b.withTrimmedLeft(10).withTrimmedRight(14), cText.withMultipliedAlpha(al), font(11.5f), juce::Justification::centredLeft); juce::Path ch; const float ax = b.getRight() - 9, ay = b.getCentreY() - 2; ch.startNewSubPath(ax - 3, ay); ch.lineTo(ax, ay + 3); ch.lineTo(ax + 3, ay); g.setColour(cDim); g.strokePath(ch, juce::PathStrokeType(1.3f)); }
    void miniKnob(juce::Graphics& g, float x, float y, const juce::String& key, const juce::String& label, int k)
    {
        auto* p = prm(key); if (p == nullptr) return; const auto bk = bindParam(ed.proc, key); const float v = bk.valid() ? (float) bk.toN(bk.get()) : p->getValue(); const juce::Rectangle<float> kr(x + 9, y, 26, 26); const float a0 = -2.36f, a1 = 2.36f, av = a0 + (a1 - a0) * v;
        juce::Path tr; tr.addCentredArc(kr.getCentreX(), kr.getCentreY(), 11, 11, 0, a0, a1, true); g.setColour(cLine); g.strokePath(tr, juce::PathStrokeType(3.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        juce::Path va; va.addCentredArc(kr.getCentreX(), kr.getCentreY(), 11, 11, 0, a0, av, true); g.setColour(cAcc); g.strokePath(va, juce::PathStrokeType(3.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(cText); g.drawLine(kr.getCentreX(), kr.getCentreY(), kr.getCentreX() + std::sin(av) * 8, kr.getCentreY() - std::cos(av) * 8, 1.6f);
        paintText(g, label.toUpperCase(), rc(x - 6, y + 27, 56, 10), cDim, font(8, 400, false, .5f)); { const auto bb = bindParam(ed.proc, key); paintText(g, bb.valid() ? bb.text(bb.get()).removeCharacters(" ") : p->getCurrentValueAsText(), rc(x - 8, y + 37, 60, 11), cGold, font(9, 400, true)); }
        hits.push_back({ Hit::Knob, k, rc(x, y, 44, 48), key });
    }
    float selBox(juce::Graphics& g, float x, float y, float w, const juce::String& key) { const auto bb = bindParam(ed.proc, key); box(g, rc(x, y, w, 22), bb.valid() ? bb.text(bb.get()) : juce::String("?"), juce::Colour()); return x + w + 6; }
    void paintDetails(juce::Graphics& g, juce::Rectangle<float> d, int k, const SlotDesc& s)
    {
        g.setColour(juce::Colour(0xff121317)); g.fillRoundedRectangle(d, 5); g.setColour(cLine); g.drawRoundedRectangle(d.reduced(.5f), 5, 1);
        float x = d.getX() + 22, y = d.getY() + 6; static const char* cn[4] = { "Linear", "Exponential", "Logarithmic", "S-curve" };
        paintText(g, "CURVE", rc(x, y, 40, 22), cDim, font(9, 400, false, .5f), juce::Justification::centredLeft); x += 44; box(g, rc(x, y, 104, 22), cn[juce::jlimit(0, 3, s.c)], juce::Colour()); x += 110;
        { const auto pr = rc(x, y + 4, 22, 14); g.setColour(cGrid); g.drawRect(pr, 1.f); juce::Path cp; for (int i = 0; i <= 20; ++i) { const double xx = i / 20.0, yy = mcurveV(s.c, xx); const float px = pr.getX() + 1 + (float) xx * 20, py = pr.getBottom() - 1 - (float) yy * 12; if (i) cp.lineTo(px, py); else cp.startNewSubPath(px, py); } g.setColour(cAcc); g.strokePath(cp, juce::PathStrokeType(1.2f)); }
        x += 32; paintText(g, "SMOOTH", rc(x, y, 46, 22), cDim, font(9, 400, false, .5f), juce::Justification::centredLeft); x += 50;
        const auto sb = rc(x, y + 7, 90, 8); g.setColour(cDisp); g.fillRoundedRectangle(sb, 4); const float sx = sb.getX() + (float) (s.sm / 1000.0) * sb.getWidth(); g.setColour(cAcc); g.fillEllipse(sx - 6, sb.getCentreY() - 6, 12, 12); hits.push_back({ Hit::Smooth, k, sb.expanded(4, 6), {} });
        paintText(g, juce::String((int) s.sm) + " ms", rc(sb.getRight() + 6, y, 56, 22), cText, font(11, 400, true), juce::Justification::centredLeft);
        { int vi = -1; if (s.v.isNotEmpty()) for (int q = 0; q < kNumSrc; ++q) if (s.v == srcId(q)) vi = q; box(g, rc(d.getX() + 414, y, 130, 22), vi >= 0 ? juce::String("Via ") + srcName(vi) : juce::String("Via: none"), juce::Colour()); } // Via: a second source scales this route
        x = d.getX() + 22; y += 30;
        if (s.s.startsWithChar('e') && s.s.length() >= 2 && s.s.substring(1).containsOnly("0123456789"))
        {
            const juce::String k0 = s.s + "."; paintText(g, srcLabel(s.s).toUpperCase(), rc(x, y, 66, 22), srcColour(s.s), font(9, 600), juce::Justification::centredLeft); x += 68; const int md = (int) pv(k0 + "mode"); x = selBox(g, x, y, 80, k0 + "mode");
            if (md == 0) { const char* kk[4] = { "a", "d", "s", "r" }; const char* nn[4] = { "Attack", "Decay", "Sustain", "Release" }; for (int i = 0; i < 4; ++i) { miniKnob(g, x, y - 4, k0 + kk[i], nn[i], k); x += 50; } paintText(g, "ONCE PER NOTE", rc(x, y, 100, 22), cDim, font(9, 400, false, .5f), juce::Justification::centredLeft); }
            else if (md == 1) { x = selBox(g, x, y, 110, k0 + "loop"); miniKnob(g, x, y - 4, k0 + "len", "Length", k); x += 50; x = selBox(g, x, y, 80, k0 + "sync"); }
            else { x = selBox(g, x, y, 100, k0 + (md == 2 ? "lsh" : "rsh")); x = selBox(g, x, y, 70, k0 + "lsy"); miniKnob(g, x, y - 4, k0 + "lr", "Rate", k); x += 50; paintText(g, "LOOPS", rc(x, y, 60, 22), cDim, font(9, 400, false, .5f), juce::Justification::centredLeft); }
        }
        else if (s.s.startsWithChar('m') && s.s.length() == 2) { paintText(g, srcLabel(s.s) + ": the macro knob on the Sound page", rc(x, y, 260, 22), cDim, font(10), juce::Justification::centredLeft); miniKnob(g, x + 266, y - 4, s.s, "Value", k); }
    }
    void paintRoute(juce::Graphics& g, juce::Rectangle<float> rAll, int k, bool withSrc)
    {
        const auto& s = ed.proc.slots[(size_t) k]; const auto r = rAll.withHeight(kRowH); const auto p = parts(r, withSrc); const float al = s.b ? .45f : 1.f; paintBox(g, r, juce::Colour(0xff17181c), cLine, 6);
        g.setColour((s.b ? cLine : cAcc)); g.fillEllipse(p.led); g.setColour(cLine); g.drawEllipse(p.led, 1);
        if (withSrc) { box(g, p.src, srcLabel(s.s), srcColour(s.s), al); paintText(g, ">", rc(p.src.getRight(), r.getY(), 12, r.getHeight()), cDim, font(11)); }
        box(g, p.dst, ed.destName(s.d), juce::Colour(), al);
        g.setColour(cDisp); g.fillRoundedRectangle(p.bar, 4); g.setColour(cLine); g.fillRect(p.bar.getCentreX(), p.bar.getY() - 3, 1.f, 14.f);
        const float ax = p.bar.getCentreX() + (float) s.a * p.bar.getWidth() / 2; g.setColour(srcColour(s.s).withMultipliedAlpha(al)); g.fillRect(juce::Rectangle<float>(std::min(ax, p.bar.getCentreX()), p.bar.getY() + 1, std::abs(ax - p.bar.getCentreX()), p.bar.getHeight() - 2)); g.setColour(cAcc.withMultipliedAlpha(al)); g.fillEllipse(ax - 6, p.bar.getCentreY() - 6, 12, 12);
        hits.push_back({ Hit::Amt, k, p.bar.expanded(0, 8), {} });
        paintText(g, (s.a > 0 ? "+" : "") + juce::String((int) std::lround(s.a * 100)) + "%", p.val, cGold.withMultipliedAlpha(al), font(11, 400, true), juce::Justification::centredRight);
        static const char* dn[3] = { "Both ways", "Up only", "Down only" }; box(g, p.dir, dn[juce::jlimit(0, 2, s.u)], juce::Colour(), al);
        const bool op = open.count(k) > 0; paintBox(g, p.more, op ? cSelBg : cBtn, op ? cLilac : cLine); paintText(g, op ? "Less" : "More", p.more, op ? cMist : cText, font(11));
        paintBox(g, p.x, cBtn, cLine); paintText(g, "x", p.x, cDim, font(11, 400, true));
        if (op) paintDetails(g, rc(rAll.getX() + 8, r.getBottom() - 2, rAll.getWidth() - 8, detH(k) - 2), k, s);
    }
    // ---- grid geometry
    juce::Rectangle<float> gridR() const { return rc(14, 38, getWidth() - 28.f, 15 * 20.f + 18); }
    juce::Rectangle<float> cellR(int row, int col, int nc) const { const auto G = gridR(); const float cw = (G.getWidth() - 96) / nc; return rc(G.getX() + 96 + col * cw + 1, G.getY() + 18 + row * 20.f + 1, cw - 2, 18); }
    juce::Rectangle<float> cellEdR() const { const auto G = gridR(); return rc(14, G.getBottom() + 10, getWidth() - 28.f, getHeight() - G.getBottom() - 24); }
    juce::Rectangle<float> cellAddR() const { const auto c = cellEdR(); return rc(c.getRight() - 140, c.getY() + 6, 132, 20); }
    juce::Rectangle<float> cellPlusR() const { const auto c = cellEdR(); return rc(c.getX() + 8, c.getY() + 32, 26, 20); }
    void paint(juce::Graphics& g) override
    {
        hits.clear(); paintBox(g, getLocalBounds().toFloat().withTrimmedTop(4), cPanel, cLine, 7); paintText(g, "MATRIX", rc(14, 8, 120, 20), cMist, font(13, 700, false, 1.f), juce::Justification::centredLeft);
        auto& sl = ed.proc.slots; const char* sn[2] = { "Routes", "Grid" }; for (int k = 0; k < 2; ++k) { const bool on = (k == 0) == list(); paintBox(g, segR(k), on ? cSelBg : cBtn, on ? cLilac : cLine); paintText(g, sn[k], segR(k), on ? cMist : cDim, font(11, 600)); }
        paintText(g, juce::String((int) sl.size()) + " / 64", rc(getWidth() - 400.f, 8, 64, 20), cDim, font(11, 400, true)); paintBox(g, addR(), cSelBg, cLilac); paintText(g, "+ Add route", addR(), cMist, font(11)); paintBox(g, clrR(), cBtn, cLine); paintText(g, "Clear all", clrR(), cText, font(11));
        if (list())
        {
            // + sits under the last route (at the top while the list is empty), as in the mockup (user, 2026-12-06)
            if (sl.empty()) { shown.clear(); plusRect = rc(14, 40, 26, 20); paintBox(g, plusR(), cSelBg, cLilac); paintText(g, "+", plusR(), cMist, font(14, 700)); paintText(g, "No routes yet. Press +, or drag a modulator circle onto any knob.", rc(48, 40, 700, 20), cDim, font(12), juce::Justification::centredLeft); return; }
            std::vector<int> ks; for (int k = first; k < (int) sl.size(); ++k) ks.push_back(k); layoutRows(ks, rc(14, 40, getWidth() - 28.f, getHeight() - 90.f), 2);
            plusRect = {}; for (auto& [k, r] : shown) if (k == (int) sl.size() - 1) plusRect = rc(r.getX(), r.getBottom() + 4, 26, 20);
            if (! plusRect.isEmpty()) { paintBox(g, plusR(), cSelBg, cLilac); paintText(g, "+", plusR(), cMist, font(14, 700)); }
            for (auto& [k, r] : shown) paintRoute(g, r, k, true);
            if (first > 0 || (int) shown.size() < (int) sl.size() - first) paintText(g, "Scroll for more routes (" + juce::String(first + 1) + " to " + juce::String(first + (int) shown.size()) + " of " + juce::String((int) sl.size()) + ")", rc(14, getHeight() - 22.f, 400, 16), cDim, font(10), juce::Justification::centredLeft);
            return;
        }
        const auto S = srcs(); const int nc = S.size(); const auto G = gridR();
        for (int c = 0; c < nc; ++c) { const auto cr = cellR(0, c, nc); juce::String t = S[c].toUpperCase(); if (t == "WHEEL") t = "WHL"; else if (t == "BEND") t = "BND"; paintText(g, t, rc(cr.getX(), G.getY(), cr.getWidth(), 16), srcColour(S[c]), font(9, 600)); }
        for (int r = 0; r < 15; ++r)
        {
            paintText(g, groupName(r), rc(G.getX(), G.getY() + 18 + r * 20.f, 92, 20), cDim, font(10), juce::Justification::centredLeft);
            for (int c = 0; c < nc; ++c)
            {
                float amt = 0; int cnt = 0; bool allB = true; double one = 0; for (auto& s : sl) if (s.s == S[c] && Ed::rowOf(s.d) == r) { amt = std::max(amt, (float) std::abs(s.a)); ++cnt; one = s.a; if (!s.b) allB = false; }
                const auto cr = cellR(r, c, nc); const bool sel = r == selR && c == selC, hot = r == hotR && c == hotC;
                if (cnt > 0) { g.setColour(srcColour(S[c]).withAlpha(allB ? .15f : .35f + .65f * amt)); g.fillRoundedRectangle(cr, 3); paintText(g, cnt > 1 ? juce::String(cnt) + "x" : juce::String((one > 0 ? "+" : "") + juce::String((int) std::lround(one * 100))), cr, juce::Colour(0xff0b0b0d), font(9, 600, true)); }
                else { g.setColour(hot ? cSelBg : cBtn); g.fillRoundedRectangle(cr, 3); }
                g.setColour(sel ? cText : hot ? cLilac : cLine); g.drawRoundedRectangle(cr.reduced(.5f), 3, sel ? 1.6f : 1.f);
            }
        }
        const auto ce = cellEdR(); paintBox(g, ce, juce::Colour(0xff141518), cLine, 6); shown.clear();
        if (selR < 0 || selC < 0 || selC >= nc) { paintText(g, "Click a cell to edit its routes here. Scroll a coloured cell to change its amount (Shift = fine).", rc(ce.getX() + 10, ce.getY() + 6, ce.getWidth() - 20, 20), cDim, font(11), juce::Justification::centredLeft); return; }
        paintText(g, srcLabel(S[selC]) + "  >  " + groupName(selR), rc(ce.getX() + 10, ce.getY() + 6, 400, 20), srcColour(S[selC]), font(12, 700), juce::Justification::centredLeft); paintBox(g, cellAddR(), cSelBg, cLilac); paintText(g, "+ Add route here", cellAddR(), cMist, font(11));
        std::vector<int> ks; for (int k = 0; k < (int) sl.size(); ++k) if (sl[(size_t) k].s == S[selC] && Ed::rowOf(sl[(size_t) k].d) == selR) ks.push_back(k);
        layoutRows(ks, rc(ce.getX() + 8, ce.getY() + 32, ce.getWidth() - 16, ce.getHeight() - 36), 1); for (auto& [k, r] : shown) paintRoute(g, r, k, false);
        if (ks.empty()) { paintBox(g, cellPlusR(), cSelBg, cLilac); paintText(g, "+", cellPlusR(), cMist, font(14, 700)); paintText(g, "No route yet: press + or Add route here.", rc(ce.getX() + 42, ce.getY() + 32, 400, kRowH), cDim, font(11), juce::Justification::centredLeft); }
    }
    int hitRoute(juce::Point<float> p, juce::Rectangle<float>& r) const { for (auto& [k, rr] : shown) if (rr.withHeight(kRowH).contains(p)) { r = rr.withHeight(kRowH); return k; } return -1; }
    void commit() { ed.proc.commitSlots(); repaint(); if (auto* pr = getParentComponent()) pr->repaint(); }
    void setAmt(int k, juce::Rectangle<float> bar, float x) { auto& sl = ed.proc.slots; if (k < 0 || k >= (int) sl.size()) return; double a = juce::jlimit(-1.0, 1.0, (double) ((x - bar.getCentreX()) / (bar.getWidth() / 2))); if (std::abs(a) < .02) a = 0; sl[(size_t) k].a = std::round(a * 100) / 100; commit(); }
    void menu(juce::PopupMenu& m, std::function<void(int)> fn) { juce::Component::SafePointer<MatrixPage> self(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withMousePosition(), [self, fn](int r) { if (self != nullptr && r > 0) fn(r); }); }
    void pickDest(int k, int onlyRow)
    {
        auto m = ed.destMenu(fxIds, onlyRow); menu(m, [this, k](int r) { auto& sl = ed.proc.slots; if (k >= (int) sl.size()) return; if (r >= 50000) sl[(size_t) k].d = fxIds[r - 50000]; else sl[(size_t) k].d = kParams[r - 10000].key; commit(); });
    }
    void pickSrc(int k)
    {
        juce::PopupMenu m, sub[4]; const char* gn[4] = { "Modulators", "Macros", "Playing", "Old global LFOs" }; const auto S = srcs(); for (int i = 0; i < S.size(); ++i) { const auto id = S[i]; const int gi = id.startsWithChar('e') ? 0 : (id.startsWithChar('m') && id.length() == 2) ? 1 : (id.startsWithChar('l') && id.length() == 2) ? 3 : 2; sub[gi].addItem(i + 1, srcLabel(id), true, k < (int) ed.proc.slots.size() && ed.proc.slots[(size_t) k].s == id); }
        for (int i = 0; i < 4; ++i) if (sub[i].getNumItems() > 0) m.addSubMenu(gn[i], sub[i]); menu(m, [this, k, S](int r) { auto& sl = ed.proc.slots; if (k >= (int) sl.size()) return; sl[(size_t) k].s = S[r - 1]; commit(); });
    }
    void pickParam(const juce::String& key)
    {
        auto* p = prm(key); if (p == nullptr) return; const auto items = p->getAllValueStrings(); juce::PopupMenu m; const int cur = (int) std::lround(pv(key)); const double mn = p->getNormalisableRange().start;
        for (int i = 0; i < items.size(); ++i) m.addItem(i + 1, items[i], true, i == cur - (int) mn); menu(m, [this, key, mn](int r) { if (auto* q = prm(key)) q->setValueNotifyingHost(q->convertTo0to1((float) (mn + r - 1))); repaint(); });
    }
    // hits in the details strip of an open route: the boxes are found by position (curve, mode, loop, shape, sync)
    bool detailsClick(juce::Point<float> p)
    {
        for (auto& [k, rr] : shown)
        {
            if (!open.count(k)) continue; const auto d = rc(rr.getX() + 8, rr.getY() + kRowH - 2, rr.getWidth() - 8, detH(k) - 2); if (!d.contains(p)) continue; const auto& s = ed.proc.slots[(size_t) k];
            const float y1 = d.getY() + 6, y2 = y1 + 30; float x = d.getX() + 22 + 44;
            if (rc(d.getX() + 414, y1, 130, 22).contains(p)) { juce::PopupMenu m; m.addItem(1, "Via: none", true, s.v.isEmpty()); for (int i = 0; i < kNumSrc; ++i) if (juce::String(srcId(i)) != s.s && srcShown(ed.proc, i)) m.addItem(100 + i, juce::String("Via ") + srcName(i), true, s.v == srcId(i));
                menu(m, [this, k](int r) { if (k < (int) ed.proc.slots.size() && r > 0) { ed.proc.slots[(size_t) k].v = r == 1 ? juce::String() : juce::String(srcId(r - 100)); commit(); } }); return true; }
            if (rc(x, y1, 104, 22).contains(p)) { juce::PopupMenu m; const char* cn[4] = { "Linear", "Exponential", "Logarithmic", "S-curve" }; for (int i = 0; i < 4; ++i) m.addItem(i + 1, cn[i], true, s.c == i); menu(m, [this, k](int r) { if (k < (int) ed.proc.slots.size()) { ed.proc.slots[(size_t) k].c = r - 1; commit(); } }); return true; }
            if (s.s.startsWithChar('e') && s.s.length() >= 2 && s.s.substring(1).containsOnly("0123456789"))
            {
                const juce::String k0 = s.s + "."; x = d.getX() + 22 + 52; if (rc(x, y2, 80, 22).contains(p)) { pickParam(k0 + "mode"); return true; } x += 86; const int md = (int) pv(k0 + "mode");
                if (md == 1) { if (rc(x, y2, 110, 22).contains(p)) { pickParam(k0 + "loop"); return true; } x += 116 + 50; if (rc(x, y2, 80, 22).contains(p)) { pickParam(k0 + "sync"); return true; } }
                else if (md >= 2) { if (rc(x, y2, 100, 22).contains(p)) { pickParam(k0 + (md == 2 ? "lsh" : "rsh")); return true; } x += 106; if (rc(x, y2, 70, 22).contains(p)) { pickParam(k0 + "lsy"); return true; } }
            }
            return true;
        }
        return false;
    }
    int hitAt(juce::Point<float> p) const { for (int i = 0; i < (int) hits.size(); ++i) if (hits[(size_t) i].r.contains(p)) return i; return -1; }
    void applyHit(const Hit& h, const juce::MouseEvent& e)
    {
        auto& sl = ed.proc.slots; if (h.k >= (int) sl.size()) return;
        if (h.kind == Hit::Amt) setAmt(h.k, h.r.reduced(0, 8), e.position.x);
        else if (h.kind == Hit::Smooth) { const auto b = h.r.reduced(4, 6); sl[(size_t) h.k].sm = std::round(juce::jlimit(0.0, 1.0, (double) ((e.position.x - b.getX()) / b.getWidth())) * 200) * 5; commit(); }
        else { const auto bk = bindParam(ed.proc, h.key); if (bk.valid()) { bk.set(bk.fromN(juce::jlimit(0.0, 1.0, (double) (dragV0 + (dragY0 - e.position.y) / 200.f)))); repaint(); } }
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        const auto p = e.position; auto& sl = ed.proc.slots; dragHit = -1;
        for (int k = 0; k < 2; ++k) if (segR(k).contains(p)) { ed.matrixList = k == 0; repaint(); return; }
        if (addR().contains(p) || (list() && ! plusR().isEmpty() && plusR().contains(p))) { if (sl.size() < 64) { SlotDesc s; s.s = "e2"; s.d = "f1.cut"; s.a = .5; sl.push_back(s); ed.matrixList = true; first = juce::jmax(0, (int) sl.size() - 16); commit(); } return; }
        if (clrR().contains(p)) { sl.clear(); open.clear(); first = 0; selR = selC = -1; commit(); return; }
        const int hi = hitAt(p); if (hi >= 0) { dragHit = hi; dragY0 = p.y; const auto& h = hits[(size_t) hi]; if (h.kind == Hit::Knob) { const auto bk = bindParam(ed.proc, h.key); dragV0 = bk.valid() ? (float) bk.toN(bk.get()) : 0.f; if (auto* q = prm(h.key)) q->beginChangeGesture(); } else applyHit(h, e); return; }
        if (!list())
        {
            const auto S = srcs(); for (int r = 0; r < 15; ++r) for (int c = 0; c < S.size(); ++c) if (cellR(r, c, S.size()).contains(p)) { selR = r; selC = c; repaint(); return; }
            bool emptyCell = true; if (selR >= 0) for (auto& s : sl) if (s.s == S[selC] && Ed::rowOf(s.d) == selR) emptyCell = false;
            if (selR >= 0 && (cellAddR().contains(p) || (emptyCell && cellPlusR().contains(p))) && sl.size() < 64) { const auto src = S[selC]; juce::StringArray used; for (auto& s : sl) if (s.s == src && Ed::rowOf(s.d) == selR) used.add(s.d); juce::String d;
                for (int i = 0; i < kNumParams && d.isEmpty(); ++i) if (kParams[i].kind != PK::List && Ed::rowOf(kParams[i].key) == selR && !used.contains(kParams[i].key)) d = kParams[i].key;
                if (d.isNotEmpty()) { SlotDesc s; s.s = src; s.d = d; s.a = .5; sl.push_back(s); commit(); } else if (selR == 12) { SlotDesc s; s.s = src; s.d = "f1.cut"; s.a = .5; sl.push_back(s); commit(); pickDest((int) sl.size() - 1, 12); } return; }
        }
        if (detailsClick(p)) return;
        juce::Rectangle<float> r; const int k = hitRoute(p, r); if (k < 0) return; const bool ws = list(); const auto P = parts(r, ws);
        if (P.led.expanded(4).contains(p)) { sl[(size_t) k].b = !sl[(size_t) k].b; commit(); }
        else if (ws && P.src.contains(p)) pickSrc(k);
        else if (P.dst.contains(p)) pickDest(k, list() ? -1 : selR);
        else if (P.dir.contains(p)) { juce::PopupMenu m; const char* dn[3] = { "Both ways", "Up only", "Down only" }; for (int i = 0; i < 3; ++i) m.addItem(i + 1, dn[i], true, sl[(size_t) k].u == i); menu(m, [this, k](int rr) { if (k < (int) ed.proc.slots.size()) { ed.proc.slots[(size_t) k].u = rr - 1; commit(); } }); }
        else if (P.more.contains(p)) { if (open.count(k)) open.erase(k); else open.insert(k); repaint(); }
        else if (P.x.contains(p)) { sl.erase(sl.begin() + k); open.clear(); first = juce::jlimit(0, juce::jmax(0, (int) sl.size() - 1), first); commit(); }
    }
    void mouseDrag(const juce::MouseEvent& e) override { if (dragHit >= 0 && dragHit < (int) hits.size()) { const Hit h = hits[(size_t) dragHit]; applyHit(h, e); } }
    void mouseUp(const juce::MouseEvent&) override { if (dragHit >= 0 && dragHit < (int) hits.size() && hits[(size_t) dragHit].kind == Hit::Knob) if (auto* q = prm(hits[(size_t) dragHit].key)) q->endChangeGesture(); dragHit = -1; }
    void mouseDoubleClick(const juce::MouseEvent& e) override
    {
        const int hi = hitAt(e.position); if (hi < 0) return; const auto& h = hits[(size_t) hi]; auto& sl = ed.proc.slots; if (h.k >= (int) sl.size()) return;
        if (h.kind == Hit::Amt) { sl[(size_t) h.k].a = 0; commit(); } else if (h.kind == Hit::Smooth) { sl[(size_t) h.k].sm = 0; commit(); } else if (auto* p = prm(h.key)) { p->setValueNotifyingHost(p->getDefaultValue()); repaint(); }
    }
    void mouseMove(const juce::MouseEvent& e) override { if (list()) return; const auto S = srcs(); int hr = -1, hc = -1; for (int r = 0; r < 15; ++r) for (int c = 0; c < S.size(); ++c) if (cellR(r, c, S.size()).contains(e.position)) { hr = r; hc = c; } if (hr != hotR || hc != hotC) { hotR = hr; hotC = hc; repaint(); } }
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        auto& sl = ed.proc.slots; const double st = (e.mods.isShiftDown() ? .01 : .02) * (w.deltaY > 0 ? 1 : -1);
        const int hi = hitAt(e.position); if (hi >= 0 && hits[(size_t) hi].kind == Hit::Knob) { const auto bk = bindParam(ed.proc, hits[(size_t) hi].key); if (bk.valid()) bk.set(bk.fromN(juce::jlimit(0.0, 1.0, bk.toN(bk.get()) + st))); repaint(); return; }
        juce::Rectangle<float> r; const int k = hitRoute(e.position, r); if (k >= 0) { sl[(size_t) k].a = juce::jlimit(-1.0, 1.0, std::round((sl[(size_t) k].a + st) * 100) / 100); commit(); return; }
        if (!list()) { const auto S = srcs(); for (int rr = 0; rr < 15; ++rr) for (int c = 0; c < S.size(); ++c) if (cellR(rr, c, S.size()).contains(e.position)) { bool any = false; for (auto& s : sl) if (s.s == S[c] && Ed::rowOf(s.d) == rr) { s.a = juce::jlimit(-1.0, 1.0, std::round((s.a + st * 2.5) * 100) / 100); any = true; } if (any) commit(); return; } return; }
        first = juce::jlimit(0, juce::jmax(0, (int) sl.size() - 1), first + (w.deltaY < 0 ? 2 : -2)); repaint();
    }
};

#include "EditorWave.inc"
#include "EditorPresets.inc"
#include "EditorRoll.inc"
#include "EditorSeq.inc"

// ================================================================= the stage: static look of the mockup plus the live controls
struct Ed::Stage : public juce::Component, public juce::FileDragAndDropTarget
{
    // audio files dropped on an oscillator panel of the Sound page load into that oscillator (several files make a key map)
    static constexpr const char* kDropExt = "wav;wave;aiff;aif;aifc;flac;ogg;oga;mp3;sf2;sf3;sfz";
    bool isInterestedInFileDrag(const juce::StringArray& f) override { for (auto& s : f) if (juce::File(s).hasFileExtension(kDropExt) || juce::File(s).isDirectory()) return true; return false; }
    void filesDropped(const juce::StringArray& f, int x, int y) override
    {
        if (ed.page != 0) return; Widget* best = nullptr;
        for (auto* ch : getChildren()) if (auto* w = dynamic_cast<Widget*>(ch)) if (w->isVisible() && w->type == 'c' && w->c != nullptr && w->c->a == 4) { const auto b = w->getBounds(); if (x >= b.getX() - 12 && x <= b.getX() + b.getWidth() * 1.14f && y >= b.getY() - 30 && y <= b.getY() + 380) best = w; }
        if (best == nullptr) return; const int o = ed.oscOf(best->c->grp); juce::Array<juce::File> fs;
        for (auto& s : f) { const juce::File fl(s); if (fl.isDirectory()) { for (auto& c : fl.findChildFiles(juce::File::findFiles, true, "*.sfz;*.sf2;*.sf3")) fs.add(c); } else if (fl.hasFileExtension(kDropExt)) fs.add(fl); } // a dropped folder: its .sfz or SoundFont
        ed.loadIntoOsc(o, fs, true);
    }
    // the voice counter: click to pick the polyphony, scroll on it to step it
    static juce::Rectangle<float> polyArea() { for (int i = 0; i < kNumTexts; ++i) if (kTexts[i].dyn == 3) return rc(kTexts[i].x - 20, kTexts[i].y - 4, kTexts[i].w + 40, 58); return {}; }
    static const std::vector<int>& polys() { static const std::vector<int> v { 1, 2, 4, 6, 8, 12, 16, 24, 32, 48, 64, 96, 128, 192, 256 }; return v; }
    void setPoly(int v) { if (auto* p = ed.proc.apvts.getParameter("poly")) { p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1((float) v)); p->endChangeGesture(); } repaint(); }
    static juce::Rectangle<float> arrowArea(bool up) { const char* want = up ? "\xe2\x96\xb2" : "\xe2\x96\xbc"; for (int i = 0; i < kNumTexts; ++i) if (kTexts[i].page < 0 && std::strcmp(kTexts[i].s, want) == 0) return rc(kTexts[i].x - 8, kTexts[i].y - 3, kTexts[i].w + 16, kTexts[i].h + 6); return {}; }
    void stepPoly(int d) { const auto& L = polys(); const int cur = (int) ed.proc.paramValue(idx().poly); int i = 0; while (i + 1 < (int) L.size() && L[(size_t) i] < cur) ++i; if (L[(size_t) i] > cur && d < 0) --i; i += d > 0 ? 1 : -1; if (i >= 0 && L[(size_t) juce::jlimit(0, (int) L.size() - 1, i)] == cur) i += d > 0 ? 1 : -1; setPoly(L[(size_t) juce::jlimit(0, (int) L.size() - 1, i)]); }
    float wheelAcc = 0, polyY = 0; bool polyDrag = false, polyMoved = false;
    // double click a macro name (bottom left) to rename it, as in the mockup: Enter saves, Escape cancels
    void mouseDoubleClick(const juce::MouseEvent& e) override
    {
        for (const auto& t : kTexts)
        {
            const juce::String s = juce::String::fromUTF8(t.s); if (t.page >= 0 || ! s.startsWith("Macro ") || s.length() != 7) continue;
            if (! juce::Rectangle<float>(t.x - 4, t.y - 2, juce::jmax(t.w, 70.f) + 8, t.h + 4).contains(e.position)) continue;
            const int mi = s.getLastCharacter() - '1'; if (mi < 0 || mi >= ed.proc.macroNames.size()) return;
            auto* aw = new juce::AlertWindow("Name for fast control " + juce::String(mi + 1), {}, juce::MessageBoxIconType::NoIcon, this); aw->addTextEditor("n", ed.proc.macroNames[mi]);
            aw->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey)); aw->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
            juce::Component::SafePointer<Stage> self(this);
            aw->enterModalState(true, juce::ModalCallbackFunction::create([self, aw, mi](int r) { if (self != nullptr && r == 1) { const auto n = aw->getTextEditorContents("n").trim().substring(0, 14); if (n.isNotEmpty()) { self->ed.proc.macroNames.set(mi, n); self->ed.proc.updateHostDisplay(); self->repaint(); } } }), true);
            if (auto* te = aw->getTextEditor("n")) { te->selectAll(); te->grabKeyboardFocus(); }
            return;
        }
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        polyDrag = polyArea().contains(e.position); polyMoved = false; polyY = e.position.y; // press and drag up or down changes polyphony; a press without dragging opens the list
    }
    void mouseDrag(const juce::MouseEvent& e) override { if (!polyDrag) return; const float d = polyY - e.position.y; if (std::abs(d) >= 14) { stepPoly(d > 0 ? 1 : -1); polyY = e.position.y; polyMoved = true; } }
    void mouseUp(const juce::MouseEvent& e) override
    {
        const bool was = polyDrag && !polyMoved; polyDrag = false; if (!was || !polyArea().contains(e.position)) return; juce::PopupMenu m; m.addSectionHeader("Polyphony"); const int cur = (int) ed.proc.paramValue(idx().poly);
        for (int v : polys()) m.addItem(v, juce::String(v) + (v == 1 ? " voice" : " voices"), true, v == cur);
        juce::Component::SafePointer<Stage> self(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(polyArea().toNearestInt())), [self](int r) { if (self != nullptr && r > 0) self->setPoly(r); });
    }
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (!polyArea().contains(e.position) || w.deltaY == 0) return; wheelAcc += w.deltaY; if (std::abs(wheelAcc) < .12f) return; stepPoly(wheelAcc > 0 ? 1 : -1); wheelAcc = 0; // trackpads send many small steps: add them up
    }
    void mouseMove(const juce::MouseEvent& e) override { setMouseCursor(polyArea().contains(e.position) ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor); }
    Ed& ed; juce::OwnedArray<Widget> widgets; std::unique_ptr<juce::Drawable> logo; std::unique_ptr<Keyboard> kb; std::unique_ptr<FxPage> fx; std::unique_ptr<MatrixPage> matrix; std::unique_ptr<WavePage> wave; std::unique_ptr<PresetBrowser> pbrowser; std::unique_ptr<RollPanel> roll; std::unique_ptr<SeqPanel> seqp; std::unique_ptr<Overlay> over;
    explicit Stage(Ed& e) : ed(e)
    {
        setBounds(0, 0, (int) kW, (int) kH); setOpaque(true); logo = juce::Drawable::createFromImageData(WhiskerBinary::logo_svg, (size_t) WhiskerBinary::logo_svgSize);
        for (int i = 0; i < kNumCtls; ++i) { auto* w = widgets.add(new Widget(ed, &kCtls[i])); addChildComponent(w); }
        kb = std::make_unique<Keyboard>(ed); addAndMakeVisible(*kb); fx = std::make_unique<FxPage>(ed); addChildComponent(*fx); matrix = std::make_unique<MatrixPage>(ed); addChildComponent(*matrix); wave = std::make_unique<WavePage>(ed); addChildComponent(*wave); pbrowser = std::make_unique<PresetBrowser>(ed); addChildComponent(*pbrowser); roll = std::make_unique<RollPanel>(ed); addChildComponent(*roll); seqp = std::make_unique<SeqPanel>(ed); addChildComponent(*seqp); over = std::make_unique<Overlay>(ed); addChildComponent(*over);
        showPage();
    }
    void syncVars() { for (auto* w : widgets) w->setVisible((w->c->page < 0 || w->c->page == ed.page) && ed.varOn(w->c->var, w->c->grp)); repaint(); }
    void showPage() { for (auto* w : widgets) w->setVisible((w->c->page < 0 || w->c->page == ed.page) && ed.varOn(w->c->var, w->c->grp)); fx->setVisible(ed.page == 3); matrix->setVisible(ed.page == 2); matrix->toFront(false); wave->setVisible(ed.page == 6); roll->setVisible(ed.page == 5); seqp->setVisible(ed.page == 5); if (ed.page == 3) fx->rebuild(); repaint(); }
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
            if (t.page < 0 && (s == "WhiskerWave" || s == "Whisker" || s == "Wave" || s == "STUDIO 87")) { if (s == "WhiskerWave" || s == "Whisker") paintWordmark(g, t.x, t.y); continue; }
            if (t.dyn == 4) s = juce::String((int) ed.proc.slots.size()) + " / 64"; else if (t.dyn == 5 || t.dyn == 6) s = kFilterTips[juce::jlimit(0, kNumFilterTypes - 1, (int) ed.proc.paramValue(pidx(t.dyn == 5 ? "f1.type" : "f2.type")))];
            if (t.dyn == 2) s = "LIM " + juce::String(-std::abs(ed.proc.limGr.load()), 1) + " dB"; else if (t.dyn == 3) s = juce::String(ed.proc.voicesOn.load()); else if (t.dyn == 8) s = "of " + juce::String((int) ed.proc.paramValue(idx().poly)); else if (t.dyn >= 10) { const int bi = t.dyn - 10; static const char* bn[12] = {"t0", "t1", "t2", "t3", "t4", "t5", "t6", "t7", "x1", "x2", "fx", "mst"}; const int pi = pidx(std::string("bus.") + bn[bi] + ".vol"); const float v = pi >= 0 ? ed.proc.paramValue(pi) : 0.f; s = v <= -59.9f ? juce::String("-inf dB") : juce::String(v, 1) + " dB"; }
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
    setLookAndFeel(&laf); tip.setLookAndFeel(&laf); Theme::get().apply(proc.theme()); TextSize::get().set(proc.textSize()); tip.setMillisecondsBeforeTipAppears(proc.tipsOn() ? 500 : 100000000); setWantsKeyboardFocus(true); std::fill(std::begin(qDown), std::end(qDown), -1);
    stage = std::make_unique<Stage>(*this); addAndMakeVisible(*stage);
    const float aspect = (kW + 2 * kCheek) / kH; limits.setFixedAspectRatio(aspect); limits.setSizeLimits((int) ((kW + 2 * kCheek) * .55f), (int) (kH * .55f), (int) ((kW + 2 * kCheek) * 2.f), (int) (kH * 2.f));
    setConstrainer(&limits); setResizable(true, true);
    if (proc.editorW > 300 && proc.editorH > 200) setSize((int) std::round(proc.editorH * (kW + 2 * kCheek) / kH), proc.editorH); else defaultSize(); // the window opens at its default size, or the size you left it at
    proc.patchChanged.addChangeListener(this); startTimerHz(30);
    // Development aid: with WW_SNAPSHOT_DIR set, the standalone app saves a picture of every page there and quits (used by CI to check the window).
    if (juce::SystemStats::getEnvironmentVariable("WW_WAVETEST", {}).isNotEmpty())
    {   // Development aid: the Wave Lab formula parser against the values the mockup gives (tools/wave_formula_ref.json)
        juce::String out;
        for (auto& pr : kWfPresets) { WfExpr E; E.parse(pr[1]); std::vector<double> all((size_t) kWF * kWN); for (int q = 0; q < kWF; ++q) { double* o = &all[(size_t) q * kWN]; for (int j = 0; j < kWN; ++j) { const double v = E.ev(E.root, (double) j / kWN, (double) q / (kWF - 1)); o[j] = std::isfinite(v) ? v : 0.0; } wlDc(o); wlNorm(o); }
            double pk = 0, rms = 0; for (int j = 0; j < kWN; ++j) { const double v = all[(size_t) 16 * kWN + (size_t) j]; pk = std::max(pk, std::abs(v)); rms += v * v; }
            out << pr[0] << " | " << juce::String(pk, 3) << " | " << juce::String(std::sqrt(rms / kWN), 4) << " | " << juce::String(all[100], 6) << " | " << juce::String(all[(size_t) 31 * kWN + 1000], 6) << "\n"; }
        for (auto* t : { "sin(", "2+*3", "foo(x)", "sin(x,1)", "x)", "pow(2)" }) { WfExpr E; out << t << ": " << (E.parse(t) ? juce::String("PARSED") : E.err + " @" + juce::String(E.errPos)) << "\n"; }
        for (auto* t : { "2^3^2", "-2^2", "10%3", "-7%3", "min(3,max(1,2))", "clamp(5,0,1)", "tri(0.25)", "saw(0)", "sqr(0.75)", "1/0", "frac(-0.25)", "2*pi", "sign(-3)" }) { WfExpr E; E.parse(t); out << t << " = " << juce::String(E.ev(E.root, 0, 0), 12) << "\n"; }
        std::cout << out << std::flush; juce::MessageManager::callAsync([] { juce::JUCEApplicationBase::quit(); });
    }
    if (juce::SystemStats::getEnvironmentVariable("WW_HQTEST", {}).isNotEmpty()) { const auto r = proc.hqSelfTest(juce::SystemStats::getEnvironmentVariable("WW_HQTEST", {})); std::cout << r << std::flush; juce::MessageManager::callAsync([] { juce::JUCEApplicationBase::quit(); }); }
    if (juce::SystemStats::getEnvironmentVariable("WW_SFDUMP", {}).isNotEmpty()) { std::cout << proc.sfDump(juce::SystemStats::getEnvironmentVariable("WW_SFDUMP", {})) << std::flush; juce::MessageManager::callAsync([] { juce::JUCEApplicationBase::quit(); }); }
    if (juce::SystemStats::getEnvironmentVariable("WW_SFTEST", {}).isNotEmpty()) { const auto r = proc.sfSelfTest(juce::SystemStats::getEnvironmentVariable("WW_SFTEST", {})); std::cout << r << std::flush; juce::MessageManager::callAsync([] { juce::JUCEApplicationBase::quit(); }); }
    if (juce::SystemStats::getEnvironmentVariable("WW_PMEASURE", {}).isNotEmpty()) { const auto r = proc.presetMeasure(juce::SystemStats::getEnvironmentVariable("WW_PMEASURE", {}), juce::SystemStats::getEnvironmentVariable("WW_PMDIR", {})); std::cout << r << std::flush; juce::MessageManager::callAsync([] { juce::JUCEApplicationBase::quit(); }); }
    if (juce::SystemStats::getEnvironmentVariable("WW_SEEDTEST", {}).isNotEmpty()) { const auto r = proc.seedSelfTest(); std::cout << r << std::flush; juce::MessageManager::callAsync([] { juce::JUCEApplicationBase::quit(); }); }
    if (juce::SystemStats::getEnvironmentVariable("WW_MIGTEST", {}).isNotEmpty()) { // old saves with filter 3 on keep their sound: routes 1..3 become 5..7
        juce::String r; auto run = [&](int ver, bool f3) { auto* o = new juce::DynamicObject(); juce::var v(o); o->setProperty("v", ver); auto* p = new juce::DynamicObject(); if (f3) p->setProperty("f3.type", 2); p->setProperty("a.rt", 1); p->setProperty("s.rt", 3); p->setProperty("s.srt", 4); o->setProperty("p", juce::var(p));
            proc.applyPatch(v, "t"); r << (int) proc.paramValue(pidx("a.rt")) << "," << (int) proc.paramValue(pidx("s.rt")) << "," << (int) proc.paramValue(pidx("s.srt")) << " "; };
        run(6, true); run(6, false); run(7, true);
        { auto* o = new juce::DynamicObject(); juce::var v(o); o->setProperty("v", 7); auto* p = new juce::DynamicObject(); p->setProperty("a.mm", 1); p->setProperty("a.ma", 0.8); p->setProperty("b.mm", 2); p->setProperty("b.ma", 0.8); o->setProperty("p", juce::var(p)); proc.applyPatch(v, "t");
          r << "fm " << juce::String(proc.paramValue(pidx("a.ma")), 4) << "," << juce::String(proc.paramValue(pidx("b.ma")), 4) << " "; }
        { auto* o = new juce::DynamicObject(); juce::var v(o); o->setProperty("v", 8); auto* p = new juce::DynamicObject(); p->setProperty("a.eng", 4); p->setProperty("a.csh", 0.2); p->setProperty("b.csh", 0.8); o->setProperty("p", juce::var(p)); proc.applyPatch(v, "t");
          r << "csh " << juce::String(proc.paramValue(pidx("a.csh")), 4) << "," << juce::String(proc.paramValue(pidx("b.csh")), 4) << " "; }
        for (int fct = 0; fct < 2; ++fct) { auto* o = new juce::DynamicObject(); juce::var v(o); o->setProperty("v", 9); if (fct) o->setProperty("fact", 1); o->setProperty("p", juce::var(new juce::DynamicObject())); proc.applyPatch(v, "t"); r << (fct ? "," : "sch ") << (int) proc.paramValue(pidx("a.sch")); }
        std::cout << "MIGTEST " << r << "(want 5,7,4 1,3,4 1,3,4 fm 0.5195,0.8000 csh 0.3684,0.8000 sch 0,1)" << std::endl; juce::MessageManager::callAsync([] { juce::JUCEApplicationBase::quit(); }); }
    if (juce::SystemStats::getEnvironmentVariable("WW_SMPTEST", {}).isNotEmpty()) { const auto r = proc.smpSelfTest(); std::cout << r << std::flush; juce::MessageManager::callAsync([] { juce::JUCEApplicationBase::quit(); }); }
    if (juce::SystemStats::getEnvironmentVariable("WW_KEYTEST", {}).isNotEmpty()) { std::cout << RollPanel::keyTest() << std::flush; juce::MessageManager::callAsync([] { juce::JUCEApplicationBase::quit(); }); }
    if (juce::SystemStats::getEnvironmentVariable("WW_ROLLTEST", {}).isNotEmpty()) { const auto r = proc.rollSelfTest(); std::cout << r << std::flush; juce::MessageManager::callAsync([] { juce::JUCEApplicationBase::quit(); }); }
    const auto snapDir = juce::SystemStats::getEnvironmentVariable("WW_SNAPSHOT_DIR", {});
    { const auto set = juce::SystemStats::getEnvironmentVariable("WW_SNAPSET", {}); // Development aid: "a.eng=4;b.on=1" sets parameters before the snapshots
      for (auto it : juce::StringArray::fromTokens(set, ";", "")) { const auto k = it.upToFirstOccurrenceOf("=", false, false).replace(".", "_"); if (k == "fsel") { fSel = it.fromFirstOccurrenceOf("=", false, false).getIntValue(); continue; } if (auto* p = proc.apvts.getParameter(k)) p->setValueNotifyingHost(p->convertTo0to1(it.fromFirstOccurrenceOf("=", false, false).getFloatValue())); } }
    if (snapDir.isNotEmpty())
    {
        juce::Component::SafePointer<Ed> self(this);
        juce::Timer::callAfterDelay(1500, [self, snapDir] {
            if (self == nullptr) return; self->tip.setMillisecondsBeforeTipAppears(10000000); self->tip.hideTip(); juce::File dir(snapDir); dir.createDirectory(); self->setSize((int) (kW + 2 * kCheek), (int) kH);
            auto shot = [&](const juce::String& name) { const auto img = self->createComponentSnapshot(self->getLocalBounds(), true, 1.f); juce::FileOutputStream os(dir.getChildFile(name + ".png")); if (os.openedOk()) { os.setPosition(0); os.truncate(); juce::PNGImageFormat().writeImageToStream(img, os); } };
            static const char* names[8] = {"sound", "filter", "mod", "fx", "mixer", "arp", "wave", "presets"};
            for (int i = 0; i < 7; ++i) { self->setPage(i); if (i == 5) self->stage->roll->generate(4242); shot(names[i]); }
            self->setPage(0); self->showPresetBrowser(); shot("presets"); self->stage->pbrowser->close();
            self->proc.setCurrentProgram(4); self->rebindAll(); self->setPage(3); self->stage->fx->bus = 0; self->stage->fx->rebuild(); shot("fx_preset"); self->setPage(0); shot("sound_preset"); self->zoomTo(0); shot("zoom_osc"); self->zoomTo(5); shot("zoom_filter"); self->setPage(4); self->zoomTo(1); shot("zoom_mixer"); self->setPage(1); shot("filter_preset"); self->addRoute("l1", "f1.cut", .4); self->addRoute("e2", "a.pos", -.6); self->addRoute("m1", "f1.res", .3); self->setPage(2); shot("mod_preset"); self->matrixList = true; self->setPage(2); shot("mod_list"); { auto& sl = self->proc.slots; if (sl.size() >= 2) { sl[1].u = 2; sl[1].c = 1; sl[1].sm = 80; self->proc.commitSlots(); } self->stage->matrix->open = { 0, 1 }; self->stage->matrix->repaint(); shot("mod_more"); self->stage->matrix->open.clear(); } self->dragMove("l2", { 400.f, 300.f }); self->matrixList = false; self->setPage(0); shot("sound_routes"); self->dragSrc.clear();
            auto setP = [&](const char* id, float v) { if (auto* q = self->proc.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
            self->envSel = 3; setP("e3_mode", 1); self->rebindAll(); self->stage->syncVars(); shot("sound_draw"); setP("e3_mode", 2); self->stage->syncVars(); shot("sound_lfo"); setP("e3_mode", 3); self->stage->syncVars(); shot("sound_random"); setP("e3_mode", 0); setP("a_eng", 1); self->stage->syncVars(); shot("sound_sample"); setP("a_eng", 0); self->stage->syncVars();
            self->showShapeEditor("e2"); shot("shape_editor"); self->stage->over->close(); self->showGuide(); shot("guide"); self->stage->over->close();
            { auto& fxp = *self->stage->fx; self->proc.chains[10].clear(); for (auto ty : { "deq", "mbc", "purr", "mbw", "wider", "voc", "dmaster", "lapcat", "mbdist", "squeeze", "fatcat", "chorus", "phaser" }) if (auto nd = self->proc.makeNode(ty)) self->proc.chains[10].push_back(nd); self->proc.commitChains(); self->setPage(3); fxp.bus = 10; fxp.rebuild(); shot("fx_rack"); fxp.vp.setViewPosition(0, 560); shot("fx_rack2"); fxp.vp.setViewPosition(0, 1150); shot("fx_rack3"); }
            { auto& fxp = *self->stage->fx; self->proc.chains[10].clear(); for (auto ty : { "envf", "freeze", "fshift", "gate", "gran", "haas", "pitch", "purrvc", "ring", "rotary", "stutter", "subx", "talk", "trans", "tune", "unison", "util", "vocal", "xdelay" }) if (auto nd = self->proc.makeNode(ty)) self->proc.chains[10].push_back(nd); self->proc.commitChains(); self->setPage(3); fxp.bus = 10; fxp.rebuild(); for (int k = 0; k < 8; ++k) { fxp.vp.setViewPosition(0, k * 570); shot("fx_new" + juce::String(k + 1)); } }
            { auto& fxp = *self->stage->fx; self->proc.chains[10].clear(); for (auto ty : { "charfx", "deck" }) if (auto nd = self->proc.makeNode(ty)) self->proc.chains[10].push_back(nd); self->proc.commitChains(); self->setPage(3); fxp.bus = 10; fxp.vp.setViewPosition(0, 0); fxp.rebuild(); shot("fx_vapor"); setP("s_nz", 1); setP("s_nt", 23); self->setPage(0); self->stage->syncVars(); self->repaint(); shot("sound_noise"); setP("s_nz", 0); }
            self->stage->wave->click({ {}, {}, {}, Ed::WavePage::bSine, false }); self->stage->wave->frame = 31; self->stage->wave->click({ {}, {}, {}, Ed::WavePage::bFill, false }); self->setPage(6); shot("wave_user"); self->setPage(4); shot("mixer2");
            self->proc.loadBuiltinSample(0, "Dance Piano"); self->proc.loadBuiltinSample(1, "Aah Stab"); setP("a_eng", 1); setP("a_sloop", 1); setP("a_sls", .3f); setP("a_sle", .6f); setP("b_eng", 2); self->setPage(0); self->rebindAll(); self->stage->syncVars(); self->repaint(); shot("sound_sampler"); self->proc.clearSample(0); self->proc.clearSample(1); setP("a_eng", 0); setP("b_eng", 0); setP("a_sloop", 1); setP("a_sls", 0); setP("a_sle", 1); // sampler with built-in sounds
            self->proc.setSay(0, "I love you baby, tonight we dance"); setP("a_alg", 7); setP("a_eng", 3); self->setPage(0); self->rebindAll(); self->stage->syncVars(); self->repaint(); shot("sound_speech"); setP("a_eng", 0); self->stage->syncVars(); // Speech oscillator
            Theme::get().apply("c"); self->setPage(0); self->repaint(); shot("theme_synthwave"); Theme::get().apply("b");
            if (auto* app = juce::JUCEApplicationBase::getInstance()) app->systemRequestedQuit();
        });
    }
}
Ed::~WhiskerwaveEditor() { stopTimer(); for (int c = 0; c < 128; ++c) if (qDown[c] >= 0) proc.noteFromUi(qDown[c], 0, false); proc.patchChanged.removeChangeListener(this); tip.setLookAndFeel(nullptr); setLookAndFeel(nullptr); }
void Ed::paint(juce::Graphics& g) { g.fillAll(cBg); const float s = getHeight() / kH; catui::drawWoodCheeks(g, getLocalBounds(), (int) std::ceil(kCheek * s)); }
// ---- Zoom (same as the mockup): a bar on top with Back, the name and the previous and next part ----
struct ZoomBar : public juce::Component
{
    struct Btn : public juce::Button { explicit Btn(const juce::String& t) : juce::Button(t) {} void paintButton(juce::Graphics& g, bool over, bool down) override { const auto r = getLocalBounds().toFloat().reduced(1); paintBox(g, r, down ? cSelBg : cBtn, over ? cLilac : cLine, 6); g.setColour(cText); g.setFont(font(getHeight() * .55f, 600)); g.drawText(getName(), r, juce::Justification::centred); } };
    Ed& ed; Btn back { "Back" }, prev { "<" }, next { ">" }; juce::String name;
    static int height(const juce::Component& e) { return juce::jlimit(36, 64, juce::roundToInt(e.getHeight() * .05f)); }
    explicit ZoomBar(Ed& e) : ed(e) { for (auto* b : { &back, &prev, &next }) { addAndMakeVisible(b); b->setWantsKeyboardFocus(false); b->setMouseClickGrabsKeyboardFocus(false); } back.setTooltip("Show the whole synth again. The Esc key does the same."); prev.setTooltip("Previous panel."); next.setTooltip("Next panel.");
        back.onClick = [this] { ed.zoomOut(); }; prev.onClick = [this] { ed.zoomTo(ed.zoomI - 1); }; next.onClick = [this] { ed.zoomTo(ed.zoomI + 1); }; }
    void resized() override { const int h = getHeight() - 10, m = getWidth() / 2, w = h * 5 / 2; back.setBounds(m - h * 3 - h * 3 / 2 - w - 16, 5, w, h); prev.setBounds(m - h * 3 - h * 3 / 2 - 8, 5, h * 3 / 2, h); next.setBounds(m + h * 3 + 8, 5, h * 3 / 2, h); }
    void paint(juce::Graphics& g) override { g.fillAll(cPanel); g.setColour(cLine); g.fillRect(0, getHeight() - 1, getWidth(), 1); g.setColour(cText); g.setFont(font(getHeight() * .5f, 700)); g.drawText(name, getLocalBounds(), juce::Justification::centred); }
};
std::vector<std::pair<juce::String, juce::Rectangle<float>>> Ed::zoomList() const
{
    std::vector<std::pair<juce::String, juce::Rectangle<float>>> v; if (page == 0) { for (int i = 0; i < kNumZoom; ++i) v.push_back({ kZoom[i].name, { kZoom[i].x, kZoom[i].y, kZoom[i].w, kZoom[i].h } }); return v; }
    static const char* n[4] = { "Top left", "Top right", "Bottom left", "Bottom right" }; for (int i = 0; i < 4; ++i) v.push_back({ n[i], { kPageX + (float) (i % 2) * kPageW * .46f, kPageY + (float) (i / 2) * kPageH * .46f, kPageW * .54f, kPageH * .54f } }); return v;
}
void Ed::zoomTo(int i) { const auto l = zoomList(); const int n = (int) l.size(); zoomI = ((i % n) + n) % n; zoomR = l[(size_t) zoomI].second; if (zoomBar == nullptr) { zoomBar = std::make_unique<ZoomBar>(*this); addAndMakeVisible(*zoomBar); } auto* b = static_cast<ZoomBar*>(zoomBar.get()); b->name = l[(size_t) zoomI].first; b->setVisible(true); b->toFront(false); resized(); b->repaint(); repaint(); }
void Ed::zoomOut() { if (zoomR.isEmpty()) return; zoomR = {}; if (zoomBar != nullptr) zoomBar->setVisible(false); resized(); repaint(); }
void Ed::zoomAt(juce::Point<float> p) { const auto l = zoomList(); for (int i = 0; i < (int) l.size(); ++i) if (l[(size_t) i].second.contains(p)) { zoomTo(i); return; } }
void Ed::resized() { if (stage == nullptr) return; proc.editorW = getWidth(); proc.editorH = getHeight(); const float s = getHeight() / kH;
    if (! zoomR.isEmpty() && zoomBar != nullptr)
    {
        const float bar = (float) ZoomBar::height(*this), k = std::min((getWidth() - 12) / zoomR.getWidth(), (getHeight() - bar - 12) / zoomR.getHeight());
        zoomBar->setBounds(0, 0, getWidth(), (int) bar); stage->setTransform(juce::AffineTransform::translation(-zoomR.getCentreX(), -zoomR.getCentreY()).scaled(k).translated(getWidth() * .5f, bar + (getHeight() - bar) * .5f)); return;
    }
    stage->setTransform(juce::AffineTransform::scale(s).translated(kCheek * s, 0)); }
void Ed::timerCallback() { if (!isShowing()) return; if (auto* pr = getPeer()) if (pr->isMinimised()) return; // nothing is drawn while the window is hidden
    { int vs = (envMode() + envSel * 8) * 8 + fSel; for (int g2 = 1; g2 <= 3; ++g2) { const std::string k(1, "abcdef"[oscOf(g2)]); vs = vs * 16 + (int) proc.paramValue(pidx(k + ".eng")) * 2 + ((int) proc.paramValue(pidx(k + ".alg")) == 7 ? 1 : 0); } /* engine and Speech change the oscillator panel */ if (vs != varSig) { varSig = vs; stage->syncVars(); } }
    { int os = 0; for (int o = 0; o < 6; ++o) os = os * 2 + (proc.paramValue(pidx(std::string(1, "abcdef"[o]) + ".on")) >= .5f ? 1 : 0); /* an oscillator switched on or off: redraw its panel (dimmed or not) at once */ if (os != onSig) { onSig = os; for (auto* w : stage->widgets) w->repaint(); stage->repaint(); } }
    if (! zoomR.isEmpty() && (stage->pbrowser->isVisible() || stage->over->isVisible())) zoomOut(); /* browsers and dialogs need the whole window */
    cutAuto(true);
    if ((++histTick % 30) == 0 && !juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown()) proc.histCommit(); // one undo step per finished change
    for (auto* w : stage->widgets) if (w->isVisible()) w->tick(); if (page == 3) stage->fx->tick(); if (page == 6) stage->wave->tick(); static int n = 0; if ((++n % 3) == 0) stage->repaint(0, 0, (int) kW, 60); if ((n % 6) == 0 && (page == 4 || page == 1 || page == 2)) stage->repaint(); }
void Ed::changeListenerCallback(juce::ChangeBroadcaster*) { cutAuto(false); rebindAll(); stage->syncVars(); if (page == 3) stage->fx->rebuild(); stage->repaint(); }
void Ed::showSampleEditor(int o) { stage->over->smpO = o; stage->over->open(3); }
void Ed::sampleOp(int o, const juce::String& op)
{
    if (o < 0 || o > 5 || !proc.smp[o]) return; auto L = juce::StringArray::fromTokens(proc.smpEdit[o], ",", ""); L.removeEmptyStrings();
    if (op == "undo") { if (L.isEmpty()) return; L.remove(L.size() - 1); } else if (op == "revert") L.clear(); else L.add(op);
    proc.setSampleEdits(o, L.joinIntoString(",")); proc.histCommit(); stage->repaint(); if (stage->over->isVisible()) stage->over->repaint();
}
void Ed::sampleMenu(juce::Component* at, int o)
{
    juce::PopupMenu m; const bool has = proc.smp[o] != nullptr, ed2 = proc.smpEdit[o].isNotEmpty();
    m.addItem(1, "Edit sample...", has); m.addSeparator(); for (int i = 0; i < whisker::kSmpEditCount; ++i) m.addItem(10 + i, whisker::kSmpEditNames[i], has);
    m.addSeparator(); m.addItem(30, "Undo last edit", ed2); m.addItem(31, "Revert to the original", ed2);
    juce::Component::SafePointer<Ed> self(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(at), [self, o](int r) { if (self == nullptr || r <= 0) return;
        if (r == 1) self->showSampleEditor(o); else if (r >= 10 && r < 10 + whisker::kSmpEditCount) self->sampleOp(o, whisker::kSmpEditCodes[r - 10]); else if (r == 30) self->sampleOp(o, "undo"); else if (r == 31) self->sampleOp(o, "revert"); });
}
void Ed::cutAuto(bool apply)
{   // The HP and LP cut switch on at 6 dB when moved off their end (20 Hz, 20 kHz) and off again back at the end, as in the mockup. A loaded preset is left as it is.
    for (int i = 0; i < 6; ++i)
    {
        const juce::String f = "f" + juce::String(i / 2 + 1), k = f + (i % 2 ? ".lpf" : ".hpf"), sk = f + (i % 2 ? "_lps" : "_hps"); const float v = proc.paramValue(pidx(k.toStdString()));
        if (v == cutLast[i]) continue; const bool first = cutLast[i] < 0; cutLast[i] = v; if (!apply || first) continue;
        const bool atEnd = i % 2 ? v >= 19500.f : v <= 20.5f; auto* p = proc.apvts.getParameter(sk); if (p == nullptr) continue; const float sl = p->convertFrom0to1(p->getValue());
        if (!atEnd && sl < .5f) p->setValueNotifyingHost(p->convertTo0to1(1.f)); else if (atEnd && sl >= .5f) p->setValueNotifyingHost(p->convertTo0to1(0.f));
    }
}
void Ed::setPage(int p) { zoomOut(); page = p; stage->showPage(); }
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
    static const char* bn[kNChain] = {"OSC A", "OSC B", "OSC C", "Sub", "OSC D", "OSC E", "OSC F", "Noise", "FX 1", "FX 2", "Main"}; for (int c = 0; c < kNChain; ++c) if (!proc.chains[c].empty()) { juce::PopupMenu bm; walk(proc.chains[c], bm); fxm.addSubMenu(bn[c], bm); }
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
const std::vector<float>& Ed::filterRespFull(int fi, int w)
{   // the whole filter as it sounds: type, cutoff, resonance, shape and the extra high-pass and low-pass (same as filterRespFull in the mockup)
    const juce::String k = "f" + juce::String(fi) + "."; auto pv = [&](const char* s) { const int i = pidx((k + s).toStdString()); return i >= 0 ? (double) proc.paramValue(i) : 0.0; };
    const int ty = (int) pv("type"), hps = (int) pv("hps"), lps = (int) pv("lps");
    const juce::String key = "full|" + juce::String(ty) + "|" + juce::String(pv("cut"), 1) + "|" + juce::String(pv("res"), 3) + "|" + juce::String(pv("sh"), 2) + "|" + juce::String(pv("hpf"), 1) + "|" + juce::String(hps) + "|" + juce::String(pv("lpf"), 1) + "|" + juce::String(lps) + "|" + juce::String(w);
    auto it = respCache.find(key); if (it != respCache.end()) return it->second; if (respCache.size() > 200) respCache.clear();
    const double sr = 44100; const int N = 16384; VFilt f; f.set(ty, pv("cut"), pv("res"), 0, 1, sr, pv("sh"), 0); f.cuts(pv("hpf"), hps, pv("lpf"), lps, sr); std::vector<double> x((size_t) N), im((size_t) N, 0.0); double o[2];
    for (int i = 0; i < N; ++i) { f.proc(i == 0 ? .01 : 0, 0, o); x[(size_t) i] = o[0] * 100; } fftInPlace(x, im, false);
    std::vector<float> out((size_t) w); for (int i = 0; i < w; ++i) { const double fr = 20 * std::pow(1000.0, i / (w - 1.0)), b = fr / sr * N; const int b0 = juce::jlimit(0, N / 2 - 1, (int) std::floor(b)); const double t = b - b0;
        out[(size_t) i] = (float) (20 * std::log10(std::hypot(x[(size_t) b0], im[(size_t) b0]) * (1 - t) + std::hypot(x[(size_t) b0 + 1], im[(size_t) b0 + 1]) * t + 1e-6)); }
    return respCache[key] = std::move(out);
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
    if (grp == 5 && k.length() > 3 && k[0] == 'f' && k[1] == '1' && k[2] == '.') return "f" + juce::String(juce::jmin(3, fSel)) + k.substring(2); // FILTER module: the filter picked with 1, 2, 3
    return k;
}
void Ed::showPresetBrowser() { stage->pbrowser->open(); }
// the 6 point wave envelope editor (Travel Env Once / Env Loop), opened by the Env button; same as waveEnvPop in the mockup
struct WaveEnvEd : juce::Component, juce::Timer
{
    juce::AudioProcessorValueTreeState& st; juce::String k; int dn = -1; static constexpr int W = 264, H = 124;
    WaveEnvEd(juce::AudioProcessorValueTreeState& s, juce::String key) : st(s), k(key) { setSize(W + 16, H + 62); startTimerHz(20); }
    juce::RangedAudioParameter* par(int n) const { return st.getParameter(k + "_we" + juce::String(n + 1)); }
    double v(int n) const { if (auto* p = par(n)) return p->convertFrom0to1(p->getValue()); return 0; }
    float X(int i) const { return 8 + 14 + i * (W - 28) / 5.f; } float Y(double y) const { return 30 + H - 12 - (float) y * (H - 24); }
    juce::Rectangle<int> rampR() const { return { getWidth() - 62, 4, 54, 20 }; }
    void paint(juce::Graphics& g) override
    {
        g.setColour(cText); g.setFont(juce::FontOptions(12.f, juce::Font::bold)); g.drawText("Wave envelope, OSC " + k.toUpperCase(), 8, 4, 200, 20, juce::Justification::centredLeft);
        g.setColour(cBtn); g.fillRoundedRectangle(rampR().toFloat(), 4); g.setColour(cText); g.setFont(11.f); g.drawText("Ramp", rampR(), juce::Justification::centred);
        g.setColour(cDisp); g.fillRoundedRectangle(8, 30, (float) W, (float) H, 6); g.setColour(juce::Colours::white.withAlpha(.09f));
        for (int i = 0; i <= 4; ++i) g.fillRect(16.f, Y(i / 4.0), W - 16.f, 1.f);
        juce::Path pth; for (int i = 0; i < 6; ++i) { if (i) pth.lineTo(X(i), Y(v(i))); else pth.startNewSubPath(X(i), Y(v(i))); }
        g.setColour(cAcc); g.strokePath(pth, juce::PathStrokeType(2.f));
        juce::Path back; back.startNewSubPath(X(5), Y(v(5))); back.lineTo(8 + W - 4.f, Y((v(5) + v(0)) / 2)); juce::Path dsh; const float dl[] = { 4, 4 }; juce::PathStrokeType(1.5f).createDashedStroke(dsh, back, dl, 2); g.setColour(cAcc.withAlpha(.5f)); g.fillPath(dsh);
        for (int i = 0; i < 6; ++i) { g.setColour(cAcc); g.fillEllipse(X(i) - 5, Y(v(i)) - 5, 10, 10); g.setColour(juce::Colours::black); g.setFont(9.f); g.drawText(juce::String(i + 1), (int) X(i) - 5, (int) Y(v(i)) - 5, 10, 10, juce::Justification::centred); }
        g.setColour(cText.withAlpha(.75f)); g.setFont(10.f); g.drawText("Dashed line: the way back from 6 to 1 in Env Loop.", 8, 30 + H + 4, W, 16, juce::Justification::centredLeft);
    }
    void set(const juce::MouseEvent& e) { if (dn < 0) return; if (auto* p = par(dn)) p->setValueNotifyingHost(p->convertTo0to1((float) juce::jlimit(0.0, 1.0, (30 + H - 12 - e.position.y) / (double) (H - 24)))); repaint(); }
    void mouseDown(const juce::MouseEvent& e) override
    {
        if (rampR().contains(e.getPosition())) { for (int n = 0; n < 6; ++n) if (auto* p = par(n)) p->setValueNotifyingHost(p->convertTo0to1(n / 5.f)); repaint(); return; }
        int best = 0; float bd = 1e9f; for (int i = 0; i < 6; ++i) { const float d = std::abs(X(i) - e.position.x); if (d < bd) { bd = d; best = i; } }
        dn = best; if (auto* p = par(dn)) p->beginChangeGesture(); set(e);
    }
    void mouseDrag(const juce::MouseEvent& e) override { set(e); }
    void mouseUp(const juce::MouseEvent&) override { if (dn >= 0) if (auto* p = par(dn)) p->endChangeGesture(); dn = -1; }
    void timerCallback() override { repaint(); }
};
void Ed::action(int id, int grp)
{
    const int o = oscOf(grp);
    auto stepParam = [&](const juce::String& pid, int delta, int n) { if (auto* p = proc.apvts.getParameter(pid)) { const float v = p->convertFrom0to1(p->getValue()); p->setValueNotifyingHost(p->convertTo0to1((float) juce::jlimit(0, n, (int) std::lround(v) + delta))); } };
    switch (id)
    {
        case 42: { auto* w = new juce::AlertWindow("Speech words, OSC " + juce::String::charToString((juce::juce_wchar) "ABCDEF"[o]), "Plain English works. For an exact sound type ARPAbet in brackets, like [HH AX L OW]. Commas and full stops make short pauses.", juce::MessageBoxIconType::NoIcon);
            w->addTextEditor("t", proc.sayText[o], "Words"); w->addButton("OK", 1, juce::KeyPress(juce::KeyPress::returnKey)); w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
            juce::Component::SafePointer<WhiskerwaveEditor> self(this);
            w->enterModalState(true, juce::ModalCallbackFunction::create([self, w, o](int r) { if (r == 1 && self != nullptr) { self->proc.setSay(o, w->getTextEditorContents("t")); self->proc.histCommit("Speech words"); self->stage->repaint(); } }), true); return; } // Speech: type the words
        case 43: case 44: case 45: case 46: { // filter quick setups (R tab): Serial 4, Serial 6, Parallel 4, Split (mockup: same buttons)
            auto setP = [this](const char* k, float v) { if (auto* p = proc.apvts.getParameter(juce::String(k).replace(".", "_"))) { p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1(v)); p->endChangeGesture(); } };
            static const char* RT[8] = {"a.rt", "b.rt", "c.rt", "d.rt", "e.rt", "f.rt", "s.srt", "s.rt"};
            if (id == 46) { setP("frt", 1); for (int q = 0; q < 8; ++q) setP(RT[q], (q == 0 || q == 6) ? 1.f : 2.f); }
            else { setP("frt", id == 45 ? 1.f : 0.f); setP("f1.type", id == 44 ? 3.f : 2.f); setP("f2.type", 2.f); for (auto* k : RT) setP(k, 3.f); }
            break; }
        case 41: { const juce::String k = juce::String::charToString((juce::juce_wchar) "abcdef"[o]); auto* src = stage->getComponentAt(getMouseXYRelative()); juce::Rectangle<int> r(getMouseXYRelative().x - 8, getMouseXYRelative().y - 8, 16, 16); juce::ignoreUnused(src);
            juce::CallOutBox::launchAsynchronously(std::make_unique<WaveEnvEd>(proc.apvts, k), localAreaToGlobal(r), nullptr); return; } // wave envelope editor of this oscillator
        case 40: fLink = !fLink; stage->repaint(); return; // FILTER module ALL: one knob moves the same knob on the three filters
        case 1: proc.setCurrentProgram((proc.getCurrentProgram() + proc.getNumPrograms() - 1) % proc.getNumPrograms()); break;
        case 2: proc.setCurrentProgram((proc.getCurrentProgram() + 1) % proc.getNumPrograms()); break;
        case 3:
        {
            auto* aw = new juce::AlertWindow("Save preset", "Name, type, genre, tags and notes. You can change all of them later in the preset browser.", juce::MessageBoxIconType::NoIcon, this);
            const auto ex = proc.allPresets(); juce::String cty = "Lead", cge = "My preset", cno; juce::StringArray ctg; for (auto& r : ex) if (r.name == proc.patchName) { cty = r.type; cge = r.genre; ctg = r.tags; cno = r.note; if (r.user) break; }
            juce::StringArray tys { "Lead", "Pluck", "Bass", "Keys", "Pad", "Arp", "FX" }; juce::StringArray gens; for (auto& r : ex) if (r.genre.isNotEmpty() && ! gens.contains(r.genre, true)) gens.add(r.genre); gens.sortNatural();
            aw->addTextEditor("n", proc.patchName, "Name"); aw->addComboBox("t", tys, "Type"); if (auto* cb = aw->getComboBoxComponent("t")) cb->setText(tys.contains(cty) ? cty : "Lead", juce::dontSendNotification);
            aw->addTextEditor("g", cge, "Genre (type a new one, or one of: " + gens.joinIntoString(", ").substring(0, 160) + (gens.joinIntoString(", ").length() > 160 ? "..." : "") + ")");
            aw->addTextEditor("tg", ctg.joinIntoString(", "), "Tags, separated by commas (upper or lower case does not matter)"); aw->addTextEditor("no", cno, "Notes");
            aw->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey)); aw->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
            juce::Component::SafePointer<Ed> self(this); aw->enterModalState(true, juce::ModalCallbackFunction::create([self, aw](int r) { if (r != 1 || self == nullptr) return; auto& P = self->proc; const auto nm = aw->getTextEditorContents("n").trim(); if (nm.isEmpty()) return;
                if (! P.saveUserPreset(nm)) return; const auto all = P.allPresets();
                auto canon = [&all](const juce::String& v, bool tag) { for (auto& r : all) { if (tag) { for (auto& t : r.tags) if (t.equalsIgnoreCase(v)) return t; } else if (r.genre.equalsIgnoreCase(v)) return r.genre; } return v.substring(0, 1).toUpperCase() + v.substring(1); };
                if (auto* cb = aw->getComboBoxComponent("t")) P.setMetaProp(nm, "type", cb->getText()); const auto g = aw->getTextEditorContents("g").trim(); if (g.isNotEmpty()) P.setMetaProp(nm, "genre", canon(g, false));
                juce::StringArray tg; for (auto t : juce::StringArray::fromTokens(aw->getTextEditorContents("tg"), ",", "")) { t = t.trim(); if (t.isNotEmpty()) { t = canon(t, true); if (! tg.contains(t, true)) tg.add(t); } }
                juce::Array<juce::var> a; for (auto& t : tg) a.add(t); P.setMetaProp(nm, "tags", a); P.setMetaProp(nm, "note", aw->getTextEditorContents("no")); }), true); break;
        }
        case 4:
            juce::AlertWindow::showAsync(juce::MessageBoxOptions().withIconType(juce::MessageBoxIconType::NoIcon).withTitle("WhiskerWave").withMessage(juce::String("Version ") + JucePlugin_VersionString + "\nWavetable synth by Studio 87.\n\nFree and open source (AGPL-3.0-or-later).\nCollects nothing: no telemetry, no accounts, no network use.\n\nIf you like it, you can leave a tip on Ko-fi.\n\n" + studio87link::aboutLine()).withButton("Open Ko-fi").withButton(studio87link::buttonText()).withButton(studio87link::githubButtonText()).withButton("Close").withAssociatedComponent(this),
                                         [](int r) { if (r == 1) juce::URL("https://ko-fi.com/studio87").launchInDefaultBrowser(); else if (r == 2) studio87link::openUpdater("Whiskerwave-vst"); else if (r == 3) studio87link::openGitHub("Whiskerwave-vst"); });
            break;
        case 5: proc.panicFromUi(); break;
        case 6: if ((int) proc.paramValue(idx().osc[o].eng) == 3) { stepParam(juce::String("abcdef").substring(o, o + 1) + "_alg", -1, kAlgCount - 1); break; } proc.clearUserTable(o); stepParam(juce::String("abcdef").substring(o, o + 1) + "_tab", -1, kNumTables - 1); break;
        case 7: if ((int) proc.paramValue(idx().osc[o].eng) == 3) { stepParam(juce::String("abcdef").substring(o, o + 1) + "_alg", 1, kAlgCount - 1); break; } proc.clearUserTable(o); stepParam(juce::String("abcdef").substring(o, o + 1) + "_tab", 1, kNumTables - 1); break;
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
    if (var & 0x10000) return (var & (fSel == 4 ? 2 : 1)) != 0; // filter panel: filters 1 to 3, or the R tab (saturation, balance, quick setups)
    if (var & 0x100000) { if (grp < 1 || grp > 3) return true; const int eng = (int) proc.paramValue(pidx(std::string(1, "abcdef"[oscOf(grp)]) + ".eng")); return (var & (eng == 0 ? 1 : eng == 3 ? ((int) proc.paramValue(idx().osc[oscOf(grp)].alg) == 7 ? 8 : 4) : eng == 2 ? 16 : eng == 4 ? 32 : eng == 7 ? 128 : eng == 8 ? 256 : eng == 9 ? 512 : eng == 10 ? 1024 : eng >= 5 ? 64 : 2)) != 0; }
    if (var & 0x1000) return (var & (1 << envMode())) != 0;
    return true;
}
void Ed::defaultSize()
{
    float s = 1.f; if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) if (d->userBounds.getHeight() < 1000) s = juce::jmax(.6f, (float) (d->userBounds.getHeight() - 90) / kH);
    setSize((int) ((kW + 2 * kCheek) * s), (int) (kH * s));
}
void Ed::mouseDoubleClick(const juce::MouseEvent&) { defaultSize(); } // only the wood sides belong to the editor itself
static int qwertyStep(int c) { static const char* m = "awsedftgyhujkolp;'"; if (c >= 'A' && c <= 'Z') c += 32; if (const char* p = std::strchr(m, c)) return c != 0 ? (int) (p - m) : -1; return -1; }
bool Ed::keyStateChanged(bool)
{   // releases: any held note key that is no longer down stops its note
    bool any = false; for (int c = 0; c < 128; ++c) if (qDown[c] >= 0 && !juce::KeyPress::isKeyCurrentlyDown(c) && !juce::KeyPress::isKeyCurrentlyDown(c >= 'a' && c <= 'z' ? c - 32 : c)) { proc.noteFromUi(qDown[c], 0, false); qDown[c] = -1; any = true; }
    return any;
}
bool Ed::keyPressed(const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey && ! zoomR.isEmpty()) { zoomOut(); return true; }
    if (proc.qwertyOn() && !k.getModifiers().isCommandDown() && !k.getModifiers().isAltDown())
    {
        int c = k.getTextCharacter(); if (c == 0) c = k.getKeyCode(); if (c >= 'A' && c <= 'Z') c += 32;
        if (c == 'z') { qOct = juce::jmax(0, qOct - 1); return true; } if (c == 'x') { qOct = juce::jmin(8, qOct + 1); return true; }
        if (c == 'c') { qVel = juce::jmax(.1f, qVel - .15f); return true; } if (c == 'v') { qVel = juce::jmin(1.f, qVel + .15f); return true; }
        const int st = c > 0 && c < 128 ? qwertyStep(c) : -1;
        if (st >= 0) { if (qDown[c] < 0) { const int n = juce::jlimit(0, 127, qOct * 12 + 12 + st); qDown[c] = n; proc.noteFromUi(n, qVel, true); } return true; }
    }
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
    juce::PopupMenu qm; const int q = proc.quality.load(); qm.addItem(200, "Normal (light, same as the mockup)", true, q == 0); qm.addItem(201, "High (2x inside: cleaner warps on high notes, about twice the CPU, 12 samples latency)", true, q == 1); qm.addItem(202, "High only when the DAW renders (light while you play)", true, q == 2);
    juce::PopupMenu tz; { const char* tn[3] = { "Small", "Large", "Extra large" }; for (int i = 0; i < 3; ++i) tz.addItem(300 + i, tn[i], true, TextSize::get().cur == i); }
    m.addSubMenu("Text size", tz); m.addSubMenu("Colour theme", th); m.addSubMenu("Sound quality", qm); m.addItem(1, "Info bubbles when you hover a control", true, proc.tipsOn()); m.addItem(2, "Window: back to the default size"); m.addItem(3, "Open my presets folder"); m.addItem(4, "Clear the undo history"); m.addItem(5, "Computer keys play notes (A to L, Z and X change octave)", true, proc.qwertyOn());
    juce::Component::SafePointer<Ed> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(at), [self](int r) { if (self == nullptr || r <= 0) return; auto& e = *self;
        if (r >= 300) { TextSize::get().set(r - 300); e.proc.setSetting("text", r - 300); e.respCache.clear(); if (e.page == 3) e.stage->fx->rebuild(); e.stage->repaint(); e.repaint(); } else if (r >= 200) e.proc.setQuality(r - 200); else if (r >= 100) e.setTheme(Theme::get().ids[r - 100]); else if (r == 1) { e.proc.setSetting("tips", !e.proc.tipsOn()); e.tip.setMillisecondsBeforeTipAppears(e.proc.tipsOn() ? 500 : 100000000); e.tip.hideTip(); }
        else if (r == 2) e.defaultSize(); else if (r == 3) { e.proc.userPresetDir().createDirectory(); e.proc.userPresetDir().revealToUser(); } else if (r == 4) { e.proc.hist.clear(); e.proc.histPos = -1; e.proc.histCommit("Start"); } else if (r == 5) e.proc.setSetting("qwerty", !e.proc.qwertyOn()); });
}
void Ed::shapesMenu(juce::Component* at, const juce::String& key)
{
    juce::PopupMenu m; auto list = std::make_shared<std::vector<juce::var>>();
    if (auto* o = Theme::get().shapes.getDynamicObject()) for (auto& cat : o->getProperties()) { juce::PopupMenu sub; if (auto* so = cat.value.getDynamicObject()) for (auto& sh : so->getProperties()) { list->push_back(sh.value); sub.addItem((int) list->size(), sh.name.toString()); } m.addSubMenu(cat.name.toString(), sub); }
    juce::Component::SafePointer<Ed> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(at), [self, list, key](int r) { if (self == nullptr || r <= 0 || r > (int) list->size()) return; ShapeEdit se(*self); se.key = key; se.loadPreset((*list)[(size_t) r - 1]); self->stage->repaint(); self->stage->over->repaint(); });
}

void Ed::Widget::smpMenu()
{
    const int o = ed.oscOf(c->grp); juce::PopupMenu m; const auto names = ed.proc.builtinSampleNames(); const juce::String cur = ed.proc.smpPath[o];
    m.addItem(1, "No sample", true, ed.proc.smp[o] == nullptr); for (int i = 0; i < names.size(); ++i) m.addItem(10 + i, names[i], true, cur == "builtin:" + names[i]);
    m.addSeparator(); m.addItem(2, "Load file (audio, .sf2, .sf3, .sfz)..."); m.addItem(3, "Load key map (several files)..."); if (ed.proc.smp[o]) { m.addItem(5, "Turn into a wavetable"); m.addItem(4, "Clear"); }
    juce::Component::SafePointer<Widget> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [self, o, names](int r) {
        if (self == nullptr || r <= 0) return; auto& P = self->ed.proc; const juce::String k = juce::String("abcdef").substring(o, o + 1);
        auto engOn = [&P, k, o] { const int e2 = (int) P.paramValue(idx().osc[o].eng); if (e2 != 1 && e2 != 2) if (auto* p = P.apvts.getParameter(k + "_eng")) p->setValueNotifyingHost(p->convertTo0to1(1.f)); };
        if (r == 1 || r == 4) { P.clearSample(o); return; }
        if (r >= 10) { if (P.loadBuiltinSample(o, names[r - 10])) engOn(); return; }
        if (r == 5) { self->ed.stage->wave->smpWtFor(o); return; }
        auto fc = std::make_shared<juce::FileChooser>(r == 3 ? "Load several samples (a key map)" : "Load a sample, a SoundFont or an SFZ", juce::File(), "*.wav;*.wave;*.aiff;*.aif;*.aifc;*.flac;*.ogg;*.oga;*.mp3;*.sf2;*.sf3;*.sfz");
        fc->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | (r == 3 ? juce::FileBrowserComponent::canSelectMultipleItems : 0), [fc, self, o, engOn](const juce::FileChooser& ch) {
            if (self == nullptr || ch.getResults().isEmpty()) return; self->ed.loadIntoOsc(o, ch.getResults(), false); });
    });
}

// ---- loading files into an oscillator: SoundFont and SFZ load as instruments; audio files load as a sample, or (dropped) get the choice
void Ed::engOn(int o, int eng) { const int e2 = (int) proc.paramValue(idx().osc[o].eng); if (eng == 1 && (e2 == 1 || e2 == 2)) return; if (auto* p = proc.apvts.getParameter(juce::String("abcdef").substring(o, o + 1) + "_eng")) p->setValueNotifyingHost(p->convertTo0to1((float) eng)); }
void Ed::soundFontMenu(int o, const juce::File& f)
{
    juce::Array<int> ix; const auto names = proc.soundFontPresets(f, ix); if (names.isEmpty()) return;
    if (names.size() == 1) { if (proc.loadSoundFont(o, f, ix[0])) engOn(o, 1); return; }
    juce::PopupMenu m; m.addSectionHeader(f.getFileName() + ": pick an instrument (bank:program)");
    if (names.size() <= 48) { for (int i = 0; i < names.size(); ++i) m.addItem(i + 1, names[i]); }
    else // one submenu per bank, in pages of 32
        for (int i = 0; i < names.size();)
        {
            const auto b = names[i].substring(0, 3); int page = 1;
            while (i < names.size() && names[i].substring(0, 3) == b) { juce::PopupMenu sub; int c = 0; while (i < names.size() && names[i].substring(0, 3) == b && c < 32) { sub.addItem(i + 1, names[i]); ++i; ++c; } m.addSubMenu("Bank " + b + (page > 1 || (i < names.size() && names[i].substring(0, 3) == b) ? " (" + juce::String(page) + ")" : juce::String()), sub); ++page; }
        }
    juce::Component::SafePointer<Ed> self(this); const juce::File file(f);
    m.showMenuAsync(juce::PopupMenu::Options().withMousePosition(), [self, o, ix, file](int r) { if (self == nullptr || r <= 0) return; if (self->proc.loadSoundFont(o, file, ix[r - 1])) self->engOn(o, 1); });
}
void Ed::loadIntoOsc(int o, const juce::Array<juce::File>& fs, bool choice)
{
    for (auto& f : fs) if (f.hasFileExtension("sf2;sf3")) { soundFontMenu(o, f); return; }
    for (auto& f : fs) if (f.hasFileExtension("sfz")) { if (proc.loadSfz(o, f)) engOn(o, 1); return; }
    juce::Array<juce::File> au; for (auto& f : fs) if (f.existsAsFile()) au.add(f); if (au.isEmpty()) return;
    if (!choice) { if (proc.loadSampleFiles(o, au)) engOn(o, 1); return; }
    const bool one = au.size() == 1; juce::PopupMenu m; m.addSectionHeader((one ? au[0].getFileName() : juce::String(au.size()) + " files") + " on oscillator " + juce::String("ABCDEF").substring(o, o + 1));
    m.addItem(1, one ? "Sample: play it across the keys" : "Sample: key map of the " + juce::String(au.size()) + " files"); m.addItem(2, "Granular");
    if (one) { m.addSectionHeader("Wavetable"); m.addItem(10, "Auto (short = 1 frame)"); m.addItem(11, "Whole file = 1 frame"); m.addItem(12, "One cycle = 1 frame"); m.addItem(13, "32 cycles found by pitch"); m.addItem(14, "Cut every 2048 samples"); }
    juce::Component::SafePointer<Ed> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withMousePosition(), [self, o, au](int r) { if (self == nullptr || r <= 0) return; auto& e = *self;
        if (r == 1 || r == 2) { if (e.proc.loadSampleFiles(o, au)) e.engOn(o, r == 1 ? 1 : 2); return; }
        static const int modes[5] = { 0, 1, 2, -1, 2048 }; e.stage->wave->fileToWt(o, au[0], modes[r - 10]); });
}
