// ================================================================= ARP piano roll (same as rollPanel() in the mockup, ui_roll.js)
// 24 ticks per beat, 4/4, 1 to 8 bars. Edit like a DAW piano roll: select, box select, move, resize both edges, copy, paste, duplicate, undo, zoom,
// quantize, legato, transpose, key and scale (lit rows, fold, snap to scale). Own tempo, or Sync: the DAW tempo and the DAW transport.
// The whole roll is kept in the processor (rollState) so it is saved with the session and survives closing the window.
struct Ed::RollPanel : public juce::Component, public juce::TooltipClient, private juce::Timer
{
    struct EN { int t = 0, d = 6, n = 60, v = 100; bool s = false; };
    using Lane = std::vector<std::pair<int, float>>; // automation points: tick, value 0..1
    struct Snap { int bars = 2; std::vector<EN> n; Lane l[5]; };
    struct SlotD { std::vector<EN> n; int bars = 2; juce::String name; Lane l[5]; };
    struct Clip { int span = 0; std::vector<EN> n; };
    Ed& ed; WhiskerwaveProcessor& proc; std::vector<EN> notes; int bars = 2, snap = 6, top = 84, rowPx = 11, rows = 20, style = 0, seed = 1, tool = 0, lastLen = 6, cursor = 0, hover = -1, root = 0, stype = 1, seenGen = -1;
    SlotD slots[8]; Lane lanes[5]; int cur = 0, lane = 0; bool chain = false, midiOut = false; // lane: 0 velocity, 1 mod wheel, 2 pitch bend, 3 aftertouch, 4 lane A, 5 lane B
    static inline const char* LN[5] = { "wheel", "bend", "at", "ra", "rb" }; static inline const char* LNAME[6] = { "Velocity", "Mod wheel", "Pitch bend", "Aftertouch", "Lane A", "Lane B" };
    bool scaleOn = false, fold = false, follow = true, keepPlay = true; double vx = 0, vspan = 0; std::vector<Snap> undoS, redoS; Clip clip; std::vector<int> vis;
    juce::String name, status; juce::var lib; juce::TextEditor seedE, bpmE; std::unique_ptr<juce::FileChooser> fc; bool wasOn = false;
    struct Hit { juce::Rectangle<float> r; std::function<void()> fn; juce::String label; }; std::vector<Hit> hits;
    struct Base { int i, t, d, n; };
    struct Drag { int k = 0, i = -1; float x0 = 0, y0 = 0; int t0 = 0, d0 = 0, n0 = 0; double vx0 = 0; bool moved = false, add = false; std::vector<Base> base; std::vector<int> vbase; juce::Rectangle<float> box; } dr; // k: 1 move 2 size 3 velocity 4 left edge 5 box 6 ruler 7 erase
    static constexpr int KW = 44, RH = 16, VH = 40;
    static inline const int snapV[6] = { 24, 12, 6, 3, 4, 8 }; static inline const char* snapN[6] = { "1/4", "1/8", "1/16", "1/32", "1/16 triplet", "1/8 triplet" };
    static inline const char* NN[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    struct Scale { const char* name; int n; int s[12]; };
    static inline const Scale SC[18] = { { "Major", 7, { 0, 2, 4, 5, 7, 9, 11 } }, { "Minor", 7, { 0, 2, 3, 5, 7, 8, 10 } }, { "Dorian", 7, { 0, 2, 3, 5, 7, 9, 10 } }, { "Phrygian", 7, { 0, 1, 3, 5, 7, 8, 10 } },
        { "Lydian", 7, { 0, 2, 4, 6, 7, 9, 11 } }, { "Mixolydian", 7, { 0, 2, 4, 5, 7, 9, 10 } }, { "Locrian", 7, { 0, 1, 3, 5, 6, 8, 10 } }, { "Harmonic Minor", 7, { 0, 2, 3, 5, 7, 8, 11 } },
        { "Melodic Minor", 7, { 0, 2, 3, 5, 7, 9, 11 } }, { "Phrygian Dominant", 7, { 0, 1, 4, 5, 7, 8, 10 } }, { "Hungarian Minor", 7, { 0, 2, 3, 6, 7, 8, 11 } }, { "Major Pentatonic", 5, { 0, 2, 4, 7, 9 } },
        { "Minor Pentatonic", 5, { 0, 3, 5, 7, 10 } }, { "Blues", 6, { 0, 3, 5, 6, 7, 10 } }, { "Whole Tone", 6, { 0, 2, 4, 6, 8, 10 } }, { "Hirajoshi", 5, { 0, 2, 3, 7, 8 } }, { "In Sen", 5, { 0, 1, 5, 7, 10 } },
        { "Chromatic", 12, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } } };

    explicit RollPanel(Ed& e) : ed(e), proc(e.proc)
    {
        setBounds(11, 477, (int) kW - 22, (int) (kPageY + kPageH) - 488); lib = juce::JSON::parse(juce::String::fromUTF8(WhiskerBinary::rolllib_json, (size_t) WhiskerBinary::rolllib_jsonSize)); setWantsKeyboardFocus(true);
        for (auto* t : { &seedE, &bpmE }) { t->setFont(font(12)); t->setColour(juce::TextEditor::backgroundColourId, cDisp); t->setColour(juce::TextEditor::textColourId, cText); t->setColour(juce::TextEditor::outlineColourId, cLine); t->setColour(juce::TextEditor::focusedOutlineColourId, cAcc); t->setIndents(6, 0); addAndMakeVisible(*t); }
        seedE.setInputRestrictions(8, "0123456789"); seedE.setText("1", false); seedE.onReturnKey = [this] { generate(juce::jlimit(1, 16777215, seedE.getText().getIntValue())); };
        bpmE.setInputRestrictions(5, "0123456789."); bpmE.setJustification(juce::Justification::centred); bpmE.setTooltip("Tempo of the roll in BPM. Type a number, or scroll on it. Off when Sync is on.");
        bpmE.onReturnKey = [this] { setBpm(bpmE.getText().getDoubleValue()); grabKeyboardFocus(); }; bpmE.onFocusLost = [this] { setBpm(bpmE.getText().getDoubleValue()); };
        seedE.setBounds(0, 36, 72, 24); bpmE.setBounds(0, 8, 44, 24); load(); showBpm(); startTimerHz(30);
    }
    // ---- state, kept in the processor
    juce::var toVar() const
    {
        auto* o = new juce::DynamicObject(); juce::var v(o); juce::Array<juce::var> sl;
        for (int i = 0; i < 8; ++i) { const SlotD& S = i == cur ? SlotD { notes, bars, name, { lanes[0], lanes[1], lanes[2], lanes[3], lanes[4] } } : slots[i]; auto* so = new juce::DynamicObject(); juce::Array<juce::var> a; for (auto& n : S.n) { a.add(n.t); a.add(n.d); a.add(n.n); a.add(n.v); }
            so->setProperty("notes", a); so->setProperty("bars", S.bars); so->setProperty("name", S.name); auto* lo = new juce::DynamicObject(); for (int l = 0; l < 5; ++l) if (! S.l[l].empty()) { juce::Array<juce::var> pa; for (auto& pt : S.l[l]) { pa.add(pt.first); pa.add((double) pt.second); } lo->setProperty(LN[l], pa); }
            so->setProperty("lanes", juce::var(lo)); sl.add(juce::var(so)); }
        o->setProperty("slots", sl); o->setProperty("cur", cur); o->setProperty("chain", chain); o->setProperty("midiOut", midiOut ? 1 : 0); o->setProperty("bars", bars); o->setProperty("bpm", (double) proc.rollBpm.load()); o->setProperty("sync", proc.rollSync.load()); o->setProperty("loop", proc.rollLoop.load()); o->setProperty("snap", snap);
        o->setProperty("root", root); o->setProperty("scale", stype); o->setProperty("scaleOn", scaleOn); o->setProperty("fold", fold); o->setProperty("follow", follow); o->setProperty("keepPlay", keepPlay); o->setProperty("name", name); o->setProperty("style", style); o->setProperty("seed", seed); o->setProperty("lastLen", lastLen); return v;
    }
    void load()
    {
        seenGen = proc.rollStateGen.load(); const auto v = proc.rollState; if (! v.isObject()) { fitAll(); return; }
        auto parse = [](const juce::var& o, SlotD& S) { S = SlotD(); if (auto* a = o["notes"].getArray()) for (int i = 0; i + 3 < a->size(); i += 4) S.n.push_back({ (int) a->getReference(i), (int) a->getReference(i + 1), (int) a->getReference(i + 2), (int) a->getReference(i + 3), false });
            S.bars = juce::jlimit(1, 8, o.hasProperty("bars") ? (int) o["bars"] : 2); S.name = o["name"].toString(); for (int l = 0; l < 5; ++l) if (auto* a = o["lanes"][LN[l]].getArray()) for (int i = 0; i + 1 < a->size(); i += 2) S.l[l].push_back({ (int) a->getReference(i), (float) (double) a->getReference(i + 1) }); };
        if (auto* sl = v["slots"].getArray()) for (int i = 0; i < 8; ++i) { if (i < sl->size()) parse((*sl)[i], slots[i]); else slots[i] = SlotD(); } else { parse(v, slots[0]); for (int i = 1; i < 8; ++i) slots[i] = SlotD(); }
        auto gi = [&](const char* k, int d) { return v.hasProperty(k) ? (int) v[k] : d; }; cur = juce::jlimit(0, 7, gi("cur", 0)); chain = (bool) v["chain"]; midiOut = gi("midiOut", 0) != 0; takeSlot(cur); snap = gi("snap", 6); root = juce::jlimit(0, 11, gi("root", 0)); stype = juce::jlimit(0, 17, gi("scale", 1));
        scaleOn = (bool) v["scaleOn"]; fold = (bool) v["fold"]; follow = v.hasProperty("follow") ? (bool) v["follow"] : true; keepPlay = v.hasProperty("keepPlay") ? (bool) v["keepPlay"] : true; style = juce::jlimit(0, 5, gi("style", 0)); seed = gi("seed", 1); lastLen = juce::jmax(1, gi("lastLen", 6)); seedE.setText(juce::String(seed), false); fitAll();
    }
    void putSlot() { slots[cur].n = notes; slots[cur].bars = bars; slots[cur].name = name; for (int l = 0; l < 5; ++l) slots[cur].l[l] = lanes[l]; }
    void takeSlot(int i) { cur = i; notes = slots[i].n; bars = slots[i].bars; name = slots[i].name; for (int l = 0; l < 5; ++l) lanes[l] = slots[i].l[l]; }
    bool slotFull(int i) const { if (i == cur) { if (! notes.empty()) return true; for (auto& l : lanes) if (! l.empty()) return true; return false; } if (! slots[i].n.empty()) return true; for (auto& l : slots[i].l) if (! l.empty()) return true; return false; }
    void gotoSlot(int i, bool send) { putSlot(); takeSlot(i); undoS.clear(); redoS.clear(); vspan = 0; clean(); fitV(); if (send) push(); else repaint(); }
    static float laneAt(const Lane& P, int t) { if (P.empty()) return -1; if (t <= P[0].first) return P[0].second; for (size_t i = 1; i < P.size(); ++i) if (t < P[i].first) return P[i - 1].second + (P[i].second - P[i - 1].second) * (float) (t - P[i - 1].first) / (float) juce::jmax(1, P[i].first - P[i - 1].first); return P.back().second; }
    void showBpm() { if (! bpmE.hasKeyboardFocus(true)) bpmE.setText(juce::String((int) std::lround(bpmNow())), false); }
    void push() { clean(); proc.setRollState(toVar(), true); showBpm(); repaint(); }
    void say(const juce::String& s) { status = s; repaint(); juce::Component::SafePointer<RollPanel> self(this); juce::Timer::callAfterDelay(3500, [self, s] { if (self != nullptr && self->status == s) { self->status = {}; self->repaint(); } }); }
    int len() const { return bars * 96; }
    double bpmNow() const { return proc.rollSync.load() ? (double) proc.paramValue(pidx("bpm")) : (double) proc.rollBpm.load(); }
    void setBpm(double b) { if (b > 0) proc.rollBpm.store((float) juce::jlimit(40.0, 300.0, std::round(b))); push(); }
    void timerCallback() override
    {
        if (proc.rollStateGen.load() != seenGen) { load(); repaint(); }
        if (proc.rollCur.load() != cur) gotoSlot(juce::jlimit(0, 7, proc.rollCur.load()), false); // a slot picked while playing started, or Chain moved on
        if (! isVisible()) return; showBpm(); bpmE.setEnabled(! proc.rollSync.load()); bpmE.setAlpha(proc.rollSync.load() ? .5f : 1.f);
        const bool on = proc.rollOn.load() || proc.rollHost.load(); if (on || wasOn) repaint(); wasOn = on;
    }
    // ---- scale
    bool inScale(int n) const { const int pc = ((n - root) % 12 + 12) % 12; const auto& s = SC[stype]; for (int i = 0; i < s.n; ++i) if (s.s[i] == pc) return true; return false; }
    // key detection and key change (same integer maths as rDetectKey and rMapNote in the mockup, ui_roll.js)
    static std::pair<int, int> detectKey(const std::vector<EN>& v)
    {
        if (v.empty()) return { -1, -1 }; long long dur[12] = {}, tot = 0; for (auto& n : v) { dur[((n.n % 12) + 12) % 12] += n.d; tot += n.d; }
        static const int KM[12] = { 635, 223, 348, 233, 438, 409, 252, 519, 239, 366, 229, 288 }, KN[12] = { 633, 268, 352, 538, 260, 353, 254, 475, 398, 269, 334, 317 };
        long long PM[12], PN[12], sm = 0, sn = 0; for (int i = 0; i < 12; ++i) { sm += KM[i]; sn += KN[i]; } for (int i = 0; i < 12; ++i) { PM[i] = 12 * KM[i] - sm; PN[i] = 12 * KN[i] - sn; }
        long long best = std::numeric_limits<long long>::min(); int br = 0, bt = 1;
        for (int t = 0; t < 17; ++t)
        {
            const bool maj = t == 0 || t == 4 || t == 5 || t == 11 || t == 14; const long long* P = maj ? PM : PN;
            for (int r = 0; r < 12; ++r)
            {
                long long sc = maj ? 0 : 600 * tot;
                for (int pc = 0; pc < 12; ++pc) { const int rel = (pc - r + 12) % 12; bool in = false; for (int k = 0; k < SC[t].n; ++k) if (SC[t].s[k] == rel) in = true; sc += (in ? 10000 : -15000) * dur[pc] + 3 * P[rel] * dur[pc]; }
                if (sc > best) { best = sc; br = r; bt = t; }
            }
        }
        return { br, bt };
    }
    static int mapNote(int n, int r0, int t0, int r1, int t1)
    {
        const auto& S = SC[t0]; const auto& T = SC[t1]; const int L = S.n, M = T.n; int sh = ((r1 - r0) % 12 + 12) % 12; if (sh > 6) sh -= 12;
        if (L == 12 || M == 12) return juce::jlimit(0, 127, n + sh);
        const int rel = n - r0, oct = (int) std::floor(rel / 12.0), pc = rel - oct * 12; int i = L - 1; while (i > 0 && S.s[i] > pc) --i; const int off = pc - S.s[i];
        int j = (2 * i * M + L) / (2 * L), o = oct; if (j >= M) { j -= M; ++o; } return juce::jlimit(0, 127, r0 + sh + o * 12 + T.s[j] + off);
    }
    // WW_KEYTEST: detection and key moves over the whole pattern library, compared in CI with the mockup (tests/key_ref.txt)
    static juce::String keyTest()
    {
        const auto lib = juce::JSON::parse(juce::String::fromUTF8(WhiskerBinary::rolllib_json, (size_t) WhiskerBinary::rolllib_jsonSize)); juce::String out; const auto gs = lib["groups"];
        for (int gi = 0; gi < gs.size(); ++gi) { const auto its = gs[gi]["items"]; for (int i = 0; i < its.size(); ++i)
        {
            std::vector<EN> v; if (auto* a = its[i][3].getArray()) for (int k = 0; k + 3 < a->size(); k += 4) v.push_back({ (int) a->getReference(k), (int) a->getReference(k + 1), (int) a->getReference(k + 2), (int) a->getReference(k + 3), false });
            const auto k = detectKey(v); if (k.first < 0) continue; int r = k.first, t = k.second; long long sum = 0; const int path[4][2] = { { 5, 0 }, { 2, 12 }, { 11, 7 }, { 0, 17 } };
            for (auto& p : path) { const int r1 = (r + p[0]) % 12, t1 = p[1]; for (auto& n : v) { n.n = mapNote(n.n, r, t, r1, t1); sum = sum * 31 % 1000000007 + n.n; } r = r1; t = t1; }
            out << gi << "." << i << " " << k.first << " " << k.second << " " << (int) sum << "\n";
        } }
        return out;
    }
    void setKey(int r, int t)
    {
        if (r == root && t == stype) return; const int r0 = root, t0 = stype;
        if (follow) edit([&] { for (auto& n : notes) n.n = mapNote(n.n, r0, t0, r, t); for (int i = 0; i < 8; ++i) if (i != cur) for (auto& n : slots[i].n) n.n = mapNote(n.n, r0, t0, r, t); root = r; stype = t; });
        else { root = r; stype = t; push(); }
    }
    juce::String findKey(bool quiet)
    {
        const auto k = detectKey(notes); if (k.first < 0) { if (! quiet) say("No notes to read the key from"); return {}; }
        root = k.first; stype = k.second; scaleOn = true; push(); const juce::String t = juce::String("key ") + NN[root] + " " + SC[stype].name; if (! quiet) say("Found " + t); return t;
    }
    int snapPitch(int n, bool force = false) const { if (! scaleOn && ! force) return n; for (int d = 0; d < 12; ++d) { if (n + d <= 127 && inScale(n + d)) return n + d; if (n - d >= 0 && inScale(n - d)) return n - d; } return n; }
    int stepPitch(int n, int dir) const { if (! scaleOn) return juce::jlimit(0, 127, n + dir); int m = n; do m += dir; while (m >= 0 && m <= 127 && ! inScale(m)); return (m < 0 || m > 127) ? n : m; }
    int genMode() const { const juce::String t = SC[stype].name; if (t == "Chromatic") return 2; return ((t.contains("Major") || t.contains("Lydian") || t.contains("Mixolydian") || t.contains("Whole")) && ! t.contains("Minor")) ? 1 : 0; }
    std::vector<int> rowsAll() const { std::vector<int> a; for (int n = 127; n >= 0; --n) if (! (fold && scaleOn) || inScale(n)) a.push_back(n); return a; }
    static juce::String nName(int n) { return juce::String(NN[((n % 12) + 12) % 12]) + juce::String(n / 12 - 1); }
    // ---- undo and edits (on the selected notes, or on all notes when none is selected)
    Snap snapShot() const { Snap q; q.bars = bars; q.n = notes; for (int l = 0; l < 5; ++l) q.l[l] = lanes[l]; return q; }
    void restore(const Snap& q) { bars = q.bars; notes = q.n; for (int l = 0; l < 5; ++l) lanes[l] = q.l[l]; }
    void pushUndo() { undoS.push_back(snapShot()); if (undoS.size() > 200) undoS.erase(undoS.begin()); redoS.clear(); }
    void undo() { if (undoS.empty()) { say("Nothing to undo in the roll"); return; } redoS.push_back(snapShot()); restore(undoS.back()); undoS.pop_back(); push(); }
    void redo() { if (redoS.empty()) { say("Nothing to redo in the roll"); return; } undoS.push_back(snapShot()); restore(redoS.back()); redoS.pop_back(); push(); }
    void clean() { const int L = len(); notes.erase(std::remove_if(notes.begin(), notes.end(), [L](const EN& n) { return n.t >= L || n.t < 0 || n.n < 0 || n.n > 127; }), notes.end()); for (auto& n : notes) n.d = juce::jlimit(1, L - n.t, n.d); for (auto& l : lanes) l.erase(std::remove_if(l.begin(), l.end(), [L](const std::pair<int, float>& p) { return p.first >= L; }), l.end()); if (vspan <= 0 || vspan > L) vspan = L; vx = juce::jlimit(0.0, L - vspan, vx); }
    int nSel() const { int c = 0; for (auto& n : notes) c += n.s ? 1 : 0; return c; }
    template <typename F> void forT(F f) { const bool any = nSel() > 0; for (auto& n : notes) if (! any || n.s) f(n); }
    template <typename F> void edit(F f) { pushUndo(); f(); push(); }
    std::pair<int, int> bounds(bool selOnly) const { int lo = 1 << 30, hi = 0; const bool any = nSel() > 0; for (auto& n : notes) if (! selOnly || ! any || n.s) { lo = juce::jmin(lo, n.t); hi = juce::jmax(hi, n.t + n.d); } return { lo, hi }; }
    bool copy() { if (! nSel()) { say("Select notes first (click, Shift click, or drag a box)"); return false; } const auto b = bounds(true); clip = {}; clip.span = juce::jmax(snap, (b.second - b.first + snap - 1) / snap * snap); for (auto& n : notes) if (n.s) clip.n.push_back({ n.t - b.first, n.d, n.n, n.v, true }); cursor = juce::jmin(len(), b.first + clip.span); return true; }
    void paste() { if (clip.n.empty()) { say("Copy some notes first"); return; } const int at = cursor; pushUndo(); while (at + clip.span > len() && bars < 8) bars *= 2; const int L = len(); if (at >= L) { say("No room after the end of the roll (8 bars at most): set the paste point in the ruler"); return; }
        vspan = L; vx = 0; [&] { for (auto& n : notes) n.s = false; for (auto c : clip.n) if (at + c.t < L) { c.t += at; c.s = true; notes.push_back(c); } cursor = juce::jmin(L, at + clip.span); }(); push(); }
    void del() { if (! nSel()) return; edit([&] { notes.erase(std::remove_if(notes.begin(), notes.end(), [](const EN& n) { return n.s; }), notes.end()); }); }
    void selAll(bool on) { for (auto& n : notes) n.s = on; repaint(); }
    void transpose(int d, bool oct) { edit([&] { forT([&](EN& n) { n.n = oct ? juce::jlimit(0, 127, n.n + 12 * d) : stepPitch(n.n, d); }); }); }
    void nudge(int d) { edit([&] { forT([&](EN& n) { n.t = juce::jlimit(0, len() - n.d, n.t + d); }); }); }
    void lenBy(int d) { edit([&] { forT([&](EN& n) { n.d = juce::jlimit(1, len() - n.t, n.d + d); }); }); }
    void velBy(int d) { edit([&] { forT([&](EN& n) { n.v = juce::jlimit(1, 127, n.v + d); }); }); }
    void quantize() { edit([&] { forT([&](EN& n) { n.t = juce::jlimit(0, len() - 1, (int) std::lround((double) n.t / snap) * snap); }); }); }
    void legato() { edit([&] { std::vector<EN*> a; forT([&](EN& n) { a.push_back(&n); }); std::sort(a.begin(), a.end(), [](EN* x, EN* y) { return x->t < y->t; }); for (auto* n : a) for (auto* m : a) if (m->t > n->t) { n->d = m->t - n->t; break; } }); }
    void reverse() { edit([&] { const auto b = bounds(true); forT([&](EN& n) { n.t = b.first + b.second - (n.t + n.d); }); }); }
    void stretch(double f) { edit([&] { const auto b = bounds(true); forT([&](EN& n) { n.t = b.first + (int) std::lround((n.t - b.first) * f); n.d = juce::jmax(1, (int) std::lround(n.d * f)); }); }); }
    void humanize() { auto& r = juce::Random::getSystemRandom(); edit([&] { forT([&](EN& n) { n.t = juce::jlimit(0, len() - 1, n.t + r.nextInt(5) - 2); n.v = juce::jlimit(1, 127, n.v + r.nextInt(21) - 10); }); }); }
    void fitScale() { edit([&] { forT([&](EN& n) { n.n = snapPitch(n.n, true); }); }); }
    void addChord() { edit([&] { std::vector<EN> add; forT([&](EN& n) { int m = n.n; for (int k = 0; k < 2; ++k) { m = stepPitch(stepPitch(m, 1), 1); if (! scaleOn) m = n.n + (k ? 7 : 3); EN c = n; c.n = juce::jlimit(0, 127, m); add.push_back(c); } }); for (auto& c : add) notes.push_back(c); }); }
    // ---- loading, playing
    void fitV() { const auto all = rowsAll(); if (notes.empty()) { top = 84; return; } int lo = 127, hi = 0; for (auto& n : notes) { lo = juce::jmin(lo, n.n); hi = juce::jmax(hi, n.n); } const double c = (lo + hi) / 2.0; int i = 0; while (i < (int) all.size() - 1 && all[(size_t) i] > c) ++i; top = all[(size_t) juce::jlimit(0, juce::jmax(0, (int) all.size() - rows), i - rows / 2)]; }
    void fitAll() { vx = 0; vspan = len(); fitV(); }
    void setAll(std::vector<EN> n, int b, const juce::String& nm) { pushUndo(); if (! chain) { if (keepPlay && (proc.rollOn.load() || proc.rollHost.load())) proc.rollFlush.store(true); else stop(); } notes = std::move(n); bars = juce::jlimit(1, 8, b); name = nm; cursor = 0; clean(); fitAll(); push(); }
    void stop() { proc.rollOn.store(false); repaint(); }
    void play() { if (proc.rollOn.load()) { stop(); return; } if (notes.empty()) { say("The roll is empty. Draw notes, pick a pattern, or press Generate"); return; } push(); proc.rollOn.store(true); repaint(); }
    void loadPattern(int g, int i)
    {
        const auto it = lib["groups"][g]["items"][i]; const auto f = it[3]; std::vector<EN> v; if (auto* a = f.getArray()) for (int k = 0; k + 3 < a->size(); k += 4) v.push_back({ (int) a->getReference(k), (int) a->getReference(k + 1), (int) a->getReference(k + 2), (int) a->getReference(k + 3), false });
        setAll(v, (int) it[2], it[0].toString()); setBpm((int) it[1]); const auto kt = findKey(true); say("Loaded " + it[0].toString() + " at " + juce::String((int) it[1]) + " BPM" + (kt.isEmpty() ? juce::String() : ", " + kt));
    }
    void generate(int s)
    {
        if (s <= 0) s = 1 + juce::Random::getSystemRandom().nextInt(16777214); seed = s; seedE.setText(juce::String(s), false); const auto g = jpurrr::melodyGenerate(s, root, genMode(), style);
        if (! g.ok) { say("No melody this time, try again"); return; }
        std::vector<EN> v; for (int i = 0; i < g.n; ++i) v.push_back({ (int) std::lround(g.ev[i].beat * 24), juce::jmax(1, (int) std::lround(g.ev[i].len * 24)), (int) g.ev[i].note, (int) g.ev[i].vel, false });
        setAll(v, (int) std::ceil(g.beats / 4.0), g.name); setBpm(g.bpm); say(g.name);
    }
    // ---- MIDI files
    bool writeMidi(const juce::File& file) const
    {
        juce::MidiMessageSequence sq; const int bpm = juce::jmax(20, (int) std::lround(bpmNow())); sq.addEvent(juce::MidiMessage::tempoMetaEvent(60000000 / bpm), 0); sq.addEvent(juce::MidiMessage::timeSignatureMetaEvent(4, 4), 0);
        for (auto& n : notes) { const double a = n.t * 20.0, e = juce::jmin((double) len() * 20.0, a + juce::jmax(1, n.d) * 20.0); sq.addEvent(juce::MidiMessage::noteOn(1, juce::jlimit(0, 127, n.n), (juce::uint8) juce::jlimit(1, 127, n.v)), a); sq.addEvent(juce::MidiMessage::noteOff(1, juce::jlimit(0, 127, n.n)), juce::jmax(a + 1, e)); }
        for (int l = 0; l < 3; ++l) for (auto& pt : lanes[l]) { const double a = pt.first * 20.0; sq.addEvent(l == 0 ? juce::MidiMessage::controllerEvent(1, 1, juce::jlimit(0, 127, (int) std::lround(pt.second * 127))) : l == 1 ? juce::MidiMessage::pitchWheel(1, juce::jlimit(0, 16383, (int) std::lround(pt.second * 16383))) : juce::MidiMessage::channelPressureChange(1, juce::jlimit(0, 127, (int) std::lround(pt.second * 127))), a); }
        sq.sort(); sq.updateMatchedPairs(); juce::MidiFile mf; mf.setTicksPerQuarterNote(480); mf.addTrack(sq); file.deleteFile(); juce::FileOutputStream os(file); return os.openedOk() && mf.writeTo(os);
    }
    juce::String fileName() const { return juce::File::createLegalFileName(name.isEmpty() ? juce::String("whiskerwave-roll ") + juce::String::charToString((juce::juce_wchar) ('A' + cur)) : name); }
    void exportMidi()
    {
        fc = std::make_unique<juce::FileChooser>("Export MIDI", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(fileName() + ".mid"), "*.mid");
        juce::Component::SafePointer<RollPanel> self(this); fc->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [self](const juce::FileChooser& f)
        { if (self == nullptr || f.getResult() == juce::File()) return; const auto file = f.getResult().withFileExtension("mid"); if (self->writeMidi(file)) self->say("Exported " + file.getFileName()); else self->say("Could not write the file"); });
    }
    void dragOut()
    {   // drag the slot shown into the DAW (or onto the desktop) as a .mid file
        if (notes.empty()) { say("This slot is empty"); return; } auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("WhiskerWave MIDI"); dir.createDirectory();
        const auto file = dir.getChildFile(fileName() + ".mid"); if (! writeMidi(file)) { say("Could not write the file"); return; }
        juce::DragAndDropContainer::performExternalDragDropOfFiles({ file.getFullPathName() }, false, this);
    }
    void importMidi()
    {
        fc = std::make_unique<juce::FileChooser>("Import MIDI", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.mid;*.midi"); juce::Component::SafePointer<RollPanel> self(this);
        fc->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [self](const juce::FileChooser& f)
        {
            if (self == nullptr || f.getResult() == juce::File()) return; auto& P = *self; juce::FileInputStream is(f.getResult()); juce::MidiFile mf; if (! is.openedOk() || ! mf.readFrom(is) || mf.getTimeFormat() <= 0) { P.say("That is not a standard MIDI file"); return; }
            const double ppq = mf.getTimeFormat(); std::vector<EN> v; double bpm = 0; int end = 0;
            for (int t = 0; t < mf.getNumTracks(); ++t)
            {
                auto sq = *mf.getTrack(t); sq.updateMatchedPairs();
                for (int i = 0; i < sq.getNumEvents(); ++i)
                {
                    auto* e = sq.getEventPointer(i); const auto& m = e->message;
                    if (m.isTempoMetaEvent() && bpm <= 0) bpm = 60.0 / m.getTempoSecondsPerQuarterNote();
                    if (m.isNoteOn() && m.getChannel() != 10 && e->noteOffObject != nullptr) { const int a = (int) std::lround(m.getTimeStamp() * 24.0 / ppq), d = juce::jmax(1, (int) std::lround((e->noteOffObject->message.getTimeStamp() - m.getTimeStamp()) * 24.0 / ppq)); v.push_back({ a, d, m.getNoteNumber(), juce::jmax(1, (int) m.getVelocity()), false }); end = juce::jmax(end, a + d); }
                }
            }
            if (v.empty()) { P.say("No notes found in that file (drums on channel 10 are skipped)"); return; }
            const int nb = juce::jmax(1, (end + 95) / 96), cut = juce::jmin(8, nb); v.erase(std::remove_if(v.begin(), v.end(), [cut](const EN& n) { return n.t >= cut * 96; }), v.end());
            P.setAll(v, cut, f.getResult().getFileNameWithoutExtension()); if (bpm > 0) P.setBpm(std::round(bpm)); const auto kt = P.findKey(true); P.say("Loaded " + juce::String((int) v.size()) + " notes" + (nb > 8 ? " (first 8 bars)" : "") + (kt.isEmpty() ? juce::String() : ", " + kt));
        });
    }
    // ---- geometry: KW keys, RH ruler, VH velocity lane; time view vx .. vx + vspan ticks
    juce::Rectangle<float> cvR() const { return rc(9, 66, getWidth() - 18.f, getHeight() - 74.f); }
    juce::Rectangle<float> gridR() const { const auto c = cvR(); return rc(c.getX() + KW, c.getY() + RH, c.getWidth() - KW - 6, c.getHeight() - RH - VH - 4); }
    juce::Rectangle<float> velR() const { const auto c = cvR(); return rc(c.getX() + KW, c.getBottom() - VH, c.getWidth() - KW - 6, VH - 4); }
    void layoutRows() { const auto all = rowsAll(); rows = juce::jmax(6, (int) (gridR().getHeight() / rowPx)); int i0 = 0; while (i0 < (int) all.size() - 1 && all[(size_t) i0] > top) ++i0; i0 = juce::jlimit(0, juce::jmax(0, (int) all.size() - rows), i0); vis.assign(all.begin() + i0, all.begin() + juce::jmin((int) all.size(), i0 + rows)); top = vis.empty() ? 84 : vis[0]; }
    float rowH() const { return gridR().getHeight() / (float) juce::jmax(1, (int) vis.size()); }
    float tx(double t) const { const auto g = gridR(); return g.getX() + (float) ((t - vx) / vspan) * g.getWidth(); }
    double xt(float x) const { const auto g = gridR(); return vx + (x - g.getX()) / g.getWidth() * vspan; }
    float ny(int n) const { for (size_t i = 0; i < vis.size(); ++i) if (vis[i] == n) return gridR().getY() + (float) i * rowH(); return -1; }
    int rowAt(float y) const { if (vis.empty()) return 60; return vis[(size_t) juce::jlimit(0, (int) vis.size() - 1, (int) std::floor((y - gridR().getY()) / rowH()))]; }
    int hitNote(juce::Point<float> p) const { for (int i = (int) notes.size() - 1; i >= 0; --i) { const auto& n = notes[(size_t) i]; const float y = ny(n.n); if (y < 0) continue; const float x = tx(n.t), w = juce::jmax(3.f, tx(n.t + n.d) - x); if (p.x >= x && p.x <= x + w && p.y >= y && p.y <= y + rowH()) return i; } return -1; }
    int edgeOf(const EN& n, float x) const { const float a = tx(n.t), b = tx(n.t + n.d); return (b - a > 14 && x < a + 5) ? 4 : x > b - 6 ? 2 : 1; }
    void zoom(double f, double at = -1) { const double L = len(), c = at >= 0 ? at : vx + vspan / 2, ns = juce::jlimit(24.0, L, vspan * f); vx = juce::jlimit(0.0, L - ns, c - (c - vx) * ns / vspan); vspan = ns; repaint(); }
    // ---- painting
    float btn(juce::Graphics& g, const juce::String& t, float x, float y, bool on, std::function<void()> fn, bool arrow = false, bool enabled = true)
    {
        const float w = tw(t) + (arrow ? 30 : 22); const auto r = rc(x, y, w, 24); paintBox(g, r, on ? cSelBg : cBtn, on ? cLilac : cLine); paintText(g, t, arrow ? r.withTrimmedRight(14) : r, (on ? cMist : cText).withAlpha(enabled ? 1.f : .4f), font(11.5f));
        if (arrow) paintText(g, juce::String(juce::CharPointer_UTF8("\xe2\x96\xbe")), rc(r.getRight() - 16, y, 14, 24), cDim, font(10)); if (enabled) hits.push_back({ r, fn, t }); return x + w + 6;
    }
    float cap(juce::Graphics& g, const juce::String& t, float x, float y) { const float w = tw(t, 10) + t.length() * 1.2f + 6; paintText(g, t, rc(x, y, w, 24), cDim, font(10, 600, false, 1.f), juce::Justification::centredLeft); return x + w + 4; }
    float seg(juce::Graphics& g, const juce::StringArray& s, int on, float x, float y, std::function<void(int)> fn)
    {
        for (int i = 0; i < s.size(); ++i) { const float w = tw(s[i]) + 14; const auto r = rc(x, y, w, 24); paintBox(g, r, i == on ? cSelBg : cBtn, i == on ? cLilac : cLine, 0); paintText(g, s[i], r, i == on ? cMist : cDim, font(11)); hits.push_back({ r, [fn, i] { fn(i); }, s[i] }); x += w; }
        return x + 6;
    }
    static float tw(const juce::String& s, float sz = 11.5f) { juce::GlyphArrangement ga; ga.addLineOfText(font(sz), s, 0, 0); return ga.getBoundingBox(0, -1, true).getWidth(); }
    void menu(juce::PopupMenu m, std::function<void(int)> done) { juce::Component::SafePointer<RollPanel> self(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [self, done](int r) { if (self != nullptr && r > 0) { done(r); self->grabKeyboardFocus(); } }); }
    void editMenu()
    {
        juce::PopupMenu m; int id = 1; std::vector<std::function<void()>> fns; auto add = [&](const juce::String& t, const juce::String& k, std::function<void()> f) { m.addItem(id++, k.isEmpty() ? t : t + "\t" + k); fns.push_back(f); };
        add("Undo", "Ctrl+Z", [this] { undo(); }); add("Redo", "Ctrl+Shift+Z", [this] { redo(); }); m.addSeparator();
        add("Cut", "Ctrl+X", [this] { if (copy()) del(); }); add("Copy", "Ctrl+C", [this] { copy(); }); add("Paste", "Ctrl+V", [this] { paste(); }); add("Duplicate", "Ctrl+D", [this] { if (copy()) paste(); }); add("Delete", "Del", [this] { del(); }); add("Select all", "Ctrl+A", [this] { selAll(true); }); m.addSeparator();
        add("Quantize", "Q", [this] { quantize(); }); add("Legato", "L", [this] { legato(); }); add("Reverse", "", [this] { reverse(); }); add("Stretch x2", "", [this] { stretch(2); }); add("Stretch x0.5", "", [this] { stretch(.5); }); add("Humanize", "H", [this] { humanize(); }); add("Fit to scale", "", [this] { fitScale(); }); add("Add chord (3 notes in the scale)", "", [this] { addChord(); }); m.addSeparator();
        add("Copy slot to next empty slot", "", [this] { putSlot(); int j = -1; for (int i = 0; i < 8; ++i) if (i != cur && ! slotFull(i)) { j = i; break; } if (j < 0) { say("All 8 slots are in use"); return; } slots[j] = slots[cur]; gotoSlot(j, true); say(juce::String("Copied to slot ") + juce::String::charToString((juce::juce_wchar) ('A' + j))); });
        add("Clear this automation lane", "", [this] { if (lane == 0) { say("Pick an automation lane first (Lane menu)"); return; } edit([this] { lanes[lane - 1].clear(); }); }); m.addSeparator();
        add("Transpose +1", "Up", [this] { transpose(1, false); }); add("Transpose -1", "Down", [this] { transpose(-1, false); }); add("Octave up", "Shift+Up", [this] { transpose(1, true); }); add("Octave down", "Shift+Down", [this] { transpose(-1, true); }); add("Velocity +10", "Ctrl+Up", [this] { velBy(10); }); add("Velocity -10", "Ctrl+Down", [this] { velBy(-10); });
        menu(m, [fns](int r) { if (r >= 1 && r <= (int) fns.size()) fns[(size_t) r - 1](); });
    }
    void paint(juce::Graphics& g) override
    {
        hits.clear(); layoutRows(); paintBox(g, getLocalBounds().toFloat(), cPanel, cLine, 7); const bool playing = proc.rollOn.load() || proc.rollHost.load(); const bool sync = proc.rollSync.load();
        // row 1: transport, tempo, length, grid, tools, edit; files on the right
        paintText(g, "PIANO ROLL", rc(10, 8, 90, 24), cText, font(13, 700, false, 1.f), juce::Justification::centredLeft); float x = 106;
        x = btn(g, proc.rollHost.load() ? "DAW" : proc.rollOn.load() ? "Pause" : "Play", x, 8, true, [this] { play(); }); x = btn(g, "Stop", x, 8, false, [this] { stop(); }); x = btn(g, "Loop", x, 8, proc.rollLoop.load(), [this] { proc.rollLoop.store(! proc.rollLoop.load()); push(); });
        x = cap(g, "BPM", x, 8); bpmE.setTopLeftPosition((int) x, 8); x += 50; x = btn(g, "Sync", x, 8, sync, [this] { proc.rollSync.store(! proc.rollSync.load()); push(); });
        x = cap(g, "BARS", x, 8); { int bi = 0; const int bv[] = { 1, 2, 4, 8 }; for (int i = 0; i < 4; ++i) if (bv[i] == bars) bi = i; x = seg(g, { "1", "2", "4", "8" }, bi, x, 8, [this](int i) { const int bv2[] = { 1, 2, 4, 8 }; if (bv2[i] == bars) return; pushUndo(); bars = bv2[i]; push(); fitAll(); }); }
        x = cap(g, "SNAP", x, 8); int si = 0; for (int i = 0; i < 6; ++i) if (snapV[i] == snap) si = i;
        x = btn(g, snapN[si], x, 8, false, [this] { juce::PopupMenu m; for (int i = 0; i < 6; ++i) m.addItem(i + 1, snapN[i], true, snapV[i] == snap); menu(m, [this](int r) { snap = snapV[r - 1]; push(); }); }, true);
        x = seg(g, { "Draw", "Select" }, tool, x, 8, [this](int i) { tool = i; repaint(); grabKeyboardFocus(); });
        x = btn(g, "Undo", x, 8, false, [this] { undo(); }, false, ! undoS.empty()); x = btn(g, "Redo", x, 8, false, [this] { redo(); }, false, ! redoS.empty());
        x = btn(g, "Edit...", x, 8, false, [this] { editMenu(); }, true); x = btn(g, "Quantize", x, 8, false, [this] { quantize(); });
        x = cap(g, "SLOT", x, 8); for (int i = 0; i < 8; ++i)
        {   // pattern slots A to H: bright when filled, outlined when it starts at the next bar
            const juce::String c = juce::String::charToString((juce::juce_wchar) ('A' + i)); const float w = 18; const auto r = rc(x, 8, w, 24); const bool on = i == cur, full = slotFull(i);
            paintBox(g, r, on ? cSelBg : cBtn, on ? cLilac : cLine, 0); paintText(g, c, r, on ? cMist : full ? cText : cDim.withAlpha(.5f), font(11)); if (i == proc.rollPend.load()) { g.setColour(cGold); g.drawRect(r.reduced(1), 1.f); }
            hits.push_back({ r, [this, i] { if (i == cur) return; if ((proc.rollOn.load() || proc.rollHost.load()) && ! chain) { proc.setRollState(toVar(), true); proc.rollPend.store(i); say(juce::String("Slot ") + juce::String::charToString((juce::juce_wchar) ('A' + i)) + " starts at the next bar"); } else gotoSlot(i, true); }, "slot" }); x += w;
        }
        x += 6; x = btn(g, "Chain", x, 8, chain, [this] { chain = ! chain; proc.rollPend.store(-1); push(); }); x += 6; x = btn(g, "Keep playing", x, 8, keepPlay, [this] { keepPlay = ! keepPlay; push(); });
        float rx = (float) getWidth() - 10; auto rb = [&](const juce::String& t, std::function<void()> fn) { const float w = tw(t) + 22; rx -= w; btn(g, t, rx, 8, false, fn); rx -= 6; };
        rb("Clear", [this] { setAll({}, bars, {}); }); rb("Export MIDI", [this] { exportMidi(); }); rb("Import MIDI", [this] { importMidi(); });
        // row 2: key and scale, zoom, patterns, status; generator on the right
        x = cap(g, "KEY", 10, 36); x = btn(g, "Scale", x, 36, scaleOn, [this] { scaleOn = ! scaleOn; push(); });
        x = btn(g, NN[root], x, 36, false, [this] { juce::PopupMenu m; for (int i = 0; i < 12; ++i) m.addItem(i + 1, NN[i], true, i == root); menu(m, [this](int r) { setKey(r - 1, stype); }); }, true);
        x = btn(g, SC[stype].name, x, 36, false, [this] { juce::PopupMenu m; for (int i = 0; i < 18; ++i) m.addItem(i + 1, SC[i].name, true, i == stype); menu(m, [this](int r) { setKey(root, r - 1); }); }, true);
        x = btn(g, "Follow", x, 36, follow, [this] { follow = ! follow; push(); }); x = btn(g, "Find key", x, 36, false, [this] { findKey(false); });
        x = btn(g, "Fold", x, 36, fold, [this] { fold = ! fold; if (fold) scaleOn = true; fitV(); push(); });
        x = cap(g, "ZOOM", x, 36); x = btn(g, "-", x, 36, false, [this] { zoom(1.5); }); x = btn(g, "+", x, 36, false, [this] { zoom(1 / 1.5); }); x = btn(g, "Fit", x, 36, false, [this] { fitAll(); repaint(); });
        x = btn(g, "Pattern library...", x, 36, false, [this] { juce::PopupMenu m; const auto gs = lib["groups"]; for (int gi = 0; gi < gs.size(); ++gi) { juce::PopupMenu sub; const auto its = gs[gi]["items"]; for (int i = 0; i < its.size(); ++i) sub.addItem(gi * 1000 + i + 1, its[i][0].toString()); m.addSubMenu(gs[gi]["name"].toString(), sub); } menu(m, [this](int r) { loadPattern((r - 1) / 1000, (r - 1) % 1000); }); }, true);
        x = cap(g, "LANE", x, 36); x = btn(g, LNAME[lane], x, 36, false, [this] { juce::PopupMenu m; for (int i = 0; i < 6; ++i) m.addItem(i + 1, LNAME[i], true, i == lane); menu(m, [this](int r) { lane = r - 1; repaint(); }); }, true);
        x = btn(g, "MIDI out", x, 36, midiOut, [this] { midiOut = ! midiOut; push(); }); x = btn(g, "Drag MIDI", x, 36, false, [this] { dragOut(); });
        float gx2 = (float) getWidth() - 10; { const float w = tw("Generate") + 22; gx2 -= w; btn(g, "Generate", gx2, 36, true, [this] { generate(0); }); gx2 -= 6 + 72; seedE.setTopLeftPosition((int) gx2, 36); gx2 -= 6;
            const juce::String sn = jpurrr::melodyStyleName(style); const float w2 = tw(sn) + 30; gx2 -= w2; btn(g, sn, gx2, 36, false, [this] { juce::PopupMenu m; for (int i = 0; i < 6; ++i) m.addItem(i + 1, jpurrr::melodyStyleName(i), true, i == style); menu(m, [this](int r) { style = r - 1; push(); }); }, true);
            gx2 -= 6; const float w3 = tw("GENERATE", 10) + 8 * 1.2f + 6; gx2 -= w3; paintText(g, "GENERATE", rc(gx2, 36, w3, 24), cDim, font(10, 600, false, 1.f), juce::Justification::centredLeft); }
        { const int ns = nSel(); const juce::String st = status.isNotEmpty() ? status : (hover >= 0 ? nName(hover) + "   " : juce::String()) + (notes.empty() ? juce::String() : juce::String((int) notes.size()) + " notes" + (ns ? ", " + juce::String(ns) + " selected" : juce::String())) + (name.isNotEmpty() ? "   " + name : juce::String());
          paintText(g, st, rc(x + 4, 36, gx2 - x - 12, 24), cAcc, font(11), juce::Justification::centredRight); }
        // canvas
        const auto G = gridR(); const auto C = cvR(); const auto V = velR(); paintBox(g, G, cDisp, cDisp, 0); const float rh = rowH(); const int L = len();
        for (size_t i = 0; i < vis.size(); ++i) { const int n = vis[i]; const float y = G.getY() + (float) i * rh; const int pc = ((n % 12) + 12) % 12; const bool blk = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10, inS = inScale(n), isRoot = pc == root;
            g.setColour(scaleOn ? (isRoot ? cPurple.withAlpha(.2f) : inS ? juce::Colours::white.withAlpha(.085f) : juce::Colours::black.withAlpha(.25f)) : juce::Colours::white.withAlpha(blk ? .035f : .075f)); g.fillRect(G.getX(), y, G.getWidth(), rh);
            if (pc == 0 || (fold && scaleOn && isRoot)) { g.setColour(juce::Colours::white.withAlpha(.14f)); g.fillRect(G.getX(), y + rh - 1, G.getWidth(), 1.f); }
            g.setColour(blk ? juce::Colour(0xff15161a) : juce::Colour(0xffd9dbe2)); g.fillRect(C.getX(), y, KW - 2.f, rh - .5f); if (scaleOn && inS) { g.setColour(isRoot ? cPurple : cAcc); g.fillRect(C.getX() + KW - 6, y, 4.f, rh - .5f); }
            if (pc == 0 || (rh >= 11 && (fold || (isRoot && scaleOn)))) paintText(g, nName(n), rc(C.getX() + 3, y, KW - 8, rh), blk ? juce::Colour(0xffd9dbe2) : juce::Colour(0xff15161a), font(9), juce::Justification::centredLeft); }
        { juce::Graphics::ScopedSaveState ss(g); g.reduceClipRegion(rc(G.getX(), C.getY(), G.getWidth(), C.getHeight()).toNearestInt());
          int st = snap; while (st / vspan * G.getWidth() < 5) st *= 2;
          for (int t = (int) (vx / st) * st; t <= vx + vspan; t += st) { const float xx = std::round(tx(t)) + .5f; g.setColour(juce::Colours::white.withAlpha(t % 96 == 0 ? .35f : t % 24 == 0 ? .16f : .05f)); g.fillRect(xx, G.getY(), 1.f, G.getHeight()); }
          g.setColour(juce::Colour(0xff0b0d10)); g.fillRect(G.getX(), C.getY(), G.getWidth(), (float) RH); g.setColour(cDim);
          for (int b = 0; b < bars; ++b) { const float xx = tx(b * 96); g.fillRect(xx, C.getY() + RH - 5, 1.f, 5.f); paintText(g, juce::String(b + 1), rc(xx + 4, C.getY(), 30, (float) RH), cDim, font(9.5f), juce::Justification::centredLeft); }
          for (int q = 24; q < L; q += 24) if (q % 96) g.fillRect(tx(q), C.getY() + RH - 3, 1.f, 3.f);
          if (vspan < L) { g.setColour(cPurple.withAlpha(.55f)); g.fillRect(G.getX() + (float) (vx / L) * G.getWidth(), C.getY() + RH - 2, (float) (vspan / L) * G.getWidth(), 2.f); }
          { const float cx = tx(cursor); juce::Path p; p.addTriangle(cx - 4, C.getY() + 1, cx + 4, C.getY() + 1, cx, C.getY() + 7); g.setColour(cGold); g.fillPath(p); }
          for (auto& n : notes) { const float y = ny(n.n); if (y < 0) continue; const float xx = tx(n.t), w = juce::jmax(3.f, tx(n.t + n.d) - xx - 1); if (xx + w < G.getX() || xx > G.getRight()) continue;
              g.setColour((n.s ? cGold : cAcc).withAlpha(.4f + .6f * n.v / 127.f)); g.fillRect(xx, y + 1, w, rh - 2);
              if (n.s) { g.setColour(juce::Colours::white); g.drawRect(xx, y + 1, w, rh - 2, 1.f); } else if (scaleOn && ! inScale(n.n)) { g.setColour(cPink); g.drawRect(xx, y + 1, w, rh - 2, 1.f); }
              if (rh >= 11 && w > 26) paintText(g, nName(n.n), rc(xx + 3, y, w - 4, rh), juce::Colour(0xff06080a), font(9), juce::Justification::centredLeft); }
          if (dr.k == 5) { g.setColour(cGold.withAlpha(.1f)); g.fillRect(dr.box); g.setColour(cGold); g.drawRect(dr.box, 1.f); }
          paintBox(g, V, cDisp, cLine, 0);
          if (lane == 0) { for (auto& n : notes) { const float xx = tx(n.t), hh = V.getHeight() * n.v / 127.f; if (xx < G.getX() || xx > G.getRight()) continue; g.setColour(n.s ? cGold : cPurple); g.fillRect(xx, V.getBottom() - hh, 3.f, hh); g.fillRect(xx, V.getBottom() - hh, 7.f, 2.f); } }
          else
          {   // automation lane: points joined by lines, held before the first and after the last
              const auto& P = lanes[lane - 1]; auto ly = [&](float v) { return V.getBottom() - v * V.getHeight(); }; if (lane == 2) { g.setColour(juce::Colours::white.withAlpha(.18f)); g.fillRect(V.getX(), ly(.5f), V.getWidth(), 1.f); }
              if (! P.empty()) { juce::Path pa; pa.startNewSubPath(G.getX(), ly(P[0].second)); for (auto& pt : P) pa.lineTo(tx(pt.first), ly(pt.second)); pa.lineTo(G.getRight(), ly(P.back().second)); g.setColour(cGold); g.strokePath(pa, juce::PathStrokeType(1.5f)); for (auto& pt : P) g.fillRect(tx(pt.first) - 2, ly(pt.second) - 2, 4.f, 4.f); }
              else paintText(g, juce::String("Draw ") + juce::String(LNAME[lane]).toLowerCase() + " here", rc(V.getX() + 8, V.getY(), 300, V.getHeight()), cDim, font(10), juce::Justification::centredLeft);
          }
          if (playing) { const float xx = tx(proc.rollPos.load()); if (xx >= G.getX() && xx <= G.getRight()) { g.setColour(cPink); g.fillRect(xx, G.getY(), 2.f, G.getHeight() + VH); } } }
        { static const char* LS[6] = { "VEL", "MOD", "BEND", "AT", "A", "B" }; paintText(g, LS[lane], rc(C.getX() + 3, V.getY(), 36, V.getHeight()), cDim, font(9.5f), juce::Justification::centredLeft); }
        if (hasKeyboardFocus(false)) { g.setColour(cAcc.withAlpha(.5f)); g.drawRect(C.reduced(-1), 1.f); }
    }
    // ---- mouse
    void aud(int n) { proc.noteFromUi(n, .8f, true); juce::Timer::callAfterDelay(140, [this, n, s = juce::Component::SafePointer<RollPanel>(this)] { if (s != nullptr) proc.noteFromUi(n, 0.f, false); }); }
    void velAt(float x, float y)
    {
        const auto V = velR(); int b = -1; float bd = 1e9f; for (int i = 0; i < (int) notes.size(); ++i) { const float d = std::abs(tx(notes[(size_t) i].t) - x); if (d < bd) { bd = d; b = i; } } if (b < 0 || bd >= 12) return;
        const int v = juce::jlimit(1, 127, (int) std::lround((1.f - (y - V.getY()) / V.getHeight()) * 127.f)); auto& n = notes[(size_t) b];
        if (n.s && nSel() > 1 && dr.vbase.size() == notes.size()) { const int dv = v - dr.vbase[(size_t) b]; for (size_t i = 0; i < notes.size(); ++i) if (notes[i].s) notes[i].v = juce::jlimit(1, 127, dr.vbase[i] + dv); } else n.v = v; push();
    }
    void laneDraw(juce::Point<float> p, bool erase)
    {   // click and drag draws points on the grid (one per Snap step), right click deletes the point under the mouse
        auto& P = lanes[lane - 1]; const auto V = velR();
        if (erase) { for (size_t i = 0; i < P.size(); ++i) if (std::abs(tx(P[i].first) - p.x) < 6) { P.erase(P.begin() + (long) i); break; } }
        else { const int t = juce::jlimit(0, len() - 1, (int) std::lround(xt(p.x) / snap) * snap); const float v = (float) juce::jlimit(0.0, 1.0, std::round((1.0 - (p.y - V.getY()) / V.getHeight()) * 100) / 100); bool f = false; for (auto& pt : P) if (pt.first == t) { pt.second = v; f = true; } if (! f) { P.push_back({ t, v }); std::sort(P.begin(), P.end()); } }
        push();
    }
    void addAt(juce::Point<float> p)
    {
        pushUndo(); const int nn = snapPitch(rowAt(p.y)), t = juce::jlimit(0, len() - 1, (int) std::floor(xt(p.x) / snap) * snap); for (auto& m : notes) m.s = false;
        notes.push_back({ t, juce::jmin(lastLen, len() - t), nn, 100, true }); dr = {}; dr.k = 1; dr.i = (int) notes.size() - 1; dr.x0 = p.x; dr.y0 = p.y; dr.t0 = t; dr.d0 = notes.back().d; dr.n0 = nn; dr.base.push_back({ dr.i, t, notes.back().d, nn }); aud(nn); push();
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        grabKeyboardFocus(); const auto p = e.position; for (int i = (int) hits.size() - 1; i >= 0; --i) if (hits[(size_t) i].r.contains(p)) { auto fn = hits[(size_t) i].fn; if (fn) fn(); return; }
        const auto G = gridR(), V = velR(), C = cvR(); dr = {};
        if (p.x < G.getX() && p.x >= C.getX() && p.y >= G.getY() && p.y < G.getBottom()) { aud(rowAt(p.y)); return; }
        if (p.y < G.getY() && p.y >= C.getY() && p.x >= G.getX()) { dr.k = 6; dr.x0 = p.x; dr.vx0 = vx; return; }
        if (p.x >= V.getX() && V.expanded(0, 4).contains(p)) { pushUndo(); if (lane > 0) { dr.k = 8; dr.add = e.mods.isPopupMenu(); laneDraw(p, dr.add); return; } dr.k = 3; for (auto& n : notes) dr.vbase.push_back(n.v); velAt(p.x, p.y); return; }
        if (! G.contains(p)) return; const int i = hitNote(p);
        if (e.mods.isPopupMenu()) { dr.k = 7; dr.moved = i >= 0; if (i >= 0) { pushUndo(); if (notes[(size_t) i].s) notes.erase(std::remove_if(notes.begin(), notes.end(), [](const EN& n) { return n.s; }), notes.end()); else notes.erase(notes.begin() + i); push(); } return; }
        if (i >= 0)
        {
            auto& n = notes[(size_t) i]; if (e.mods.isShiftDown()) { n.s = ! n.s; repaint(); return; } if (! n.s) { for (auto& m : notes) m.s = false; n.s = true; }
            pushUndo(); if (e.mods.isAltDown()) { std::vector<EN> cp; for (auto& m : notes) if (m.s) { EN c = m; c.s = false; cp.push_back(c); } for (auto& c : cp) notes.push_back(c); }
            const auto& h = notes[(size_t) i]; dr.k = edgeOf(h, p.x); dr.i = i; dr.x0 = p.x; dr.y0 = p.y; dr.t0 = h.t; dr.d0 = h.d; dr.n0 = h.n; for (int q = 0; q < (int) notes.size(); ++q) if (notes[(size_t) q].s) dr.base.push_back({ q, notes[(size_t) q].t, notes[(size_t) q].d, notes[(size_t) q].n });
            if (dr.k == 1) aud(h.n); repaint(); return;
        }
        if (e.mods.isShiftDown() || tool == 1) { if (! e.mods.isShiftDown()) for (auto& m : notes) m.s = false; dr.k = 5; dr.add = e.mods.isShiftDown(); dr.x0 = p.x; dr.y0 = p.y; dr.box = rc(p.x, p.y, 0, 0); repaint(); return; }
        addAt(p);
    }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (dr.k == 0) return; const auto p = e.position; const auto G = gridR(); const int L = len();
        if (dr.k == 6) { if (std::abs(p.x - dr.x0) > 3) dr.moved = true; if (dr.moved) { vx = juce::jlimit(0.0, L - vspan, dr.vx0 - (p.x - dr.x0) / G.getWidth() * vspan); repaint(); } return; }
        if (dr.k == 3) { velAt(p.x, p.y); return; } if (dr.k == 8) { laneDraw(p, dr.add); return; }
        if (dr.k == 7) { const int i = hitNote(p); if (i >= 0) { if (! dr.moved) { pushUndo(); dr.moved = true; } notes.erase(notes.begin() + i); push(); } return; }
        if (dr.k == 5) { dr.box = juce::Rectangle<float>(juce::Point<float>(dr.x0, dr.y0), p); repaint(); return; }
        if (dr.i < 0 || dr.i >= (int) notes.size()) return; const int q = e.mods.isAltDown() ? 1 : snap; auto sn = [q](double t) { return (int) std::lround(t / q) * q; }; const double dt = xt(p.x) - xt(dr.x0);
        if (dr.k == 2) { const int nd = juce::jmax(q, sn(dr.d0 + dt)), dd = nd - dr.d0; for (auto& b : dr.base) notes[(size_t) b.i].d = juce::jlimit(1, L - notes[(size_t) b.i].t, b.d + dd); }
        else if (dr.k == 4) { const int nt = juce::jlimit(0, dr.t0 + dr.d0 - 1, sn(dr.t0 + dt)), d2 = nt - dr.t0; for (auto& b : dr.base) { const int e2 = b.t + b.d; auto& m = notes[(size_t) b.i]; m.t = juce::jlimit(0, e2 - 1, b.t + d2); m.d = e2 - m.t; } }
        else
        {
            int lo = 1 << 30, hi = -(1 << 30), nlo = 127, nhi = 0; for (auto& b : dr.base) { lo = juce::jmin(lo, b.t); hi = juce::jmax(hi, b.t + b.d); nlo = juce::jmin(nlo, b.n); nhi = juce::jmax(nhi, b.n); }
            const int dtq = juce::jlimit(-lo, L - hi, sn(dr.t0 + dt) - dr.t0); const int tgt = snapPitch(juce::jlimit(0, 127, rowAt(p.y))), dn = juce::jlimit(-nlo, 127 - nhi, tgt - dr.n0);
            const int was = notes[(size_t) dr.i].n; for (auto& b : dr.base) { auto& m = notes[(size_t) b.i]; m.t = b.t + dtq; m.n = b.n + dn; } if (notes[(size_t) dr.i].n != was) aud(notes[(size_t) dr.i].n);
        }
        proc.setRollState(toVar(), true); repaint();
    }
    void mouseUp(const juce::MouseEvent&) override
    {
        if (dr.k == 6 && ! dr.moved) cursor = juce::jlimit(0, len(), (int) std::lround(xt(dr.x0) / snap) * snap);
        if (dr.k == 5) { const auto b = dr.box; if (b.getWidth() < 3 && b.getHeight() < 3) { if (! dr.add) cursor = juce::jlimit(0, len(), (int) std::floor(xt(b.getX()) / snap) * snap); }
            else for (auto& n : notes) { const float y = ny(n.n); if (y < 0) continue; const float a = tx(n.t), c = tx(n.t + n.d); if (c >= b.getX() && a <= b.getRight() && y + rowH() >= b.getY() && y <= b.getBottom()) n.s = true; } }
        if ((dr.k == 1 || dr.k == 2 || dr.k == 4) && dr.base.size() == 1 && dr.i >= 0 && dr.i < (int) notes.size()) lastLen = notes[(size_t) dr.i].d;
        dr = {}; push();
    }
    void mouseMove(const juce::MouseEvent& e) override
    {
        const auto p = e.position; const auto G = gridR(); const int i = G.contains(p) ? hitNote(p) : -1;
        setMouseCursor(i >= 0 ? (edgeOf(notes[(size_t) i], p.x) == 1 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::LeftRightResizeCursor) : (p.y < G.getY() && p.y >= cvR().getY() && p.x >= G.getX()) ? juce::MouseCursor::LeftRightResizeCursor : G.contains(p) && tool == 0 ? juce::MouseCursor::CrosshairCursor : juce::MouseCursor::NormalCursor);
        const int hv = (p.y >= G.getY() && p.y < G.getBottom() && p.x >= cvR().getX()) ? rowAt(p.y) : -1; if (hv != hover) { hover = hv; repaint(); }
    }
    void mouseExit(const juce::MouseEvent&) override { if (hover >= 0) { hover = -1; repaint(); } }
    void mouseDoubleClick(const juce::MouseEvent& e) override { const auto p = e.position; if (! gridR().contains(p)) return; const int i = hitNote(p); if (i >= 0) { pushUndo(); notes.erase(notes.begin() + i); push(); } else if (tool == 1) { addAt(p); dr = {}; } }
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (bpmE.getBounds().toFloat().contains(e.position)) { if (! proc.rollSync.load()) setBpm(proc.rollBpm.load() + (w.deltaY > 0 ? 1 : -1) * (e.mods.isShiftDown() ? 10 : 1)); return; }
        if (! cvR().contains(e.position)) return; const int L = len();
        if (e.mods.isCtrlDown() || e.mods.isCommandDown()) { zoom(w.deltaY < 0 ? 1.25 : .8, xt(e.position.x)); return; }
        if (e.mods.isShiftDown() || std::abs(w.deltaX) > std::abs(w.deltaY)) { const float d = e.mods.isShiftDown() ? w.deltaY : w.deltaX; vx = juce::jlimit(0.0, L - vspan, vx + (d < 0 ? 1 : -1) * vspan / 8); repaint(); return; }
        if (e.mods.isAltDown()) { rowPx = juce::jlimit(7, 24, rowPx + (w.deltaY > 0 ? 1 : -1)); repaint(); return; }
        const auto all = rowsAll(); int i = 0; while (i < (int) all.size() - 1 && all[(size_t) i] > top) ++i; top = all[(size_t) juce::jlimit(0, juce::jmax(0, (int) all.size() - rows), i + (w.deltaY > 0 ? -2 : 2))]; repaint();
    }
    // ---- keys (while the roll has the focus: click it)
    bool keyPressed(const juce::KeyPress& k) override
    {
        const auto m = k.getModifiers(); const bool c = m.isCommandDown() || m.isCtrlDown(); const int kc = k.getKeyCode(); const auto ch = juce::CharacterFunctions::toLowerCase(k.getTextCharacter());
        auto is = [&](char x) { return ch == x || kc == x || kc == juce::CharacterFunctions::toUpperCase((juce::juce_wchar) x); };
        if (c && is('z')) { if (m.isShiftDown()) redo(); else undo(); } else if (c && is('y')) redo(); else if (c && is('a')) selAll(true); else if (c && is('c')) copy(); else if (c && is('x')) { if (copy()) del(); } else if (c && is('v')) paste(); else if (c && is('d')) { if (copy()) paste(); }
        else if (kc == juce::KeyPress::deleteKey || kc == juce::KeyPress::backspaceKey) del(); else if (kc == juce::KeyPress::escapeKey) selAll(false);
        else if (kc == juce::KeyPress::upKey || kc == juce::KeyPress::downKey) { const int d = kc == juce::KeyPress::upKey ? 1 : -1; if (c) velBy(d * 10); else transpose(d, m.isShiftDown()); }
        else if (kc == juce::KeyPress::leftKey || kc == juce::KeyPress::rightKey) { const int d = (kc == juce::KeyPress::rightKey ? 1 : -1) * snap; if (m.isShiftDown()) lenBy(d); else nudge(d); }
        else if (! c && is('q')) quantize(); else if (! c && is('l')) legato(); else if (! c && is('h')) humanize(); else if (! c && is('b')) { tool = 1 - tool; repaint(); } else if (kc == juce::KeyPress::spaceKey) play();
        else return false;
        repaint(); return true;
    }

    juce::String getTooltip() override
    {
        const auto p = getMouseXYRelative().toFloat(); juce::String l; bool any = false; for (int i = (int) hits.size() - 1; i >= 0; --i) if (hits[(size_t) i].r.contains(p)) { l = hits[(size_t) i].label; any = true; break; }
        if (! any) { if (cvR().contains(p)) return "Draw: click to add a note (length = the last one you set). Drag a note to move it (Alt: no grid; Alt at the start: copy), drag its edges to change start or length. Shift click or Shift drag a box to select. Right click or right drag deletes. Ruler: click to set the paste point, drag to scroll. Wheel: pitch; Ctrl wheel: zoom; Shift wheel: scroll; Alt wheel: row height. Keys: Ctrl+Z, C, X, V, D, A, Delete, arrows (Shift: octave or length), Q, L, H, B, Space."; return {}; }
        if (l == "Play" || l == "Pause") return "Plays the notes on the sound (Space). With Sync on, the roll also starts and stops with your DAW.";
        if (l == "DAW") return "The DAW is playing: the roll follows its bars and beats (Sync is on).";
        if (l == "slot") return "Pattern slots A to H: 8 patterns in one roll. Click one to edit it; while playing it starts at the next bar. Filled slots are bright. Chain plays the filled slots one after the other (a little song).";
        if (l == "Chain") return "Plays the filled slots A to H one after the other, each once, then starts again.";
        if (l == "MIDI out") return "Sends the notes of the roll and of the arp (and the roll mod wheel, pitch bend and aftertouch) out of the plugin to your DAW, to record them or to play another instrument. Turn on the MIDI output of this track in your DAW.";
        if (l == "Drag MIDI") return "Press and drag this onto a track in your DAW (or onto the desktop) to drop the slot shown as a .mid clip.";
        for (auto* n : LNAME) if (l == n) return "What the bottom lane shows and edits: note velocity, or an automation lane drawn over time. Mod wheel, pitch bend and aftertouch play into the synth (and out with MIDI out); Lane A and B are modulation sources (Roll lane A and B). Click and drag to draw, right click to delete a point.";
        if (l == "Stop") return "Stops and goes back to the start."; if (l == "Loop") return "Repeat the roll. Off: it plays once.";
        if (l == "Sync") return "Sync to the host: the roll uses the DAW tempo, and while the DAW plays, the roll plays with it, locked to its bars and beats. Off: its own tempo and its own Play button.";
        if (l == "1" || l == "2" || l == "4" || l == "8") return "Length of the roll in bars (4/4). Notes after the end are removed (Undo brings them back).";
        if (l == "Draw" || l == "Select") return "Draw: click an empty spot to add a note. Select: drag a box to select, double click to add a note. B switches. Shift drag always draws a box.";
        if (l == "Undo") return "Undo the last change in the roll (Ctrl+Z)."; if (l == "Redo") return "Redo (Ctrl+Shift+Z or Ctrl+Y).";
        if (l == "Edit...") return "Edit the selected notes (or all notes when none is selected). The shortcut is shown after each name.";
        if (l == "Quantize") return "Moves the selected notes (or all) onto the Snap grid (Q).";
        if (l == "Import MIDI") return "Load a .mid file into the roll (drums on channel 10 are skipped, at most 8 bars)."; if (l == "Export MIDI") return "Save the roll as a .mid file for your DAW."; if (l == "Clear") return "Remove all notes (Undo brings them back).";
        if (l == "Scale") return "Scale mode: rows in the key and scale are lit, the root rows are marked, and new or moved notes land on scale notes. Arrow keys step through the scale.";
        if (l == "Keep playing") return "Keep playing: new MIDI (a pattern, an import, Generate, Clear) replaces the notes while the roll keeps playing in time. Off: loading new MIDI stops the roll.";
        if (l == "Follow") return "Follow: when you change the key or the scale, the notes move with it (by scale step, all slots), so you can browse keys and scales and hear the same melody in each. Notes outside the scale stay outside. Undo, or pick the old key, to go back.";
        if (l == "Find key") return "Reads the notes and sets the key and scale they fit best (also done when you import a MIDI file or load a pattern).";
        if (l == "Fold") return "Show only the rows of the scale (turns Scale on)."; if (l == "-" || l == "+") return "Zoom in time (Ctrl + mouse wheel). Shift + wheel or drag the ruler to scroll."; if (l == "Fit") return "Show the whole roll and centre the notes.";
        if (l == "Pattern library...") return "Load a ready made pattern: generic melody grids and the SupurrSaw patterns (chords, riffs, basslines). The roll tempo follows the pattern.";
        if (l == "Generate") return "Writes a new 8 bar uplifting trance melody (the JPurrr-8000 generator) in the key and scale on the left. Same seed, key, scale and style give the same notes.";
        for (auto* n : NN) if (l == n) return "Key (root note) of the scale. The generator writes in this key too.";
        for (auto& sc : SC) if (l == sc.name) return "Scale. The generator writes major for major scales, minor for the others, either for Chromatic.";
        for (auto* n : snapN) if (l == n) return "Grid for drawing, moving and quantizing notes. Hold Alt while dragging to move freely.";
        return "Rhythm family of the generated melody.";
    }
    void focusGained(FocusChangeType) override { repaint(); }
    void focusLost(FocusChangeType) override { repaint(); }
};
