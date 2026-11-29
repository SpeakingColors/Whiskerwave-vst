// ================================================================= ARP piano roll (same as rollPanel() in the mockup, ui_roll.js)
// 24 ticks per beat, 4/4, 1 to 8 bars. The processor plays the notes sample-timed at the Tempo of the ARP page.
struct Ed::RollPanel : public juce::Component, private juce::Timer
{
    using Note = WhiskerwaveProcessor::RollNote;
    Ed& ed; WhiskerwaveProcessor& proc; std::vector<Note> notes; int bars = 2, snap = 6, top = 84, sel = -1, key = 0, mode = 0, style = 0, seed = 1; static constexpr int rows = 26;
    juce::String name, status; juce::var lib; juce::TextEditor seedE; std::unique_ptr<juce::FileChooser> fc; bool wasOn = false;
    struct Hit { juce::Rectangle<float> r; std::function<void()> fn; }; std::vector<Hit> hits;
    struct Drag { int k = 0, i = -1; float x0 = 0, y0 = 0; int t0 = 0, d0 = 0, n0 = 0; } dr; // k: 0 none, 1 move, 2 size, 3 velocity
    static constexpr int KW = 40, RH = 14, VH = 38;
    static inline const int snapV[6] = { 24, 12, 6, 3, 4, 8 }; static inline const char* snapN[6] = { "1/4", "1/8", "1/16", "1/32", "1/16 triplet", "1/8 triplet" };

    explicit RollPanel(Ed& e) : ed(e), proc(e.proc)
    {
        setBounds(11, 530, 1512, 264); lib = juce::JSON::parse(juce::String::fromUTF8(WhiskerBinary::rolllib_json, (size_t) WhiskerBinary::rolllib_jsonSize));
        seedE.setFont(font(12)); seedE.setColour(juce::TextEditor::backgroundColourId, cDisp); seedE.setColour(juce::TextEditor::textColourId, cText); seedE.setColour(juce::TextEditor::outlineColourId, cLine); seedE.setColour(juce::TextEditor::focusedOutlineColourId, cAcc);
        seedE.setInputRestrictions(8, "0123456789"); seedE.setText("1", false); seedE.setIndents(6, 0); seedE.onReturnKey = [this] { generate(juce::jlimit(1, 16777215, seedE.getText().getIntValue())); }; addAndMakeVisible(seedE); seedE.setBounds(1030, 8, 74, 24);
        notes.clear(); startTimerHz(30);
    }
    void say(const juce::String& s) { status = s; repaint(); juce::Component::SafePointer<RollPanel> self(this); juce::Timer::callAfterDelay(3500, [self, s] { if (self != nullptr && self->status == s) { self->status = {}; self->repaint(); } }); }
    int len() const { return bars * 96; }
    void push() { proc.setRoll(notes, bars); }
    void fit() { if (notes.empty()) { top = 84; return; } int lo = 127, hi = 0; for (auto& n : notes) { lo = juce::jmin(lo, n.n); hi = juce::jmax(hi, n.n); } top = juce::jlimit(rows, 127, (lo + hi) / 2 + rows / 2); }
    void setAll(std::vector<Note> n, int b, const juce::String& nm) { stop(); notes = std::move(n); bars = juce::jlimit(1, 8, b); name = nm; sel = -1; fit(); push(); repaint(); }
    void stop() { proc.rollOn.store(false); }
    void play() { if (proc.rollOn.load()) { stop(); return; } if (notes.empty()) { say("The roll is empty. Draw notes, pick a pattern, or press Generate"); return; } push(); proc.rollOn.store(true); }
    void setBpm(double b) { const int j = pidx("bpm"); if (j < 0) return; if (auto* p = dynamic_cast<juce::RangedAudioParameter*>(proc.apvts.getParameter(kParams[j].id))) p->setValueNotifyingHost(p->convertTo0to1((float) juce::jlimit(40.0, 300.0, b))); }
    void timerCallback() override { if (! isVisible()) return; const bool on = proc.rollOn.load(); if (on || wasOn) repaint(); wasOn = on; }
    // ---- library, generator
    void loadPattern(int g, int i)
    {
        const auto it = lib["groups"][g]["items"][i]; const auto f = it[3]; std::vector<Note> v; if (auto* a = f.getArray()) for (int k = 0; k + 3 < a->size(); k += 4) v.push_back({ (int) a->getReference(k), (int) a->getReference(k + 1), (int) a->getReference(k + 2), (int) a->getReference(k + 3) });
        setAll(v, (int) it[2], it[0].toString()); setBpm((int) it[1]); say("Loaded " + it[0].toString() + " at " + juce::String((int) it[1]) + " BPM");
    }
    void generate(int s)
    {
        if (s <= 0) s = 1 + juce::Random::getSystemRandom().nextInt(16777214); seed = s; seedE.setText(juce::String(s), false); const auto g = jpurrr::melodyGenerate(s, key, mode, style);
        if (! g.ok) { say("No melody this time, try again"); return; }
        std::vector<Note> v; for (int i = 0; i < g.n; ++i) v.push_back({ (int) std::lround(g.ev[i].beat * 24), juce::jmax(1, (int) std::lround(g.ev[i].len * 24)), (int) g.ev[i].note, (int) g.ev[i].vel });
        setAll(v, (int) std::ceil(g.beats / 4.0), g.name); setBpm(g.bpm); say(g.name);
    }
    // ---- MIDI files
    void exportMidi()
    {
        const juce::String nm = name.isEmpty() ? juce::String("whiskerwave-roll") : name; fc = std::make_unique<juce::FileChooser>("Export MIDI", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(juce::File::createLegalFileName(nm) + ".mid"), "*.mid");
        juce::Component::SafePointer<RollPanel> self(this); fc->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [self](const juce::FileChooser& f)
        {
            if (self == nullptr || f.getResult() == juce::File()) return; auto& P = *self; juce::MidiMessageSequence sq; const int bpm = juce::jmax(20, (int) std::lround(P.proc.paramValue(pidx("bpm"))));
            sq.addEvent(juce::MidiMessage::tempoMetaEvent(60000000 / bpm), 0); sq.addEvent(juce::MidiMessage::timeSignatureMetaEvent(4, 4), 0);
            for (auto& n : P.notes) { const double a = n.t * 20.0, e = juce::jmin((double) P.len() * 20.0, a + juce::jmax(1, n.d) * 20.0); sq.addEvent(juce::MidiMessage::noteOn(1, juce::jlimit(0, 127, n.n), (juce::uint8) juce::jlimit(1, 127, n.v)), a); sq.addEvent(juce::MidiMessage::noteOff(1, juce::jlimit(0, 127, n.n)), juce::jmax(a + 1, e)); }
            sq.updateMatchedPairs(); juce::MidiFile mf; mf.setTicksPerQuarterNote(480); mf.addTrack(sq); auto file = f.getResult().withFileExtension("mid"); file.deleteFile(); juce::FileOutputStream os(file);
            if (os.openedOk() && mf.writeTo(os)) P.say("Exported " + file.getFileName()); else P.say("Could not write the file");
        });
    }
    void importMidi()
    {
        fc = std::make_unique<juce::FileChooser>("Import MIDI", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.mid;*.midi"); juce::Component::SafePointer<RollPanel> self(this);
        fc->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [self](const juce::FileChooser& f)
        {
            if (self == nullptr || f.getResult() == juce::File()) return; auto& P = *self; juce::FileInputStream is(f.getResult()); juce::MidiFile mf; if (! is.openedOk() || ! mf.readFrom(is) || mf.getTimeFormat() <= 0) { P.say("That is not a standard MIDI file"); return; }
            const double ppq = mf.getTimeFormat(); std::vector<Note> v; double bpm = 0; int end = 0;
            for (int t = 0; t < mf.getNumTracks(); ++t)
            {
                auto sq = *mf.getTrack(t); sq.updateMatchedPairs();
                for (int i = 0; i < sq.getNumEvents(); ++i)
                {
                    auto* e = sq.getEventPointer(i); const auto& m = e->message;
                    if (m.isTempoMetaEvent() && bpm <= 0) bpm = 60.0 / m.getTempoSecondsPerQuarterNote();
                    if (m.isNoteOn() && m.getChannel() != 10 && e->noteOffObject != nullptr) { const int a = (int) std::lround(m.getTimeStamp() * 24.0 / ppq), d = juce::jmax(1, (int) std::lround((e->noteOffObject->message.getTimeStamp() - m.getTimeStamp()) * 24.0 / ppq)); v.push_back({ a, d, m.getNoteNumber(), juce::jmax(1, (int) m.getVelocity()) }); end = juce::jmax(end, a + d); }
                }
            }
            if (v.empty()) { P.say("No notes found in that file (drums on channel 10 are skipped)"); return; }
            const int nb = juce::jmax(1, (end + 95) / 96), cut = juce::jmin(8, nb); v.erase(std::remove_if(v.begin(), v.end(), [cut](const Note& n) { return n.t >= cut * 96; }), v.end());
            P.setAll(v, cut, f.getResult().getFileNameWithoutExtension()); if (bpm > 0) P.setBpm(std::round(bpm)); P.say("Loaded " + juce::String((int) v.size()) + " notes" + (nb > 8 ? " (first 8 bars)" : ""));
        });
    }
    // ---- geometry
    juce::Rectangle<float> cvR() const { return rc(9, 40, getWidth() - 18.f, getHeight() - 48.f); }
    juce::Rectangle<float> gridR() const { const auto c = cvR(); return rc(c.getX() + KW, c.getY() + RH, c.getWidth() - KW - 6, c.getHeight() - RH - VH - 4); }
    juce::Rectangle<float> velR() const { const auto c = cvR(); return rc(c.getX() + KW, c.getBottom() - VH + 4, c.getWidth() - KW - 6, VH - 4); }
    float tx(int t) const { const auto g = gridR(); return g.getX() + (float) t / (float) len() * g.getWidth(); }
    float xt(float x) const { const auto g = gridR(); return (x - g.getX()) / g.getWidth() * (float) len(); }
    float ny(int n) const { const auto g = gridR(); return g.getY() + (top - n) * g.getHeight() / rows; }
    float rowH() const { return gridR().getHeight() / rows; }
    int hitNote(juce::Point<float> p) const { for (int i = (int) notes.size() - 1; i >= 0; --i) { const auto& n = notes[(size_t) i]; const float x = tx(n.t), w = juce::jmax(3.f, tx(n.t + n.d) - x), y = ny(n.n); if (p.x >= x && p.x <= x + w && p.y >= y && p.y <= y + rowH()) return i; } return -1; }
    // ---- painting
    float btn(juce::Graphics& g, const juce::String& t, float x, float y, bool on, std::function<void()> fn, bool arrow = false)
    {
        const float w = PresetBrowserTw(t) + (arrow ? 30 : 22); const auto r = rc(x, y, w, 24); paintBox(g, r, on ? cSelBg : cBtn, on ? cLilac : cLine); paintText(g, t, arrow ? r.withTrimmedRight(14) : r, on ? cMist : cText, font(11.5f));
        if (arrow) paintText(g, juce::String(juce::CharPointer_UTF8("\xe2\x96\xbe")), rc(r.getRight() - 16, y, 14, 24), cDim, font(10)); hits.push_back({ r, fn }); return x + w + 6;
    }
    static float PresetBrowserTw(const juce::String& s) { juce::GlyphArrangement ga; ga.addLineOfText(font(11.5f), s, 0, 0); return ga.getBoundingBox(0, -1, true).getWidth(); }
    void menu(juce::PopupMenu m, std::function<void(int)> done) { juce::Component::SafePointer<RollPanel> self(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [self, done](int r) { if (self != nullptr && r > 0) done(r); }); }
    void paint(juce::Graphics& g) override
    {
        hits.clear(); paintBox(g, getLocalBounds().toFloat(), cPanel, cLine, 7); const bool playing = proc.rollOn.load();
        paintText(g, "PIANO ROLL", rc(10, 8, 90, 24), cText, font(13, 700, false, 1.f), juce::Justification::centredLeft); float x = 106;
        x = btn(g, playing ? "Pause" : "Play", x, 8, true, [this] { play(); }); x = btn(g, "Stop", x, 8, false, [this] { stop(); }); x = btn(g, "Loop", x, 8, proc.rollLoop.load(), [this] { proc.rollLoop.store(! proc.rollLoop.load()); repaint(); });
        paintText(g, "BARS", rc(x, 8, 34, 24), cDim, font(10, 600, false, 1.f)); x += 36; for (int b : { 1, 2, 4, 8 }) x = btn(g, juce::String(b), x - 2, 8, bars == b, [this, b] { bars = b; notes.erase(std::remove_if(notes.begin(), notes.end(), [b](const Note& n) { return n.t >= b * 96; }), notes.end()); push(); repaint(); }) - 2;
        paintText(g, "SNAP", rc(x + 4, 8, 34, 24), cDim, font(10, 600, false, 1.f)); x += 40; int si = 0; for (int i = 0; i < 6; ++i) if (snapV[i] == snap) si = i;
        x = btn(g, snapN[si], x, 8, false, [this] { juce::PopupMenu m; for (int i = 0; i < 6; ++i) m.addItem(i + 1, snapN[i], true, snapV[i] == snap); menu(m, [this](int r) { snap = snapV[r - 1]; repaint(); }); }, true);
        x = btn(g, "Pattern library...", x, 8, false, [this] { juce::PopupMenu m; const auto gs = lib["groups"]; for (int gi = 0; gi < gs.size(); ++gi) { juce::PopupMenu sub; const auto its = gs[gi]["items"]; for (int i = 0; i < its.size(); ++i) sub.addItem(gi * 1000 + i + 1, its[i][0].toString()); m.addSubMenu(gs[gi]["name"].toString(), sub); } menu(m, [this](int r) { loadPattern((r - 1) / 1000, (r - 1) % 1000); }); }, true);
        // right group, drawn from the left at a fixed place so the seed field lines up
        paintText(g, "GENERATE", rc(748, 8, 62, 24), cDim, font(10, 600, false, 1.f), juce::Justification::centredRight); static const char* kn[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        float gx = 816; gx = btn(g, kn[key], gx, 8, false, [this] { juce::PopupMenu m; for (int i = 0; i < 12; ++i) m.addItem(i + 1, kn[i], true, i == key); menu(m, [this](int r) { key = r - 1; repaint(); }); }, true);
        gx = btn(g, juce::StringArray { "Minor", "Major", "Either" }[mode], gx, 8, false, [this] { juce::PopupMenu m; const char* nn[] = { "Minor", "Major", "Either" }; for (int i = 0; i < 3; ++i) m.addItem(i + 1, nn[i], true, i == mode); menu(m, [this](int r) { mode = r - 1; repaint(); }); }, true);
        gx = btn(g, jpurrr::melodyStyleName(style), gx, 8, false, [this] { juce::PopupMenu m; for (int i = 0; i < 6; ++i) m.addItem(i + 1, jpurrr::melodyStyleName(i), true, i == style); menu(m, [this](int r) { style = r - 1; repaint(); }); }, true);
        seedE.setTopLeftPosition((int) gx + 2, 8); gx += 80; gx = btn(g, "Generate", gx, 8, true, [this] { generate(0); });
        float rx = 1512 - 10; auto rb = [&](const juce::String& t, std::function<void()> fn) { const float w = PresetBrowserTw(t) + 22; rx -= w; btn(g, t, rx, 8, false, fn); rx -= 6; };
        rb("Clear", [this] { setAll({}, bars, {}); }); rb("Export MIDI", [this] { exportMidi(); }); rb("Import MIDI", [this] { importMidi(); });
        if (status.isNotEmpty()) paintText(g, status, rc(gx + 6, 8, rx - gx - 12, 24), cAcc, font(11), juce::Justification::centredRight);
        // canvas
        const auto G = gridR(); const auto C = cvR(); paintBox(g, G, cDisp, cDisp, 0); const float rh = rowH();
        for (int n = top; n > top - rows; --n) { const float y = ny(n); const int pc = ((n % 12) + 12) % 12; const bool blk = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
            g.setColour(juce::Colours::white.withAlpha(blk ? .035f : .075f)); g.fillRect(G.getX(), y, G.getWidth(), rh); if (pc == 0) { g.setColour(juce::Colours::white.withAlpha(.14f)); g.fillRect(G.getX(), y + rh - 1, G.getWidth(), 1.f); }
            g.setColour(blk ? juce::Colour(0xff15161a) : juce::Colour(0xffd9dbe2)); g.fillRect(C.getX(), y, KW - 2.f, rh - .5f); if (pc == 0) paintText(g, "C" + juce::String(n / 12 - 1), rc(C.getX() + 2, y, KW - 6, rh), juce::Colour(0xff15161a), font(9), juce::Justification::centredLeft); }
        for (int t = 0; t <= len(); t += juce::jmax(3, snap)) { const float xx = std::round(tx(t)) + .5f; g.setColour(juce::Colours::white.withAlpha(t % 96 == 0 ? .35f : t % 24 == 0 ? .16f : .05f)); g.fillRect(xx, G.getY(), 1.f, G.getHeight()); }
        for (int b = 0; b < bars; ++b) paintText(g, juce::String(b + 1), rc(tx(b * 96) + 4, C.getY(), 30, (float) RH), cDim, font(9.5f), juce::Justification::centredLeft);
        for (int i = 0; i < (int) notes.size(); ++i) { const auto& n = notes[(size_t) i]; if (n.n > top || n.n <= top - rows) continue; const float xx = tx(n.t), w = juce::jmax(3.f, tx(n.t + n.d) - xx - 1); g.setColour((i == sel ? cGold : cAcc).withAlpha(.35f + .65f * n.v / 127.f)); g.fillRect(xx, ny(n.n) + 1, w, rh - 2); }
        const auto V = velR(); paintBox(g, V, cDisp, cLine, 0); paintText(g, "VEL", rc(C.getX() + 2, V.getY(), 36, V.getHeight()), cDim, font(9.5f), juce::Justification::centredLeft);
        for (int i = 0; i < (int) notes.size(); ++i) { const auto& n = notes[(size_t) i]; const float hh = V.getHeight() * n.v / 127.f; g.setColour(i == sel ? cGold : cPurple); g.fillRect(tx(n.t), V.getBottom() - hh, 3.f, hh); }
        if (playing) { const float xx = tx(proc.rollPos.load()); g.setColour(cPink); g.fillRect(xx, G.getY(), 2.f, G.getHeight() + VH); }
    }
    // ---- editing
    void aud(int n) { proc.noteFromUi(n, .8f, true); juce::Timer::callAfterDelay(140, [this, n, s = juce::Component::SafePointer<RollPanel>(this)] { if (s != nullptr) proc.noteFromUi(n, 0.f, false); }); }
    void setVelAt(float x, float y) { const auto V = velR(); int b = -1; float bd = 1e9f; for (int i = 0; i < (int) notes.size(); ++i) { const float d = std::abs(tx(notes[(size_t) i].t) - x); if (d < bd) { bd = d; b = i; } } if (b >= 0 && bd < 12) { sel = b; notes[(size_t) b].v = juce::jlimit(1, 127, (int) std::lround((1.f - (y - V.getY()) / V.getHeight()) * 127.f)); push(); repaint(); } }
    void mouseDown(const juce::MouseEvent& e) override
    {
        const auto p = e.position; for (int i = (int) hits.size() - 1; i >= 0; --i) if (hits[(size_t) i].r.contains(p)) { auto fn = hits[(size_t) i].fn; if (fn) fn(); return; }
        const auto G = gridR(), V = velR(); dr = {};
        if (p.x >= V.getX() && V.expanded(0, 4).contains(p)) { dr.k = 3; setVelAt(p.x, p.y); return; }
        if (! G.contains(p)) return; const int i = hitNote(p);
        if (e.mods.isPopupMenu()) { if (i >= 0) { notes.erase(notes.begin() + i); sel = -1; push(); repaint(); } return; }
        if (i >= 0) { const auto& n = notes[(size_t) i]; sel = i; dr.k = p.x > tx(n.t + n.d) - 6 ? 2 : 1; dr.i = i; dr.x0 = p.x; dr.y0 = p.y; dr.t0 = n.t; dr.d0 = n.d; dr.n0 = n.n; if (dr.k == 1) aud(n.n); repaint(); return; }
        const int nn = top - (int) std::floor((p.y - G.getY()) / rowH()), t = juce::jlimit(0, len() - 1, (int) std::floor(xt(p.x) / snap) * snap); notes.push_back({ t, snap, nn, 100 }); sel = (int) notes.size() - 1; dr.k = 1; dr.i = sel; dr.x0 = p.x; dr.y0 = p.y; dr.t0 = t; dr.d0 = snap; dr.n0 = nn; aud(nn); push(); repaint();
    }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (dr.k == 0) return; const auto p = e.position; if (dr.k == 3) { setVelAt(p.x, p.y); return; } if (dr.i < 0 || dr.i >= (int) notes.size()) return; auto& n = notes[(size_t) dr.i]; const float dt = xt(p.x) - xt(dr.x0);
        auto sn = [this](float t) { return (int) std::lround(t / snap) * snap; };
        if (dr.k == 2) n.d = juce::jlimit(snap, len() - n.t, sn(dr.d0 + dt)); else { n.t = juce::jlimit(0, len() - n.d, sn(dr.t0 + dt)); const int nn = juce::jlimit(0, 127, dr.n0 - (int) std::lround((p.y - dr.y0) / rowH())); if (nn != n.n) { n.n = nn; aud(nn); } }
        push(); repaint();
    }
    void mouseUp(const juce::MouseEvent&) override { dr = {}; }
    void mouseDoubleClick(const juce::MouseEvent& e) override { const int i = hitNote(e.position); if (i >= 0) { notes.erase(notes.begin() + i); sel = -1; push(); repaint(); } }
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { if (gridR().contains(e.position)) { top = juce::jlimit(rows - 1, 127, top + (w.deltaY > 0 ? 2 : -2)); repaint(); } }
};
