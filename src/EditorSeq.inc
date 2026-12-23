// ================================================================= ARP page: step sequencer (same as the STEP SEQUENCER panel of the mockup, ui3.js)
// Up to 64 steps shown 16 at a time (pages); rows: on, velocity, semitones, ratchet and one of 4 lanes (values 0..1, modulation sources Seq lane 1 to 4).
struct Ed::SeqPanel : public juce::Component, public juce::TooltipClient, private juce::Timer
{
    Ed& ed; WhiskerwaveProcessor& proc; int page = 0, lane = 0, lastPlay = -2, lastQ = -2;
    struct Hit { juce::Rectangle<float> r; std::function<void()> fn; juce::String tip; }; std::vector<Hit> hits;
    struct Drag { int row = -1, i = -1; float y = 0; double v = 0; } dr;
    static constexpr float X0 = 10.6f, Y0 = 229.1f; // the panel's place in the window (mockup units)
    explicit SeqPanel(Ed& e) : ed(e), proc(e.proc) { setBounds(11, 229, (int) kW - 22, 240); startTimerHz(30); }
    static juce::Rectangle<float> R(float x, float y, float w, float h) { return { x - X0, y - Y0, w, h }; }
    juce::Rectangle<float> cell(int row, int i) const { const float st = 88.667f + kMore / 16; return R(97.1f + i * st, 286.1f + row * 35.8f, st - 3.2f, 31.7f); }
    static constexpr float kMore = (float) ((int) kW - 22 - 1512); /* wider than the first design by this much */
    ArpSeq& Q() { return proc.seq; }
    void commit() { proc.commitShapes(); repaint(); }
    void timerCallback() override { if (! isVisible()) return; const int p = proc.seqStepUi.load(), q = proc.laneStepUi.load(); if (p != lastPlay || q != lastQ) { lastPlay = p; lastQ = q; repaint(); } }
    void seg(juce::Graphics& g, const std::vector<std::pair<juce::String, juce::Rectangle<float>>>& items, int on, std::function<bool(int)> dim, std::function<void(int)> fn, const juce::String& tip)
    {
        for (int i = 0; i < (int) items.size(); ++i) { const auto r = items[(size_t) i].second; paintBox(g, r, i == on ? cSelBg : cBtn, i == on ? cLilac : cLine, 0); paintText(g, items[(size_t) i].first, r, (i == on ? cMist : cDim).withAlpha(dim(i) ? .45f : 1.f), font(10.5f)); hits.push_back({ r, [fn, i] { fn(i); }, tip }); }
    }
    void button(juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, std::function<void()> fn, const juce::String& tip) { paintBox(g, r, cBtn, cLine, 4); paintText(g, t, r, cText, font(10.5f)); hits.push_back({ r, fn, tip }); }
    void forSteps(std::function<void(ArpSeq&, int)> fn) { auto& q = Q(); for (int j = 0; j < q.len; ++j) fn(q, j); commit(); }
    void paint(juce::Graphics& g) override
    {
        hits.clear(); auto& q = Q(); paintBox(g, getLocalBounds().toFloat(), cPanel, cLine, 7);
        paintText(g, "STEP SEQUENCER", R(20.1f, 236.4f, 300, 17), cText, font(13, 700, false, 1.f), juce::Justification::centredLeft);
        paintText(g, "STEPS", R(20.1f, 263.4f, 34, 12.7f), cDim, font(9.5f, 600, false, .1f), juce::Justification::centredLeft);
        paintText(g, "PAGE", R(215, 263.4f, 30, 12.7f), cDim, font(9.5f, 600, false, .1f), juce::Justification::centredLeft);
        paintText(g, "LANE", R(394.5f, 263.4f, 30, 12.7f), cDim, font(9.5f, 600, false, .1f), juce::Justification::centredLeft);
        static const int LENS[7] = { 4, 8, 12, 16, 32, 48, 64 }; static const float LX[8] = { 54, 73.2f, 92.2f, 114.5f, 136.8f, 160.9f, 185.4f, 208.8f };
        { std::vector<std::pair<juce::String, juce::Rectangle<float>>> it; int on = -1; for (int i = 0; i < 7; ++i) { it.push_back({ juce::String(LENS[i]), R(LX[i], 259.7f, LX[i + 1] - LX[i], 20.1f) }); if (LENS[i] == q.len) on = i; }
          seg(g, it, on, [](int) { return false; }, [this](int i) { Q().len = LENS[i]; if (page * 16 >= Q().len) page = 0; commit(); }, "Pattern length in steps (up to 64; 16 are shown at a time, pick the page on the right)."); }
        { static const float PX[5] = { 244.8f, 274.5f, 310.7f, 349.5f, 387.5f }; static const char* PN[4] = { "1-16", "17-32", "33-48", "49-64" }; std::vector<std::pair<juce::String, juce::Rectangle<float>>> it; for (int i = 0; i < 4; ++i) it.push_back({ PN[i], R(PX[i], 259.7f, PX[i + 1] - PX[i], 20.1f) });
          seg(g, it, page, [this](int i) { return i * 16 >= Q().len; }, [this](int i) { page = i; repaint(); }, "Which 16 steps are shown."); }
        { static const float NX[5] = { 424.4f, 441.6f, 460.4f, 479.3f, 497.5f }; std::vector<std::pair<juce::String, juce::Rectangle<float>>> it; for (int i = 0; i < 4; ++i) it.push_back({ juce::String(i + 1), R(NX[i], 259.7f, NX[i + 1] - NX[i], 20.1f) });
          seg(g, it, lane, [](int) { return false; }, [this](int i) { lane = i; repaint(); }, "Which lane the bottom row shows. The 4 lanes are modulation sources (Seq lane 1 to 4): one value per step, moving with the tempo at the arp rate, even when the arp is off."); }
        auto& r = juce::Random::getSystemRandom();
        button(g, "Random", R(kMore + 1228.6f, 260.7f, 46.9f, 17.9f), [this, &r] { forSteps([&r](ArpSeq& s, int j) { s.on[j] = r.nextFloat() < .8f ? 1 : 0; s.vel[j] = .5 + .5 * r.nextFloat(); s.semi[j] = r.nextFloat() < .3f ? (double) std::array<int, 5> { -12, -5, 0, 7, 12 }[(size_t) r.nextInt(5)] : 0.0; s.rat[j] = r.nextFloat() < .15f ? 2 : 1; }); }, "Fill the steps with a random pattern (on, velocity, semitones, ratchets).");
        button(g, "Random lane", R(kMore + 1281.8f, 260.7f, 65.8f, 17.9f), [this, &r] { const int l = lane; forSteps([&r, l](ArpSeq& s, int j) { s.lane[l][j] = std::round(r.nextFloat() * 100) / 100.0; }); }, "Random values on the lane shown.");
        button(g, "Clear lane", R(kMore + 1353.9f, 260.7f, 53.8f, 17.9f), [this] { const int l = lane; forSteps([l](ArpSeq& s, int j) { s.lane[l][j] = 0; }); }, "All values of the lane shown back to 0.");
        button(g, "Copy page", R(kMore + 1414.1f, 260.7f, 55.5f, 17.9f), [this] { auto& s = Q(); for (int p2 = 0; p2 < 4; ++p2) if (p2 != page) for (int i = 0; i < 16; ++i) { const int a = page * 16 + i, b = p2 * 16 + i; s.on[b] = s.on[a]; s.vel[b] = s.vel[a]; s.semi[b] = s.semi[a]; s.rat[b] = s.rat[a]; for (auto& l : s.lane) l[b] = l[a]; } commit(); }, "Copies the steps of this page onto the other pages (handy before making a 32 or 64 step variation).");
        button(g, "Reset", R(kMore + 1475.9f, 260.7f, 36.7f, 17.9f), [this] { Q() = ArpSeq(); commit(); }, "Back to a plain pattern (lanes cleared).");
        static const char* RN[5] = { "ON", "VELOCITY", "SEMITONES", "RATCHET", "LANE" }; const int play = proc.seqStepUi.load(), qs = proc.laneStepUi.load();
        for (int row = 0; row < 5; ++row)
        {
            paintText(g, row == 4 ? juce::String("LANE ") + juce::String(lane + 1) : juce::String(RN[row]), R(20.1f, 295.6f + row * 35.8f, 74, 12.7f), cDim, font(9.5f, 600, false, .1f), juce::Justification::centredLeft);
            for (int i = 0; i < 16; ++i)
            {
                const int j = page * 16 + i; const auto c = cell(row, i); const float al = j < q.len ? 1.f : .35f; const bool pl = row == 4 ? j == qs : j == play;
                const double v = row == 0 ? q.on[j] : row == 1 ? q.vel[j] : row == 2 ? q.semi[j] : row == 3 ? q.rat[j] : q.lane[lane][j];
                g.setColour((row == 0 && v >= .5 ? (pl ? cGold : cAcc) : cDisp).withMultipliedAlpha(al)); g.fillRoundedRectangle(c, 4); g.setColour((pl ? cPurple : cLine).withMultipliedAlpha(al)); g.drawRoundedRectangle(c.reduced(.5f), 4, 1);
                juce::String t; const juce::Colour fc = (row == 4 ? cGold : juce::Colour(0xff8a2be2)).withMultipliedAlpha(.8f * al);
                if (row == 0) t = juce::String(j + 1);
                else if (row == 1 || row == 4) { g.setColour(fc); g.fillRoundedRectangle(c.reduced(1).withTrimmedTop((c.getHeight() - 2) * (float) (1 - v)), 3); t = row == 1 ? juce::String((int) std::lround(v * 127)) : juce::String((int) std::lround(v * 100)) + "%"; }
                else if (row == 2) { const float hh = (float) (std::abs(v) / 12.0) * c.getHeight() / 2; g.setColour(fc); if (hh > .5f) g.fillRect(c.getX() + 1, v >= 0 ? c.getCentreY() - hh : c.getCentreY(), c.getWidth() - 2, hh); t = (v > 0 ? "+" : "") + juce::String((int) v); }
                else { g.setColour(fc); g.fillRoundedRectangle(c.reduced(1).withTrimmedTop((c.getHeight() - 2) * (float) (1 - v / 4)), 3); t = juce::String((int) v) + "x"; }
                paintText(g, t, c.withHeight(14).translated(0, 1), juce::Colours::white.withAlpha((row == 0 ? .55f : 1.f) * al), font(10, 400, true));
            }
        }
    }
    int hitCell(juce::Point<float> p, int& row) const { for (row = 0; row < 5; ++row) for (int i = 0; i < 16; ++i) if (cell(row, i).contains(p)) return i; row = -1; return -1; }
    void mouseDown(const juce::MouseEvent& e) override
    {
        for (int k = (int) hits.size() - 1; k >= 0; --k) if (hits[(size_t) k].r.contains(e.position)) { auto fn = hits[(size_t) k].fn; if (fn) fn(); return; }
        int row; const int i = hitCell(e.position, row); if (i < 0) return; auto& q = Q(); const int j = page * 16 + i;
        dr = { row, j, e.position.y, row == 0 ? q.on[j] : row == 1 ? q.vel[j] : row == 2 ? q.semi[j] : row == 3 ? q.rat[j] : q.lane[lane][j] };
        if (row == 0) { q.on[j] = q.on[j] >= .5 ? 0 : 1; commit(); dr.row = -1; }
    }
    void mouseDrag(const juce::MouseEvent& e) override
    {   // same feel as the mockup: drag up and down (60 px = full range for velocity and lanes)
        if (dr.row < 1) return; auto& q = Q(); const double d = dr.y - e.position.y; const int j = dr.i;
        if (dr.row == 1) q.vel[j] = juce::jlimit(0.0, 1.0, dr.v + d / 60); else if (dr.row == 4) q.lane[lane][j] = juce::jlimit(0.0, 1.0, std::round((dr.v + d / 60) * 100) / 100);
        else if (dr.row == 2) q.semi[j] = juce::jlimit(-12.0, 12.0, std::round(dr.v + d / 6)); else q.rat[j] = juce::jlimit(1.0, 4.0, std::round(dr.v + d / 20));
        commit();
    }
    void mouseUp(const juce::MouseEvent&) override { dr = {}; }
    juce::String getTooltip() override
    {
        const auto p = getMouseXYRelative().toFloat(); for (int k = (int) hits.size() - 1; k >= 0; --k) if (hits[(size_t) k].r.contains(p)) return hits[(size_t) k].tip;
        int row; if (hitCell(p, row) < 0) return {};
        static const char* T[5] = { "On of the step. Click to toggle.", "Velocity of the step. Drag up and down.", "Semitones of the step. Drag up and down: -12 to +12 semitones.", "Ratchet of the step. Drag up and down: 1 to 4 repeats.", "Lane value of the step. Drag up and down: the value (0 to 100%) of this lane on this step. Drag a lane source (Seq lane 1 to 4, Matrix page) onto any knob to use it." };
        return T[row];
    }
};
