// The Wave Lab page: make your own wavetable for an oscillator (32 frames of 2048 samples) and load a sample for the Sample and Granular
// engines. Same tools and the same maths as the mockup (ui4.js and dsp1.js). Included by PluginEditor.cpp.
namespace {
constexpr int kWN = kTableLen, kWF = kTableFrames;
inline void wlNorm(double* f) { double m = 0; for (int i = 0; i < kWN; ++i) m = std::max(m, std::fabs(f[i])); if (m > 1.0e-9) for (int i = 0; i < kWN; ++i) f[i] /= m; }
inline void wlDc(double* f) { double s = 0; for (int i = 0; i < kWN; ++i) s += f[i]; s /= kWN; for (int i = 0; i < kWN; ++i) f[i] -= s; }
// change the harmonics of one frame: fn gets the harmonic number, its level and its phase
inline void wlSpec(double* f, const std::function<void(int, double&, double&)>& fn, bool norm = true)
{
    std::vector<double> re(f, f + kWN), im((size_t) kWN, 0.0); fftInPlace(re, im, false);
    for (int h = 1; h < kWN / 2; ++h) { double m = std::hypot(re[(size_t) h], im[(size_t) h]), ph = std::atan2(im[(size_t) h], re[(size_t) h]); fn(h, m, ph); re[(size_t) h] = m * std::cos(ph); im[(size_t) h] = m * std::sin(ph); re[(size_t) (kWN - h)] = re[(size_t) h]; im[(size_t) (kWN - h)] = -im[(size_t) h]; }
    re[0] = im[0] = 0; re[(size_t) kWN / 2] = im[(size_t) kWN / 2] = 0; fftInPlace(re, im, true); for (int i = 0; i < kWN; ++i) f[i] = re[(size_t) i]; if (norm) wlNorm(f);
}
inline void wlAdd(double* f, const std::function<double(int)>& fn, int H) { std::fill(f, f + kWN, 0.0); for (int k = 1; k <= H; ++k) { const double a = fn(k); if (a == 0) continue; const double w = kTau * k / kWN; for (int i = 0; i < kWN; ++i) f[i] += a * std::sin(w * i); } }
using WlFrames = std::vector<std::vector<double>>;
// any number of frames to the 32 the plugin plays, blending neighbours
inline std::vector<double> wlTo32(const WlFrames& in)
{
    std::vector<double> out((size_t) kWF * kWN, 0.0); const int n = (int) in.size(); if (n == 0) return out;
    for (int f = 0; f < kWF; ++f) { const double p = n == 1 ? 0.0 : (double) f / (kWF - 1) * (n - 1); const int a = (int) std::floor(p), b = std::min(n - 1, a + 1); const double t = p - a; for (int i = 0; i < kWN; ++i) out[(size_t) f * kWN + (size_t) i] = in[(size_t) a][(size_t) i] * (1 - t) + in[(size_t) b][(size_t) i] * t; }
    return out;
}
inline WlFrames wlTextFrames(const juce::String& text)
{
    WlFrames out; juce::String s = text.toLowerCase().retainCharacters("abcdefghijklmnopqrstuvwxyz"); if (s.isEmpty()) s = "meow";
    for (int q = 0; q < s.length(); ++q)
    {
        const char ch = (char) s[q]; std::vector<double> fr((size_t) kWN); const char* vow = "aeiou"; static const double FORM[5][3] = {{800, 1150, 2900}, {400, 1600, 2700}, {270, 2140, 2950}, {450, 830, 2830}, {325, 700, 2530}};
        if (const char* v = std::strchr(vow, ch)) { const double* F = FORM[v - vow]; wlAdd(fr.data(), [F](int k) { const double f = k * 110.0; double a = 0; const double g[3] = {1, .6, .35}; for (int j = 0; j < 3; ++j) a += g[j] / (1 + std::pow((f - F[j]) / (F[j] * .12 + 60), 2)); return a / k * .9; }, 120); }
        else { const int c = ch - 97; const double fc = 500 + c * 180, bw = 200 + (c % 5) * 120; juce::int64 seed = c * 977 + 13; double ph[200]; for (int k = 0; k < 200; ++k) { seed = (seed * 16807) % 2147483647; ph[k] = (double) seed / 2147483647.0 * kTau; }
            for (int i = 0; i < kWN; ++i) { const double x = (double) i / kWN; double a = 0; for (int k = 1; k < 150; ++k) { const double f = k * 110.0; a += std::sin(kTau * k * x + ph[k]) * std::exp(-std::pow((f - fc) / bw, 2)) / std::sqrt((double) k); } fr[(size_t) i] = a; } }
        wlNorm(fr.data()); wlDc(fr.data()); out.push_back(fr);
    }
    while (out.size() < 4) out.push_back(out.back());
    return out;
}
}

struct Ed::WavePage : public juce::Component, public juce::TooltipClient
{
    Ed& ed; int osc = 0, frame = 0, ver = -1, hotBtn = -1, dragKind = 0, frameSize = 2048, textMode = 0, mA = 0, mB = 0; juce::Point<float> lastDraw; std::vector<double> fr; std::set<int> keys[6]; bool dirty = false;
    juce::TextEditor word; std::unique_ptr<juce::FileChooser> chooser;
    struct Btn { juce::Rectangle<float> r; juce::String label, tip; int id; bool lit; };
    std::vector<Btn> btns;
    enum { bRecipe = 1, bMorphA, bMorphB, bMorph, bSize, bLoadWav, bLoadImg, bTextMode, bText, bSample, bSampleClear, bNorm, bRev, bSmooth, bOdd, bDark, bBright, bFill, bKey, bCopy, bSine, bScatter, bExport, bReset, bInv, bMirror, bFold, bOct, bDc, bRand, bBasic, bVar, bSpecFill, bNormAll, bBlur, bBake };
    explicit WavePage(Ed& e) : ed(e)
    {
        setBounds((int) kPageX, (int) kPageY, (int) kPageW, (int) kPageH); mA = tableIndex("Hoover PWM"); mB = 0;
        addAndMakeVisible(word); word.setBounds(900, 318, 150, 24); word.setText("meow", false); word.setInputRestrictions(16); word.setFont(font(13)); word.setTooltip("Type a word. Each letter becomes one frame from vowel formants or noise bands.");
        word.setColour(juce::TextEditor::backgroundColourId, cDisp); word.setColour(juce::TextEditor::textColourId, cText); word.setColour(juce::TextEditor::outlineColourId, cLine); word.setColour(juce::TextEditor::focusedOutlineColourId, cLilac);
        layoutButtons(); reload();
    }
    static int tableIndex(const char* name) { for (int i = 0; i < kNumTables; ++i) if (juce::String(kTableNames[i]) == name) return i; return 0; }
    // ---- areas
    juce::Rectangle<float> oscCell(int i) const { return rc(110 + i * 34.f, 12, 34, 20); }
    juce::Rectangle<float> bigR() const { return rc(14, 42, 470, 232); } juce::Rectangle<float> stripR() const { return rc(14, 296, 470, 36); } juce::Rectangle<float> drawR() const { return rc(14, 354, 470, 196); }
    juce::Rectangle<float> harmR() const { return rc(498, 58, 376, 200); }
    void layoutButtons()
    {
        btns.clear(); auto add = [&](float x, float y, float w, const char* l, int id, const char* tip, bool lit = false) { btns.push_back({ rc(x, y, w, 22), l, tip, id, lit }); };
        float y = 286; // middle column, under the harmonics
        add(498, y, 70, "Normalize", bNorm, "Make this frame as loud as possible without clipping."); add(572, y, 60, "Reverse", bRev, "Flip this frame left to right."); add(636, y, 58, "Smooth", bSmooth, "Soften the edges of this frame (a gentle low pass)."); add(698, y, 62, "Odd only", bOdd, "Removes the even harmonics of this frame: hollow, square-like."); add(764, y, 52, "Darker", bDark, "Tilts this frame down by 3 dB per octave above the fundamental: softer, less buzzy."); add(820, y, 54, "Brighter", bBright, "Tilts this frame up by 3 dB per octave: more edge and air.");
        y = 340; add(498, y, 112, "Fill between keys", bFill, "Draw a few key frames (for example the first and the last), then press this. Every frame between two keys becomes a smooth blend of them. With fewer than two keys it blends frame 1 into frame 32.", true); add(614, y, 76, "Key on/off", bKey, "Mark or unmark this frame as a key frame for Fill between keys.");
        y = 394; add(498, y, 74, "Copy to all", bCopy, "Copy this frame over every frame (makes a single cycle wave)."); add(576, y, 74, "Set to sine", bSine, "Replace this frame with a plain sine wave, a clean start for drawing."); add(654, y, 90, "Phase scatter", bScatter, "Gives harmonic 4 and up fixed random phases on every frame (the same offsets on all frames, so morphs stay smooth). The harmonic levels do not change, only the wave shape. Harmonics 1 to 3 keep their phase so the low end stays punchy. Judge by ear; Undo goes back."); add(748, y, 76, "Export WAV", bExport, "Save every frame of this oscillator as a wavetable WAV (2048 samples per frame) you can load in other synths."); add(828, y, 46, "Reset", bReset, "Forget your edits and go back to the factory wavetable.");
        y = 446; add(498, y, 52, "Invert", bInv, "Turn this frame upside down."); add(554, y, 54, "Mirror", bMirror, "The second half becomes the first half upside down: a symmetric wave with only odd harmonics."); add(612, y, 40, "Fold", bFold, "Folds the peaks of this frame back down: more harmonics, a brassy edge."); add(656, y, 72, "Octave up", bOct, "Squeezes two cycles into this frame: it plays an octave higher."); add(732, y, 74, "Remove DC", bDc, "Centres this frame around zero."); add(810, y, 64, "Random", bRand, "New random harmonic levels for this frame (1 to 64, falling with height). Press again for another one.");
        add(498, 474, 110, "Basic wave...", bBasic, "Replace this frame with a basic wave.");
        add(612, 474, 110, "Variations...", bVar, "Variations: builds a whole wavetable from this frame with a warp that grows from nothing (first frame) to full (last frame). Move Wave Pos to sweep through it. The same warps are live in Warp 1 and Warp 2.");
        y = 528; add(498, y, 92, "Spectral fill", bSpecFill, "Like Fill between keys, but blends the harmonics instead of the samples: the frames in between morph smoothly with no hollow dip in the middle.", true); add(594, y, 90, "Normalize all", bNormAll, "Every frame as loud as possible without clipping, so the level stays even while the position moves."); add(688, y, 80, "Blur frames", bBlur, "Each frame becomes a blend with its neighbours: smoother morphs when the position moves."); add(772, y, 80, "Bake warps", bBake, "Writes the two warps of this oscillator into the table itself and turns the warps off: same sound, and the warp slots are free again.");
        // right column: start from
        add(900, 58, 200, "Factory wavetable...", bRecipe, "Load a factory wavetable into the selected oscillator. This replaces your own table.", true);
        add(900, 112, 150, "", bMorphA, "First table of the morph (it is the first frame)."); add(1090, 112, 150, "", bMorphB, "Second table of the morph (it is the last frame)."); add(900, 140, 70, "Morph", bMorph, "Spectral morph from the first table (first frame) to the second (last frame), 32 frames.", true);
        add(900, 196, 120, "", bSize, "Samples per cycle in the file. 2048 is the common wavetable size. Other values let you cut a long sound into cycles."); add(1026, 196, 150, "Load WAV as wavetable", bLoadWav, "Pick an audio file (for example your own WaveEdit tables). It becomes frames of the chosen size."); add(900, 224, 84, "Load image", bLoadImg, "Brightness columns of the picture become the frames.");
        add(1056, 319, 184, "", bTextMode, "Where the letters go."); add(900, 348, 92, "Text to wave", bText, "Builds frames from the letters. Pick where they go: replace all frames, write them from the selected frame on (keeps the others), or spread them over all frames as key frames with a smooth blend between.", true);
        add(900, 404, 92, "Load sample", bSample, "Load a sample for the Sample and Granular engines of the selected oscillator.", true); add(996, 404, 50, "Clear", bSampleClear, "Remove the sample of this oscillator.");
    }
    juce::String getTooltip() override
    {
        const auto p = getMouseXYRelative().toFloat(); for (auto& b : btns) if (b.r.contains(p)) return b.tip;
        if (stripR().contains(p)) return "Pick the frame to look at or edit."; if (drawR().contains(p)) return "Draw the wave of the selected frame with the mouse."; if (harmR().contains(p)) return "Drag a bar to set the level of that harmonic in the selected frame (dB scale on the left).";
        return {};
    }
    // ---- data
    void reload() { const int16_t* d = ed.proc.tableData(osc); fr.assign((size_t) kWF * kWN, 0.0); if (d != nullptr) for (size_t i = 0; i < fr.size(); ++i) fr[i] = d[i] / 32767.0; ver = ed.proc.userTabVer[osc] * 64 + ed.proc.tableOf(osc); dirty = false; repaint(); }
    double* F(int f) { return &fr[(size_t) f * kWN]; }
    void push(const juce::String& name = {})
    {
        std::vector<int16_t> v(fr.size()); for (size_t i = 0; i < fr.size(); ++i) v[i] = (int16_t) std::lround(juce::jlimit(-1.0, 1.0, fr[i]) * 32767.0);
        juce::String nm = name; if (nm.isEmpty()) nm = ed.proc.userTabName[osc].isNotEmpty() ? ed.proc.userTabName[osc] : juce::String("My ") + kTableNames[juce::jlimit(0, kNumTables - 1, ed.proc.tableOf(osc))];
        ed.proc.setUserTable(osc, std::move(v), nm.substring(0, 22)); ver = ed.proc.userTabVer[osc] * 64 + ed.proc.tableOf(osc); dirty = false; repaint();
    }
    void setAll(const std::vector<double>& all, const juce::String& name) { fr = all; frame = 0; push(name); }
    void tick() { const int v = ed.proc.userTabVer[osc] * 64 + ed.proc.tableOf(osc); if (v != ver && dragKind == 0) reload(); }
    void fillKeys()
    {
        auto& K = keys[osc]; std::vector<int> ks(K.begin(), K.end()); if (ks.size() < 2) { ks = { 0, kWF - 1 }; K.insert(0); K.insert(kWF - 1); }
        for (size_t q = 0; q + 1 < ks.size(); ++q) { const int k0 = ks[q], k1 = ks[q + 1]; for (int f = k0 + 1; f < k1; ++f) { const double t = (double) (f - k0) / (k1 - k0); for (int j = 0; j < kWN; ++j) F(f)[j] = F(k0)[j] * (1 - t) + F(k1)[j] * t; } }
        for (int f = 0; f < ks.front(); ++f) std::copy(F(ks.front()), F(ks.front()) + kWN, F(f)); for (int f = ks.back() + 1; f < kWF; ++f) std::copy(F(ks.back()), F(ks.back()) + kWN, F(f));
        push();
    }
    std::vector<double> factoryFrames(int index) const { std::vector<double> o((size_t) kWF * kWN, 0.0); if (const int16_t* d = ed.proc.tables.source(index)) for (size_t i = 0; i < o.size(); ++i) o[i] = d[i] / 32767.0; return o; }
    void morph()
    {
        const auto A = factoryFrames(mA), B = factoryFrames(mB); std::vector<double> out((size_t) kWF * kWN);
        for (int f = 0; f < kWF; ++f)
        {
            const double t = (double) f / (kWF - 1); std::vector<double> ar(A.begin() + f * kWN, A.begin() + (f + 1) * kWN), ai((size_t) kWN, 0.0), br(B.begin() + f * kWN, B.begin() + (f + 1) * kWN), bi((size_t) kWN, 0.0), re((size_t) kWN, 0.0), im((size_t) kWN, 0.0);
            fftInPlace(ar, ai, false); fftInPlace(br, bi, false);
            for (int k = 1; k < kWN / 2; ++k) { const size_t z = (size_t) k; const double m = std::hypot(ar[z], ai[z]) * (1 - t) + std::hypot(br[z], bi[z]) * t, p = t < .5 ? std::atan2(ai[z], ar[z]) : std::atan2(bi[z], br[z]); re[z] = m * std::cos(p); im[z] = m * std::sin(p); re[(size_t) (kWN - k)] = re[z]; im[(size_t) (kWN - k)] = -im[z]; }
            fftInPlace(re, im, true); wlNorm(re.data()); wlDc(re.data()); std::copy(re.begin(), re.end(), out.begin() + f * kWN);
        }
        setAll(out, juce::String(kTableNames[mA]) + " > " + kTableNames[mB]);
    }
    void textToWave()
    {
        const auto L = wlTextFrames(word.getText()); const juce::String nm = "Text: " + word.getText().substring(0, 10);
        if (textMode == 0) { setAll(wlTo32(L), nm); return; }
        if (textMode == 1) { for (int i = 0; i < (int) L.size() && frame + i < kWF; ++i) { std::copy(L[(size_t) i].begin(), L[(size_t) i].end(), F(frame + i)); keys[osc].insert(frame + i); } push(); return; }
        auto& K = keys[osc]; K.clear(); const int nl = std::min((int) L.size(), kWF); for (int i = 0; i < nl; ++i) { const int f = nl == 1 ? 0 : (int) std::lround((double) i / (nl - 1) * (kWF - 1)); std::copy(L[(size_t) i].begin(), L[(size_t) i].end(), F(f)); K.insert(f); }
        if (nl == 1) { for (int f = 1; f < kWF; ++f) std::copy(F(0), F(0) + kWN, F(f)); push(nm); } else { fillKeys(); push(nm); }
    }
    void loadWav(const juce::File& f)
    {
        juce::AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> rd(fm.createReaderFor(f)); if (rd == nullptr || rd->lengthInSamples < 8) { note = "Could not read that audio file."; repaint(); return; }
        const int n = (int) std::min<juce::int64>(rd->lengthInSamples, (juce::int64) frameSize * 256); juce::AudioBuffer<float> b((int) juce::jmax<unsigned>(1, rd->numChannels), n); rd->read(&b, 0, n, 0, true, true);
        std::vector<double> d((size_t) n); for (int i = 0; i < n; ++i) { double v = 0; for (int c = 0; c < b.getNumChannels(); ++c) v += b.getSample(c, i); d[(size_t) i] = v / b.getNumChannels(); }
        const int fl = frameSize, nf = juce::jlimit(1, 256, n / fl); WlFrames out;
        for (int q = 0; q < nf; ++q) { std::vector<double> o((size_t) kWN); for (int i = 0; i < kWN; ++i) { const double p = (double) i / kWN * fl; const int a = (int) std::floor(p), b2 = (a + 1) % fl; const double fq = p - a; auto at = [&](int k) { const size_t z = (size_t) q * (size_t) fl + (size_t) k; return z < d.size() ? d[z] : 0.0; }; o[(size_t) i] = at(a) * (1 - fq) + at(b2) * fq; } wlNorm(o.data()); wlDc(o.data()); out.push_back(o); }
        note = juce::String(nf) + (nf == 1 ? " cycle" : " cycles") + " read, " + juce::String(fl) + " samples each."; setAll(wlTo32(out), f.getFileNameWithoutExtension().substring(0, 18));
    }
    void loadImage(const juce::File& f)
    {
        auto img = juce::ImageFileFormat::loadFrom(f); if (!img.isValid()) { note = "Could not read that picture."; repaint(); return; } img = img.rescaled(64, 64, juce::Graphics::mediumResamplingQuality); WlFrames out;
        for (int q = 0; q < 64; ++q) { std::vector<double> o((size_t) kWN); wlAdd(o.data(), [&](int k) { const int y = (int) std::floor((1 - std::min(k, 128) / 128.0) * 63); const auto c = img.getPixelAt(q, y); const double v = (c.getRed() + c.getGreen() + c.getBlue()) / 765.0; return v * v / std::sqrt((double) k); }, 128); wlNorm(o.data()); wlDc(o.data()); out.push_back(o); }
        setAll(wlTo32(out), "Image wave");
    }
    void exportWav(const juce::File& f)
    {
        f.deleteFile(); std::unique_ptr<juce::FileOutputStream> os(f.createOutputStream()); if (os == nullptr) { note = "Could not write that file."; repaint(); return; }
        const int n = kWF * kWN; os->write("RIFF", 4); os->writeInt(36 + n * 2); os->write("WAVEfmt ", 8); os->writeInt(16); os->writeShort(1); os->writeShort(1); os->writeInt(44100); os->writeInt(88200); os->writeShort(2); os->writeShort(16); os->write("data", 4); os->writeInt(n * 2);
        for (int i = 0; i < n; ++i) os->writeShort((short) std::lround(juce::jlimit(-1.0, 1.0, fr[(size_t) i]) * 32767.0)); os->flush(); note = "Exported 32 frames (2048 samples each)."; repaint();
    }
    juce::String note;
    void choose(const juce::String& title, const juce::String& pattern, bool save, std::function<void(juce::File)> fn)
    {
        chooser = std::make_unique<juce::FileChooser>(title, save ? juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(ed.proc.tableName(osc).retainCharacters("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 _-") + " 32x2048.wav") : juce::File(), pattern);
        juce::Component::SafePointer<WavePage> self(this);
        chooser->launchAsync(save ? (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting) : (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles), [self, fn](const juce::FileChooser& c) { const auto f = c.getResult(); if (self != nullptr && f != juce::File()) fn(f); });
    }
    void setEngine(int eng) { if (auto* p = ed.proc.apvts.getParameter(juce::String("abcdef").substring(osc, osc + 1) + "_eng")) p->setValueNotifyingHost(p->convertTo0to1((float) eng)); }
    void tableMenu(juce::Rectangle<float> at, std::function<void(int)> fn, int cur)
    {
        juce::PopupMenu m; juce::StringArray cats; std::vector<juce::PopupMenu> subs; for (int i = 0; i < kNumTables; ++i) { int ci = cats.indexOf(kTableCats[i]); if (ci < 0) { cats.add(kTableCats[i]); subs.emplace_back(); ci = cats.size() - 1; } subs[(size_t) ci].addItem(i + 1, kTableNames[i], true, i == cur); }
        for (int i = 0; i < cats.size(); ++i) m.addSubMenu(cats[i], subs[(size_t) i]); juce::Component::SafePointer<WavePage> self(this);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(at.toNearestInt())), [self, fn](int r) { if (self != nullptr && r > 0) { fn(r - 1); self->repaint(); } });
    }
    void click(const Btn& b)
    {
        double* f = F(frame); static const std::vector<double> PHS = [] { std::vector<double> a(1024); juce::int64 sd = 12345; for (auto& v : a) { sd = (sd * 16807) % 2147483647; v = (double) sd / 2147483647.0 * kTau; } return a; }();
        switch (b.id)
        {
            case bNorm: wlNorm(f); push(); break;
            case bRev: std::reverse(f, f + kWN); push(); break;
            case bSmooth: { std::vector<double> o(f, f + kWN); for (int i = 0; i < kWN; ++i) f[i] = (o[(size_t) ((i + kWN - 1) % kWN)] + 2 * o[(size_t) i] + o[(size_t) ((i + 1) % kWN)]) / 4; wlNorm(f); push(); break; }
            case bOdd: wlSpec(f, [](int h, double& m, double&) { if (h % 2 == 0) m = 0; }); push(); break;
            case bDark: wlSpec(f, [](int h, double& m, double&) { m *= std::pow((double) h, -.5); }); push(); break;
            case bBright: wlSpec(f, [](int h, double& m, double&) { m *= std::pow((double) h, .5); }); push(); break;
            case bFill: fillKeys(); break;
            case bKey: if (keys[osc].count(frame)) keys[osc].erase(frame); else keys[osc].insert(frame); repaint(); break;
            case bCopy: for (int q = 0; q < kWF; ++q) if (q != frame) std::copy(f, f + kWN, F(q)); push(); break;
            case bSine: for (int j = 0; j < kWN; ++j) f[j] = std::sin(kTau * j / kWN); push(); break;
            case bScatter: for (int q = 0; q < kWF; ++q) wlSpec(F(q), [](int h, double&, double& ph) { if (h >= 4) ph += PHS[(size_t) h]; }); push(); break;
            case bInv: for (int j = 0; j < kWN; ++j) f[j] = -f[j]; push(); break;
            case bMirror: for (int j = 0; j < kWN / 2; ++j) f[kWN / 2 + j] = -f[j]; push(); break;
            case bFold: for (int j = 0; j < kWN; ++j) f[j] = std::sin(f[j] * 1.8 * juce::MathConstants<double>::halfPi); wlNorm(f); push(); break;
            case bOct: { std::vector<double> o(f, f + kWN); for (int j = 0; j < kWN; ++j) f[j] = o[(size_t) ((2 * j) % kWN)]; push(); break; }
            case bDc: wlDc(f); push(); break;
            case bRand: { auto& rg = juce::Random::getSystemRandom(); std::fill(f, f + kWN, 0.0); for (int h = 1; h <= 64; ++h) { const double a = (.15 + .85 * rg.nextDouble()) / h * (rg.nextDouble() < .2 ? 0 : 1), ph = rg.nextDouble() * kTau; if (a == 0) continue; for (int j = 0; j < kWN; ++j) f[j] += a * std::sin(kTau * h * j / kWN + ph); } wlNorm(f); push(); break; }
            case bBasic: { juce::PopupMenu m; const char* nm[6] = { "Saw", "Square", "Triangle", "Pulse 25%", "Pulse 10%", "Half sine" }; for (int i = 0; i < 6; ++i) m.addItem(i + 1, nm[i]); juce::Component::SafePointer<WavePage> self(this);
                m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(b.r.toNearestInt())), [self](int r) { if (self == nullptr || r <= 0) return; const int w = r - 1; double* g = self->F(self->frame);
                    for (int j = 0; j < kWN; ++j) { const double p = (double) j / kWN; g[j] = w == 0 ? 1 - 2 * p : w == 1 ? (p < .5 ? 1 : -1) : w == 2 ? 1 - 4 * std::abs(p - .5) : w == 3 ? (p < .25 ? 1 : -1) : w == 4 ? (p < .1 ? 1 : -1) : std::max(0.0, std::sin(kTau * p)) * 2 - 1; }
                    if (w >= 3) { wlDc(g); wlNorm(g); } self->push(); }); break; }
            case bSpecFill: { auto& K = keys[osc]; std::vector<int> ks(K.begin(), K.end()); if (ks.size() < 2) { ks = { 0, kWF - 1 }; K.insert(0); K.insert(kWF - 1); }
                auto sp = [this](int q, std::vector<double>& re, std::vector<double>& im) { re.assign(F(q), F(q) + kWN); im.assign((size_t) kWN, 0.0); fftInPlace(re, im, false); };
                for (size_t q = 0; q + 1 < ks.size(); ++q) { std::vector<double> ar, ai, br, bi; sp(ks[q], ar, ai); sp(ks[q + 1], br, bi);
                    for (int fI = ks[q] + 1; fI < ks[q + 1]; ++fI) { const double t = (double) (fI - ks[q]) / (ks[q + 1] - ks[q]); std::vector<double> re((size_t) kWN, 0.0), im((size_t) kWN, 0.0);
                        for (int h = 1; h < kWN / 2; ++h) { const size_t H = (size_t) h; const double m = std::hypot(ar[H], ai[H]) * (1 - t) + std::hypot(br[H], bi[H]) * t, ph = t < .5 ? std::atan2(ai[H], ar[H]) : std::atan2(bi[H], br[H]); re[H] = m * std::cos(ph); im[H] = m * std::sin(ph); re[(size_t) (kWN - h)] = re[H]; im[(size_t) (kWN - h)] = -im[H]; }
                        fftInPlace(re, im, true); double* o = F(fI); for (int j = 0; j < kWN; ++j) o[j] = re[(size_t) j]; wlNorm(o); } }
                push(); break; }
            case bNormAll: for (int q = 0; q < kWF; ++q) wlNorm(F(q)); push(); break;
            case bVar: { auto* wp = ed.proc.apvts.getParameter(juce::String("abcdef").substring(osc, osc + 1) + "_w1"); if (wp == nullptr) break; const auto names = wp->getAllValueStrings(); juce::PopupMenu m; for (int i = 1; i < names.size(); ++i) m.addItem(i, names[i]);
                juce::Component::SafePointer<WavePage> self(this); m.showMenuAsync(juce::PopupMenu::Options(), [self](int w) { if (self == nullptr || w <= 0) return; auto& S = *self; const std::vector<double> src(S.F(S.frame), S.F(S.frame) + kWN); // each frame: the warp from 0 (first) to full (last)
                    for (int q = 0; q < kWF; ++q) { const double am = kWF > 1 ? (double) q / (kWF - 1) : 1; for (int j = 0; j < kWN; ++j) { double ph = (double) j / kWN; if (wIsPh(w) && am > 0) ph = wph(w, am, ph); ph -= std::floor(ph); double v = src[(size_t) ((int) std::floor(ph * kWN) % kWN)]; if (wIsAmp(w) && am > 0) v = wamp(w, am, v, ph); v *= wwin(w, am, (double) j / kWN); S.F(q)[j] = v; } }
                    S.push(); }); break; }
            case bBlur: { const auto o = fr; for (int q = 0; q < kWF; ++q) { const double* pp = &o[(size_t) std::max(0, q - 1) * kWN]; const double* cc = &o[(size_t) q * kWN]; const double* nn = &o[(size_t) std::min(kWF - 1, q + 1) * kWN]; for (int j = 0; j < kWN; ++j) F(q)[j] = (pp[j] + 2 * cc[j] + nn[j]) / 4; } push(); break; }
            case bBake: { auto& P = ed.proc; const juce::String k = juce::String("abcdef").substring(osc, osc + 1);
                auto pv = [&](const char* s) { if (auto* p = P.apvts.getRawParameterValue(k + "_" + s)) return (double) p->load(); return 0.0; }; const int w1 = (int) pv("w1"), w2 = (int) pv("w2"); const double a1 = pv("w1a"), a2 = pv("w2a");
                for (int q = 0; q < kWF; ++q) { std::vector<double> o(F(q), F(q) + kWN); for (int j = 0; j < kWN; ++j) { double ph = (double) j / kWN; if (wIsPh(w1) && a1 > 0) ph = wph(w1, a1, ph); if (wIsPh(w2) && a2 > 0) ph = wph(w2, a2, ph); ph -= std::floor(ph);
                    double v = o[(size_t) ((int) std::floor(ph * kWN) % kWN)]; if (wIsAmp(w1) && a1 > 0) v = wamp(w1, a1, v, ph); if (wIsAmp(w2) && a2 > 0) v = wamp(w2, a2, v, ph); v *= wwin(w1, a1, (double) j / kWN) * wwin(w2, a2, (double) j / kWN); F(q)[j] = v; } }
                for (const char* s : { "w1", "w2" }) if (auto* p = P.apvts.getParameter(k + "_" + s)) p->setValueNotifyingHost(p->convertTo0to1(0.f)); push(); break; }
            case bExport: choose("Export the wavetable as WAV", "*.wav", true, [this](juce::File fl) { exportWav(fl.withFileExtension("wav")); }); break;
            case bReset: ed.proc.clearUserTable(osc); keys[osc].clear(); reload(); break;
            case bRecipe: tableMenu(b.r, [this](int i) { ed.proc.clearUserTable(osc); if (auto* p = ed.proc.apvts.getParameter(juce::String("abcdef").substring(osc, osc + 1) + "_tab")) p->setValueNotifyingHost(p->convertTo0to1((float) i)); setEngine(0); juce::Component::SafePointer<WavePage> self(this); juce::Timer::callAfterDelay(120, [self] { if (self != nullptr) self->reload(); }); }, ed.proc.userTab[osc].empty() ? ed.proc.tableOf(osc) : -1); break;
            case bMorphA: tableMenu(b.r, [this](int i) { mA = i; }, mA); break;
            case bMorphB: tableMenu(b.r, [this](int i) { mB = i; }, mB); break;
            case bMorph: morph(); break;
            case bSize: { juce::PopupMenu m; for (int n : { 256, 512, 1024, 2048, 4096 }) m.addItem(n, juce::String(n) + " per frame", true, n == frameSize); juce::Component::SafePointer<WavePage> self(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(b.r.toNearestInt())), [self](int r) { if (self != nullptr && r > 0) { self->frameSize = r; self->repaint(); } }); break; }
            case bLoadWav: choose("Load an audio file as a wavetable", "*.wav;*.aiff;*.aif;*.flac;*.ogg;*.mp3", false, [this](juce::File fl) { loadWav(fl); }); break;
            case bLoadImg: choose("Load a picture as a wavetable", "*.png;*.jpg;*.jpeg;*.gif", false, [this](juce::File fl) { loadImage(fl); }); break;
            case bTextMode: { juce::PopupMenu m; m.addItem(1, "Replace all frames", true, textMode == 0); m.addItem(2, "From selected frame on", true, textMode == 1); m.addItem(3, "Spread over all frames", true, textMode == 2); juce::Component::SafePointer<WavePage> self(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(b.r.toNearestInt())), [self](int r) { if (self != nullptr && r > 0) { self->textMode = r - 1; self->repaint(); } }); break; }
            case bText: textToWave(); break;
            case bSample: choose("Load a sample", "*.wav;*.aiff;*.aif;*.flac;*.ogg;*.mp3", false, [this](juce::File fl) { if (ed.proc.loadSample(osc, fl)) { setEngine(1); note = "Sample loaded, engine set to Sample."; } else note = "Could not read that audio file."; repaint(); }); break;
            case bSampleClear: ed.proc.clearSample(osc); repaint(); break;
            default: break;
        }
    }
    // ---- drawing
    void paint(juce::Graphics& g) override
    {
        paintBox(g, getLocalBounds().toFloat().withTrimmedTop(4), cPanel, cLine, 7); paintText(g, "WAVE LAB", rc(14, 12, 90, 20), cMist, font(13, 700, false, 1.f), juce::Justification::centredLeft);
        static const char* on[6] = {"A", "B", "C", "D", "E", "F"}; for (int i = 0; i < 6; ++i) { const bool sel = i == osc; paintBox(g, oscCell(i).reduced(1, 0), sel ? cSelBg : cBtn, sel ? cLilac : cLine, 4); paintText(g, on[i], oscCell(i), sel ? cMist : cDim, font(12, 600)); }
        const bool user = !ed.proc.userTab[osc].empty(); paintText(g, "OSC " + juce::String(on[osc]) + ":  " + ed.proc.tableName(osc) + (user ? "  (your own table, saved in the preset)" : "  (factory table, any edit makes it your own)"), rc(330, 12, 560, 20), cGold, font(12), juce::Justification::centredLeft);
        // all frames, stacked towards the back
        { const auto r = bigR(); paintBox(g, r, cDisp, cLine, 4); g.saveState(); g.reduceClipRegion(r.reduced(1).toNearestInt()); const float W = r.getWidth(), H = r.getHeight(), A = H * .2f, base = H - 6 - A - 3, rise = H - 12 - 2 * A - 8, w = W * .78f, sx = W * .18f;
            for (int f = kWF - 1; f >= 0; --f) { if (f == frame) continue; const float ox = r.getX() + 8 + ((float) f / kWF) * sx, oy = r.getY() + base - ((float) f / kWF) * rise; juce::Path p; for (int i = 0; i <= 128; ++i) { const float x = ox + i / 128.f * w, y = oy - (float) F(f)[(i * 2047) / 128] * A; if (i) p.lineTo(x, y); else p.startNewSubPath(x, y); } g.setColour((keys[osc].count(f) ? cGold : cLilac).withAlpha(.25f + .4f * f / kWF)); g.strokePath(p, juce::PathStrokeType(1.f)); }
            const float ox = r.getX() + 8 + ((float) frame / kWF) * sx, oy = r.getY() + base - ((float) frame / kWF) * rise; juce::Path p; for (int i = 0; i <= 128; ++i) { const float x = ox + i / 128.f * w, y = oy - (float) F(frame)[(i * 2047) / 128] * A; if (i) p.lineTo(x, y); else p.startNewSubPath(x, y); } g.setColour(cAcc.withAlpha(.2f)); g.strokePath(p, juce::PathStrokeType(6.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setColour(cAcc); g.strokePath(p, juce::PathStrokeType(1.8f));
            g.restoreState(); paintText(g, "frame " + juce::String(frame + 1) + "/32", r.reduced(6, 2).withHeight(14), cDim, font(9, 400, true), juce::Justification::centredRight); }
        // frame strip
        paintText(g, "FRAMES: click one to edit it. Gold = key frame.", rc(14, 278, 470, 14), cDim, font(10, 400, false, .4f), juce::Justification::centredLeft);
        { const auto r = stripR(); const float cw = r.getWidth() / kWF; for (int f = 0; f < kWF; ++f) { const auto cr = rc(r.getX() + f * cw, r.getY(), cw - 1, r.getHeight()); const bool sel = f == frame, key = keys[osc].count(f) > 0; g.setColour(sel ? cSelBg : cDisp); g.fillRect(cr); juce::Path p; for (int i = 0; i <= 12; ++i) { const float x = cr.getX() + 1 + i / 12.f * (cr.getWidth() - 2), y = cr.getCentreY() - (float) F(f)[(i * 2047) / 12] * (cr.getHeight() / 2 - 3); if (i) p.lineTo(x, y); else p.startNewSubPath(x, y); } g.setColour(sel ? cAcc : key ? cGold : cLilac.withAlpha(.7f)); g.strokePath(p, juce::PathStrokeType(1.f)); g.setColour(sel ? cAcc : key ? cGold : cLine); g.drawRect(cr, 1.f); } }
        // the selected frame, to draw on
        paintText(g, "FRAME " + juce::String(frame + 1) + ": draw the wave with the mouse", rc(14, 336, 470, 14), cDim, font(10, 400, false, .4f), juce::Justification::centredLeft);
        { const auto r = drawR(); paintBox(g, r, cDisp, cLine, 4); g.setColour(cGrid); g.fillRect(r.getX(), r.getCentreY(), r.getWidth(), 1.f); for (int i = 1; i < 4; ++i) g.fillRect(r.getX() + r.getWidth() * i / 4, r.getY(), 1.f, r.getHeight()); juce::Path p; const int n = (int) r.getWidth() - 4; for (int i = 0; i < n; ++i) { const float x = r.getX() + 2 + i, y = r.getCentreY() - (float) juce::jlimit(-1.0, 1.0, F(frame)[(i * (kWN - 1)) / (n - 1)]) * (r.getHeight() / 2 - 6); if (i) p.lineTo(x, y); else p.startNewSubPath(x, y); } g.setColour(cText); g.strokePath(p, juce::PathStrokeType(1.6f)); }
        // harmonics with a dB scale
        paintText(g, "HARMONICS 1 TO 64 OF THIS FRAME: drag a bar", rc(498, 40, 376, 14), cDim, font(10, 400, false, .4f), juce::Justification::centredLeft);
        { const auto r = harmR(); paintBox(g, r, cDisp, cLine, 4); const float x0 = r.getX() + 26, w = r.getWidth() - 30, top = r.getY() + 6, h = r.getHeight() - 20; g.setFont(font(8, 400, true));
            for (int db : { 0, -12, -24, -36, -48, -60 }) { const float y = top + (float) (-db / 60.0) * h; g.setColour(cGrid); g.fillRect(x0, y, w, 1.f); g.setColour(cDim); g.drawText(juce::String(db), juce::Rectangle<float>(r.getX() + 1, y - 5, 22, 10), juce::Justification::centredRight, false); }
            const auto mg = harmonics(); const float bw = w / 64; for (int k = 1; k <= 64; ++k) { const double db = 20 * std::log10(std::max(mg[(size_t) k], 1.0e-6)); const float lv = (float) juce::jlimit(0.0, 1.0, (db + 60) / 60); g.setColour(k % 2 ? cPurple : cAcc); g.fillRect(x0 + (k - 1) * bw + .5f, top + h * (1 - lv), bw - 1, h * lv); }
            g.setColour(cDim); for (int k : { 1, 8, 16, 32, 64 }) g.drawText(juce::String(k), juce::Rectangle<float>(x0 + (k - 1) * bw - 8, r.getBottom() - 12, 16 + bw, 10), juce::Justification::centred, false); }
        paintText(g, "SHAPE THIS FRAME", rc(498, 268, 200, 14), cDim, font(10, 400, false, .4f), juce::Justification::centredLeft); paintText(g, "BUILD", rc(498, 322, 200, 14), cDim, font(10, 400, false, .4f), juce::Justification::centredLeft); paintText(g, "WHOLE TABLE", rc(498, 376, 200, 14), cDim, font(10, 400, false, .4f), juce::Justification::centredLeft); paintText(g, "MORE SHAPES FOR THIS FRAME", rc(498, 428, 300, 14), cDim, font(10, 400, false, .4f), juce::Justification::centredLeft); paintText(g, "MORE FOR THE WHOLE TABLE", rc(498, 510, 300, 14), cDim, font(10, 400, false, .4f), juce::Justification::centredLeft);
        paintText(g, "START FROM A FACTORY TABLE", rc(900, 40, 300, 14), cDim, font(10, 400, false, .4f), juce::Justification::centredLeft); paintText(g, "MORPH TWO TABLES", rc(900, 94, 300, 14), cDim, font(10, 400, false, .4f), juce::Justification::centredLeft); paintText(g, "into", rc(1054, 112, 34, 22), cDim, font(11));
        paintText(g, "IMPORT", rc(900, 178, 300, 14), cDim, font(10, 400, false, .4f), juce::Justification::centredLeft); paintText(g, "Third party wavetables are not bundled: import the ones you own.", rc(900, 250, 345, 14), cDim, font(10), juce::Justification::centredLeft);
        paintText(g, "TEXT TO WAVE", rc(900, 300, 300, 14), cDim, font(10, 400, false, .4f), juce::Justification::centredLeft); paintText(g, "SAMPLE FOR THE SAMPLE AND GRANULAR ENGINES", rc(900, 386, 345, 14), cDim, font(10, 400, false, .4f), juce::Justification::centredLeft);
        { const auto sp = ed.proc.smpPath[osc]; paintText(g, sp.isNotEmpty() ? juce::File(sp).getFileName() : juce::String("No sample loaded for this oscillator."), rc(900, 430, 345, 16), sp.isNotEmpty() ? cGold : cDim, font(11), juce::Justification::centredLeft); }
        if (note.isNotEmpty()) paintText(g, note, rc(900, 452, 345, 16), cAcc, font(11), juce::Justification::centredLeft);
        static const char* tm[3] = {"Replace all frames", "From selected frame on", "Spread over all frames"};
        for (int i = 0; i < (int) btns.size(); ++i) { auto& b = btns[(size_t) i]; juce::String l = b.label; bool sel = false; if (b.id == bMorphA) { l = kTableNames[mA]; sel = true; } else if (b.id == bMorphB) { l = kTableNames[mB]; sel = true; } else if (b.id == bSize) { l = juce::String(frameSize) + " per frame"; sel = true; } else if (b.id == bTextMode) { l = tm[textMode]; sel = true; }
            const bool lit = b.lit || (b.id == bKey && keys[osc].count(frame) > 0); paintBox(g, b.r, lit ? cSelBg : cBtn, i == hotBtn ? cLilac : lit ? cLilac : cLine);
            if (sel) { paintText(g, l, b.r.withTrimmedLeft(8).withTrimmedRight(16), cText, font(12), juce::Justification::centredLeft); juce::Path ch; const float ax = b.r.getRight() - 11, ay = b.r.getCentreY() - 2; ch.startNewSubPath(ax - 4, ay); ch.lineTo(ax, ay + 4); ch.lineTo(ax + 4, ay); g.setColour(cText); g.strokePath(ch, juce::PathStrokeType(1.6f)); } else paintText(g, l, b.r, lit ? cMist : cText, font(12)); }
        g.setColour(cDim); g.setFont(font(11)); g.drawFittedText("How it works: pick the oscillator on top. Start from a factory table, an import, text or a morph. Then edit: click a frame in the strip, draw on the white wave, or drag a harmonic bar. Mark key frames and press Fill between keys to build all frames in between. Everything you do is heard right away on the oscillator you picked, and Undo in the header goes back.", 900, 470, 345, 120, juce::Justification::topLeft, 9, 1.f);
    }
    std::vector<double> harmonics() { std::vector<double> re(F(frame), F(frame) + kWN), im((size_t) kWN, 0.0); fftInPlace(re, im, false); std::vector<double> m(65, 0.0); for (int k = 1; k <= 64; ++k) m[(size_t) k] = 2.0 * std::hypot(re[(size_t) k], im[(size_t) k]) / kWN; return m; }
    void drawAt(juce::Point<float> p)
    {
        const auto r = drawR(); auto ix = [&](float x) { return juce::jlimit(0, kWN - 1, (int) ((x - r.getX() - 2) / (r.getWidth() - 4) * (kWN - 1))); }; auto val = [&](float y) { return juce::jlimit(-1.0, 1.0, (double) (r.getCentreY() - y) / (r.getHeight() / 2 - 6)); };
        int a = ix(lastDraw.x), b = ix(p.x); double va = val(lastDraw.y), vb = val(p.y); if (a > b) { std::swap(a, b); std::swap(va, vb); } const int step = kWN / juce::jmax(1, (int) r.getWidth() - 4) + 1;
        for (int i = a; i <= juce::jmin(kWN - 1, b + step); ++i) F(frame)[i] = b > a ? va + (vb - va) * juce::jlimit(0.0, 1.0, (double) (i - a) / (b - a)) : vb; lastDraw = p; dirty = true; repaint();
    }
    void harmAt(juce::Point<float> p)
    {
        const auto r = harmR(); const float x0 = r.getX() + 26, w = r.getWidth() - 30, top = r.getY() + 6, h = r.getHeight() - 20; const int k = juce::jlimit(1, 64, (int) ((p.x - x0) / (w / 64)) + 1); const double lv = juce::jlimit(0.0, 1.0, (double) (top + h - p.y) / h), amp = lv <= .001 ? 0.0 : std::pow(10.0, (lv * 60 - 60) / 20);
        wlSpec(F(frame), [k, amp](int hh, double& m, double& ph) { if (hh == k) { if (m < 1.0e-9) ph = -kPi / 2; m = amp * kWN / 2; } }, false);
        double pk = 0; for (int i = 0; i < kWN; ++i) pk = std::max(pk, std::fabs(F(frame)[i])); if (pk > 1) for (int i = 0; i < kWN; ++i) F(frame)[i] /= pk; dirty = true; repaint();
    }
    void mouseMove(const juce::MouseEvent& e) override { int h = -1; for (int i = 0; i < (int) btns.size(); ++i) if (btns[(size_t) i].r.contains(e.position)) h = i; if (h != hotBtn) { hotBtn = h; repaint(); } }
    void mouseExit(const juce::MouseEvent&) override { if (hotBtn >= 0) { hotBtn = -1; repaint(); } }
    void mouseDown(const juce::MouseEvent& e) override
    {
        const auto p = e.position; dragKind = 0; note.clear();
        for (int i = 0; i < 6; ++i) if (oscCell(i).contains(p)) { osc = i; frame = 0; reload(); return; }
        for (auto& b : btns) if (b.r.contains(p)) { const Btn copy = b; click(copy); return; }
        if (stripR().contains(p)) { dragKind = 3; mouseDrag(e); return; }
        if (drawR().contains(p)) { dragKind = 1; lastDraw = p; drawAt(p); return; }
        if (harmR().contains(p)) { dragKind = 2; harmAt(p); return; }
        repaint();
    }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (dragKind == 1) drawAt(e.position); else if (dragKind == 2) harmAt(e.position);
        else if (dragKind == 3) { const auto r = stripR(); frame = juce::jlimit(0, kWF - 1, (int) ((e.position.x - r.getX()) / (r.getWidth() / kWF))); repaint(); }
    }
    void mouseUp(const juce::MouseEvent&) override { const int k = dragKind; dragKind = 0; if ((k == 1 || k == 2) && dirty) push(); }
};
