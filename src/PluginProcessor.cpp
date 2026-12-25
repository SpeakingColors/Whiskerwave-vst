#include "SampleEdit.h"
#include "PluginProcessor.h"
#include <regex>
#include "PluginEditor.h"
#include "WhiskerBinary.h"
#include "SampleFormats.h"
#include "SeedGen.h"

using namespace whisker;
namespace {
const char* const kSrcIds[kNumSrc] = {"e1", "e2", "e3", "e4", "e5", "e6", "e7", "e8", "e9", "e10", "e11", "e12", "e13", "e14", "e15", "e16", "l1", "l2", "l3", "l4", "m1", "m2", "m3", "m4", "m5", "m6", "m7", "m8", "vel", "key", "wheel", "bend", "at", "rnd", "out", "y1", "y2", "y3", "y4", "y5", "y6", "y7", "y8", "y9", "y10", "y11", "y12", "y13", "y14", "y15", "y16", "q1", "q2", "q3", "q4", "r1", "r2", "ap", "av", "in"};
int srcIndex(const juce::String& s) { for (int i = 0; i < kNumSrc; ++i) if (s == kSrcIds[i]) return i; return -1; }
int tableIndex(const juce::String& n) { for (int i = 0; i < kNumTables; ++i) if (n == kTableNames[i]) return i; return 0; }
}

WhiskerwaveProcessor::WhiskerwaveProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), false).withOutput("Output", juce::AudioChannelSet::stereo(), true).withOutput("Rear", juce::AudioChannelSet::stereo(), false)),
      apvts(*this, nullptr, "STATE", makeLayout())
{
    tables.setSource(WhiskerBinary::ww_tables_bin, (size_t) WhiskerBinary::ww_tables_binSize);
    for (int k = 0; k < 3; ++k) clsTabs[k] = tables.classic(k); // the Classic oscillator's tables
    engine = std::make_unique<Engine>(44100.0); fx = std::make_unique<FxHost>(*engine);
    rawP.resize((size_t) kNumParams); lastP.assign((size_t) kNumParams, -1.0e9f);
    for (int i = 0; i < kNumParams; ++i) rawP[(size_t) i] = apvts.getRawParameterValue(kParams[i].id);
    for (int o = 0; o < 6; ++o) rawTab[o] = apvts.getRawParameterValue(juce::String("abcdef").substring(o, o + 1) + "_tab");
    factory = juce::JSON::parse(juce::String::fromUTF8(WhiskerBinary::presets_json, WhiskerBinary::presets_jsonSize));
    for (auto& m : muted) m = false; for (auto& s : solo) s = false; for (auto& b : busOfParam) b = -1;
    for (int b = 0; b < 11; ++b) { const int pi = idx().busVol[b]; if (pi >= 0) busOfParam[pi] = b; }
    formats.registerBasicFormats(); blockMidi.ensureSize(8192);
    { const auto dv = juce::JSON::parse(juce::String::fromUTF8(WhiskerBinary::demos_json, WhiskerBinary::demos_jsonSize));
      if (auto* a = dv.getArray()) for (auto& d : *a) { Demo dm; dm.name = d["n"].toString(); dm.bpm = juce::jlimit(40.0, 300.0, (double) d["bpm"]); dm.len = juce::jmax(1, (int) d["len"]);
        if (auto* evs = d["ev"].getArray()) for (auto& e : *evs) { Demo::Ev ev {}; ev.step = (int) e[0]; ev.dur = juce::jmax(1, (int) e[2]); ev.vel = e.size() > 3 ? (float) (double) e[3] : .8f; if (auto* ns = e[1].getArray()) for (auto& nn : *ns) if (ev.n < 8) ev.notes[ev.n++] = juce::jlimit(0, 127, (int) nn); dm.ev.push_back(ev); }
        demos.push_back(dm); } }
    loadSettings();
    loadFactory(0);
    startTimerHz(20);
}

// ---------------------------------------------------------------- tables and parameters
void WhiskerwaveProcessor::refreshTables()
{
    const auto& I = idx();
    for (int o = 0; o < 6; ++o)
    {
        const bool user = userTab[o].size() == (size_t) kTableFrames * kTableLen; const int ti = user ? -100 - userTabVer[o] : (int) rawTab[o]->load();
        const double sw = rawP[(size_t) I.osc[o].sw]->load(), sk = rawP[(size_t) I.osc[o].sk]->load();
        if (ti != tabIdx[o] || std::fabs(sw - tabSw[o]) > .001 || std::fabs(sk - tabSk[o]) > .001 || tabPtr[o].load() == nullptr)
        { tabPtr[o].store(user ? tables.getUser(o, userTabVer[o], userTab[o].data(), sw, sk) : tables.get(ti, sw, sk)); tabIdx[o] = ti; tabSw[o] = sw; tabSk[o] = sk; }
    }
    // keep memory bounded: every table is about 2.9 MB, and sweeping Spec or Smear makes new ones
    const Table* use[6]; for (int o = 0; o < 6; ++o) use[o] = tabPtr[o].load();
    tables.trim(use, 6, 14, blockCounter.load());
    for (size_t i = 0; i < smpGrave.size();) { if (blockCounter.load() >= smpGrave[i].second + 2) smpGrave.erase(smpGrave.begin() + (long) i); else ++i; } if (smpGrave.size() > 12) smpGrave.erase(smpGrave.begin());
}
void WhiskerwaveProcessor::timerCallback()
{
    refreshTables(); if (engine) engine->ensureVoices((int) rawP[(size_t) idx().poly]->load() * juce::jmax(1, (int) rawP[(size_t) idx().stk]->load())); // more voices are made here, never on the audio thread
    // the master limiter looks 5 ms ahead: tell the host, from here and not from the audio thread
    const int lat = (rawP[(size_t) idx().lim]->load() != 0.f ? engine->mlim->latency() / osNow : 0) + (quality.load() > 0 ? 12 : 0); // High adds the half-band filter: 12 samples (also in High-for-renders while playing live, so the delay never changes)
    if (lat != lastLatency) { lastLatency = lat; setLatencySamples(lat); }
}
void WhiskerwaveProcessor::applyPendingConfig()
{
    if (!cfgDirty.load()) return;
    const juce::ScopedTryLock l(cfgLock); if (!l.isLocked()) return;
    auto& S = engine->S; S.nSlots = (int) std::min<size_t>(64, cfg.slots.size());
    for (int i = 0; i < S.nSlots; ++i) S.slots[i] = cfg.slots[(size_t) i];
    std::memcpy(S.custom, cfg.custom, sizeof S.custom); std::memcpy(S.customN, cfg.customN, sizeof S.customN); std::memcpy(S.draw, cfg.draw, sizeof S.draw); std::memcpy(S.drawN, cfg.drawN, sizeof S.drawN);
    engine->seq = cfg.seq; cfgDirty = false;
}
void WhiskerwaveProcessor::applyRate() // the engine runs at the host rate, or twice it for High; called with processing stopped
{
    const int q = quality.load(); osNow = (q == 1 || (q == 2 && isNonRealtime())) ? 2 : 1;
    hiL.assign((size_t) std::max(maxBlock, 8192) * 2, 0.f); hiR.assign(hiL.size(), 0.f); inCL.assign((size_t) std::max(maxBlock, 8192), 0.f); inCR.assign(inCL.size(), 0.f); inHL.assign(hiL.size(), 0.f); inHR.assign(hiL.size(), 0.f); dec.reset(); std::memset(dlyL, 0, sizeof dlyL); std::memset(dlyR, 0, sizeof dlyR); dlyP = 0;
    engine->setSampleRate(sampleRate * osNow); engine->panic(); fx->setSampleRate(sampleRate * osNow); fx->wantReset = true; syncParams(true);
}
void WhiskerwaveProcessor::setQuality(int q) { q = juce::jlimit(0, 2, q); if (q == quality.load()) return; suspendProcessing(true); quality = q; applyRate(); suspendProcessing(false); }
void WhiskerwaveProcessor::prepareToPlay(double sr, int spb)
{
    sampleRate = sr; maxBlock = spb; applyRate();
    refreshTables(); syncParams(true); cfgDirty = true;
}
void WhiskerwaveProcessor::syncParams(bool all)
{
    for (int i = 0; i < kNumParams; ++i)
    {
        float v = rawP[(size_t) i]->load(); if (busOfParam[i] >= 0 && busSilent(busOfParam[i])) v = -60.f; // muted, or another track is soloed
        if (all) { engine->setParam(i, v); lastP[(size_t) i] = v; }
        else if (v != lastP[(size_t) i]) { engine->setSmooth(i, v); lastP[(size_t) i] = v; }
    }
    for (int o = 0; o < 6; ++o) { engine->S.tab[o] = tabPtr[o].load(); engine->S.smp[o] = smpPtr[o].load(); } for (int k = 0; k < 3; ++k) engine->S.cls[k] = clsTabs[k];
    for (int o = 0; o < 6; ++o) if (auto* sp = spPtr[o].load()) if (engine->S.sp[o] != sp) { engine->S.sp[o] = sp; engine->S.spCnt[o] = 0; } // Speech words
}

void WhiskerwaveProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int num = buf.getNumSamples(); blockCounter.fetch_add(1);
    bool hasIn = false; // the audio input, copied before the buffer is cleared (input and output share it)
    if (auto* ib = getBus(true, 0)) if (ib->isEnabled() && getTotalNumInputChannels() > 0 && (size_t) num <= inCL.size()) { const auto in = getBusBuffer(buf, true, 0); if (in.getNumChannels() > 0) { hasIn = true; std::memcpy(inCL.data(), in.getReadPointer(0), sizeof(float) * (size_t) num); std::memcpy(inCR.data(), in.getReadPointer(in.getNumChannels() > 1 ? 1 : 0), sizeof(float) * (size_t) num); } }
    buf.clear();
    if (buf.getNumChannels() < 2) return;
    applyPendingConfig();
    if (wantPanic.exchange(false)) { engine->panic(); fx->wantReset = true; sustain = false; for (int n = 0; n < 128; ++n) keyDown[n] = keySus[n] = false; }
    if (wantHard.exchange(false)) { engine->panic(); syncParams(true); } else syncParams(false);
    blockMidi.clear(); blockMidi.addEvents(midi, 0, num, 0);
    { const juce::SpinLock::ScopedTryLockType l(uiLock); if (l.isLocked() && !uiNotes.isEmpty()) { blockMidi.addEvents(uiNotes, 0, -1, 0); uiNotes.clear(); } }
    { // demo player: steps are sixteenths at the tempo of the pattern, timed in samples
        const bool on = demoOn.load(); const int sel = juce::jlimit(0, juce::jmax(0, (int) demos.size() - 1), demoSel.load());
        if ((!on && demoWas) || (on && sel != demoCur && demoCur >= 0)) { for (int k = 0; k < nDemoHeld; ++k) blockMidi.addEvent(juce::MidiMessage::noteOff(1, demoHeld[k].n), 0); nDemoHeld = 0; }
        if (on && !demos.empty())
        {
            if (!demoWas || sel != demoCur) { demoStep = 0; demoLeft = 0; demoCur = sel; }
            const Demo& D = demos[(size_t) sel]; const double stepLen = sampleRate * 60.0 / D.bpm / 4.0; int at = 0;
            double left = demoLeft;
            while (left < (double) (num - at))
            {
                at += (int) left; const double fr = left - (int) left;
                for (int k = 0; k < nDemoHeld;) { if (demoHeld[k].end <= demoStep) { blockMidi.addEvent(juce::MidiMessage::noteOff(1, demoHeld[k].n), at); demoHeld[k] = demoHeld[--nDemoHeld]; } else ++k; }
                const int st = demoStep % D.len;
                for (auto& e : D.ev) if (e.step == st) for (int q = 0; q < e.n; ++q) { blockMidi.addEvent(juce::MidiMessage::noteOn(1, e.notes[q], e.vel), at); if (nDemoHeld < 64) demoHeld[nDemoHeld++] = { e.notes[q], demoStep + e.dur }; }
                ++demoStep; left = stepLen + fr; // time to the next step, counted from this one
            }
            demoLeft = left - (num - at);
        }
        demoWas = on;
    }
    midiOutBuf.clear(); engine->nOut = 0;
    rollBlock(num);
    const auto& I = idx();
    if (auto* ph = getPlayHead()) if (auto pi = ph->getPosition()) if (auto bpm = pi->getBpm()) if (*bpm > 20) engine->S.pv[I.bpm] = *bpm;
    auto* L = buf.getWritePointer(0); auto* R = buf.getWritePointer(1);
    int pos = 0; const int os = (osNow == 2 && (size_t) num * 2 <= hiL.size()) ? 2 : 1; // a block longer than prepared stays at the host rate (never allocate here)
    if (hasIn && os == 2) for (int i = 0; i < num; i++) { const float nl = i + 1 < num ? inCL[(size_t) i + 1] : inCL[(size_t) i], nr = i + 1 < num ? inCR[(size_t) i + 1] : inCR[(size_t) i]; inHL[(size_t) i * 2] = inCL[(size_t) i]; inHL[(size_t) i * 2 + 1] = (inCL[(size_t) i] + nl) * .5f; inHR[(size_t) i * 2] = inCR[(size_t) i]; inHR[(size_t) i * 2 + 1] = (inCR[(size_t) i] + nr) * .5f; } // the input at the 2x rate (linear)
    auto renderTo = [&](int end) { if (end > pos) { if (os == 2) { engine->outBase = pos * 2; engine->setInput(hasIn ? inHL.data() + pos * 2 : nullptr, hasIn ? inHR.data() + pos * 2 : nullptr); engine->process(hiL.data() + pos * 2, hiR.data() + pos * 2, (end - pos) * 2); } else { engine->outBase = pos; engine->setInput(hasIn ? inCL.data() + pos : nullptr, hasIn ? inCR.data() + pos : nullptr); engine->process(L + pos, R + pos, end - pos); } pos = end; } };
    for (const auto meta : blockMidi)
    {
        renderTo(juce::jmin(num, meta.samplePosition));
        const auto m = meta.getMessage();
        if (m.isNoteOn()) { const int n = m.getNoteNumber(); keyDown[n] = true; keySus[n] = false; engine->noteOn(n, m.getFloatVelocity()); }
        else if (m.isNoteOff()) { const int n = m.getNoteNumber(); keyDown[n] = false; if (sustain) keySus[n] = true; else engine->noteOff(n); }
        else if (m.isSustainPedalOn()) sustain = true;
        else if (m.isSustainPedalOff()) { sustain = false; for (int n = 0; n < 128; ++n) if (keySus[n]) { keySus[n] = false; if (!keyDown[n]) engine->noteOff(n); } }
        else if (m.isAllNotesOff() || m.isAllSoundOff()) { engine->panic(); sustain = false; for (int n = 0; n < 128; ++n) keyDown[n] = keySus[n] = false; }
        else if (m.isPitchWheel()) engine->bendT = (m.getPitchWheelValue() - 8192) / 8192.0;
        else if (m.isController() && m.getControllerNumber() == 1) engine->wheelT = m.getControllerValue() / 127.0;
        else if (m.isChannelPressure()) engine->atT = m.getChannelPressureValue() / 127.0;
    }
    renderTo(num);
    if (os == 2) dec.process(hiL.data(), hiR.data(), L, R, num);
    else if (quality.load() == 2) for (int i = 0; i < num; ++i) { const int rd = (dlyP + 4) & 15; dlyL[dlyP] = L[i]; dlyR[dlyP] = R[i]; L[i] = dlyL[rd]; R[i] = dlyR[rd]; dlyP = (dlyP + 1) & 15; } // live play in High-for-renders: same 12 sample delay as the filter
    { // MIDI out: the roll (added as it plays) and the arp notes as they fired; nothing else goes out
        if (rollMidiOut.load()) for (int i = 0; i < engine->nOut; ++i) { const auto& e = engine->outEv[i]; midiOutBuf.addEvent(e.on ? juce::MidiMessage::noteOn(1, juce::jlimit(0, 127, e.n), (float) juce::jlimit(0.01, 1.0, e.v)) : juce::MidiMessage::noteOff(1, juce::jlimit(0, 127, e.n)), juce::jlimit(0, num - 1, e.pos / os)); }
        engine->nOut = 0; midi.swapWith(midiOutBuf); midiOutBuf.clear();
    }
    { // Surround: moves the sound from the main output to the Rear output (equal power); without a Rear output the main output gets quieter as the knob turns, as the mockup does
        const int si = pidx("surr"); const double sb = si >= 0 ? juce::jlimit(0.0, 1.0, (double) paramValue(si)) : 0.0;
        if (sb > 0) { const float gf = (float) std::cos(sb * juce::MathConstants<double>::halfPi), gr = (float) std::sin(sb * juce::MathConstants<double>::halfPi);
            if (auto* rb = getBus(false, 1)) if (rb->isEnabled()) { auto rear = getBusBuffer(buf, false, 1); if (rear.getNumChannels() >= 2) for (int c = 0; c < 2; ++c) { rear.copyFrom(c, 0, buf, c, 0, num); rear.applyGain(c, 0, num, gr); } }
            buf.applyGain(0, 0, num, gf); buf.applyGain(1, 0, num, gf); } }
    outL = juce::jmax(outL.load() * .9f, buf.getMagnitude(0, 0, num)); outR = juce::jmax(outR.load() * .9f, buf.getMagnitude(1, 0, num)); limGr = (float) engine->limGR;
    seqStepUi = engine->uiStep(); laneStepUi = engine->qStep;
    int vo = 0; for (auto& v : engine->vs()) if (v->active) ++vo; voicesOn = vo;
}

// ---------------------------------------------------------------- patches
void WhiskerwaveProcessor::setParamValue(const juce::String& id, float v) { if (auto* p = apvts.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v)); }
juce::String WhiskerwaveProcessor::freshNodeId() { return "n" + juce::String(++nodeCounter) + "_" + juce::String::toHexString(juce::Random::getSystemRandom().nextInt(0xffffff)); }
NodeP WhiskerwaveProcessor::makeNode(const juce::String& type, const juce::String& id)
{
    const int t = fxTypeByName(type.toStdString()); if (t < 0) return {};
    return fx->newNode(t, (id.isNotEmpty() ? id : freshNodeId()).toRawUTF8());
}
NodeP WhiskerwaveProcessor::nodeFromVar(const juce::var& v)
{
    auto base = makeNode(v["type"].toString(), v["id"].toString()); if (!base) return {};
    auto n = std::make_shared<FxNode>(*base); const FxSpec& sp = kFx[n->type]; auto& st = *n->st;
    st.on = !v.hasProperty("on") || (int) v["on"] != 0;
    if (auto* po = v["p"].getDynamicObject()) for (int i = 0; i < sp.np; ++i) if (po->hasProperty(sp.ps[i].key)) st.p[i] = (float) (double) po->getProperty(sp.ps[i].key);
    if (auto* pa = v["pat"].getArray()) for (int i = 0; i < juce::jmin(16, pa->size()); ++i) st.pat[i] = juce::jlimit(0.f, 1.f, (float) (double) (*pa)[i]);
    if (auto* da = v["dec"].getArray()) for (int i = 0; i < juce::jmin(16, da->size()); ++i) st.dec[i] = juce::jlimit(0.f, 1.f, (float) (double) (*da)[i]);
    if (v.hasProperty("n")) st.nb = juce::jlimit(2, 4, (int) v["n"]);
    if (auto* a = v["so"].getArray()) for (int i = 0; i < juce::jmin(4, a->size()); ++i) st.so[i] = (int) (*a)[i] != 0;
    if (auto* a = v["ms"].getArray()) for (int i = 0; i < juce::jmin(4, a->size()); ++i) st.ms[i] = (int) (*a)[i] != 0;
    if (auto* b = v["bands"].getArray()) for (int j = 0; j < juce::jmin(4, b->size()); ++j) if (auto* l = (*b)[j].getArray()) for (auto& c : *l) if (auto cn = nodeFromVar(c)) n->bands[j].push_back(cn);
    return n;
}
juce::var WhiskerwaveProcessor::nodeToVar(const NodeP& n) const
{
    auto* o = new juce::DynamicObject(); juce::var v(o); const FxSpec& sp = kFx[n->type]; const auto& st = *n->st;
    o->setProperty("id", juce::String(n->id)); o->setProperty("type", sp.type); o->setProperty("on", st.on.load() ? 1 : 0);
    auto* p = new juce::DynamicObject(); for (int i = 0; i < sp.np; ++i) p->setProperty(sp.ps[i].key, (double) st.p[i].load()); o->setProperty("p", juce::var(p));
    if (n->type == FX_tgate) { juce::Array<juce::var> a, d; for (int i = 0; i < 16; ++i) { a.add((double) st.pat[i].load()); d.add((double) st.dec[i].load()); } o->setProperty("pat", a); o->setProperty("dec", d); }
    if (n->type == FX_split)
    {
        o->setProperty("n", st.nb.load()); juce::Array<juce::var> so, ms, bands;
        for (int j = 0; j < 4; ++j) { so.add(st.so[j].load() ? 1 : 0); ms.add(st.ms[j].load() ? 1 : 0); juce::Array<juce::var> l; for (auto& c : n->bands[j]) l.add(nodeToVar(c)); bands.add(l); }
        o->setProperty("so", so); o->setProperty("ms", ms); o->setProperty("bands", bands);
    }
    return v;
}
void WhiskerwaveProcessor::commitSlots()
{
    Config c; { const juce::ScopedLock l(cfgLock); c = cfg; }
    c.slots.clear();
    for (auto& s : slots)
    {
        if (s.b || s.d.startsWith("fx:")) continue;
        const int src = srcIndex(s.s), dst = pidx(s.d.toStdString()); if (src < 0 || dst < 0) continue;
        Slot q; q.src = src; q.dst = dst; q.amt = s.a; q.uni = s.u; q.curve = s.c; q.sm = s.sm; q.via = s.v.isNotEmpty() ? srcIndex(s.v) : -1; c.slots.push_back(q);
    }
    { const juce::ScopedLock l(cfgLock); cfg.slots = c.slots; } cfgDirty = true;
    commitChains(); // FX routes live in the chain snapshot
}
void WhiskerwaveProcessor::commitChains()
{
    std::vector<FxRouteDesc> routes;
    static const std::regex gk("^(bus\\.[a-z0-9]+\\.(vol|pan|s1|s2)|master)$"); // mixer and master targets go to the FX host, which evaluates them once per block
    for (auto& s : slots) if (!s.b && std::regex_match(s.d.toStdString(), gk)) { const int src = srcIndex(s.s); if (src >= 0) routes.push_back({src, "#mix", s.d.toStdString(), (float) s.a, s.u, s.c, s.sm}); }
    for (auto& s : slots) if (!s.b && s.d.startsWith("fx:")) { const int src = srcIndex(s.s); if (src < 0) continue; const auto rest = s.d.substring(3); routes.push_back({src, rest.upToFirstOccurrenceOf(":", false, false).toStdString(), rest.fromFirstOccurrenceOf(":", false, false).toStdString(), (float) s.a, s.u, s.c, s.sm}); }
    fx->publish(chains, routes);
}
void WhiskerwaveProcessor::commitShapes()
{
    const juce::ScopedLock l(cfgLock);
    // a shape longer than the engine holds is resampled, never cut off
    auto fit = [](const std::vector<float>& src, float* dst, int cap) { const int n = (int) src.size(); if (n <= cap) { for (int i = 0; i < n; ++i) dst[i] = src[(size_t) i]; return n; } for (int i = 0; i < cap; ++i) { const double p = (double) i / (cap - 1) * (n - 1); const int a = (int) p; const double f = p - a; dst[i] = (float) (src[(size_t) a] * (1 - f) + src[(size_t) juce::jmin(n - 1, a + 1)] * f); } return cap; };
    for (int j = 0; j < 20; ++j) { cfg.customN[j] = fit(custom[j], cfg.custom[j], 256); if (cfg.customN[j] < 2) { cfg.customN[j] = 32; for (int i = 0; i < 32; ++i) cfg.custom[j][i] = (float) std::sin(i / 32.0 * kTau); } }
    for (int j = 0; j < 16; ++j) cfg.drawN[j] = fit(draw[j], cfg.draw[j], 512);
    cfg.seq = seq; cfgDirty = true;
}

void WhiskerwaveProcessor::applyPatch(const juce::var& st, const juce::String& name)
{
    // parameters: defaults first, then the values the patch holds
    auto* po = st["p"].getDynamicObject();
    for (int i = 0; i < kNumParams; ++i) { const auto& ps = kParams[i]; float v = ps.def; if (po != nullptr && po->hasProperty(ps.key)) v = (float) (double) po->getProperty(ps.key); setParamValue(ps.id, v); }
    for (int o = 0; o < 6; ++o) { const auto k = juce::String("abcdef").substring(o, o + 1); setParamValue(k + "_tab", (float) tableIndex(st["tabs"].getProperty(juce::Identifier(k), "Sine to Saw").toString())); }
    for (int o = 0; o < 6; ++o) setSay(o, st["say"].getProperty(juce::Identifier(juce::String("abcdef").substring(o, o + 1)), "hello world").toString()); // Speech words
    for (int o = 0; o < 6; ++o) { const auto nm = st["smpb"].getProperty(juce::Identifier(juce::String("abcdef").substring(o, o + 1)), {}).toString(); // a built-in sample the preset names
        if (nm.isNotEmpty() && smpPath[o] != "builtin:" + nm) { if (juce::MessageManager::getInstance()->isThisTheMessageThread()) loadBuiltinSample(o, nm); else { auto ok = alive; juce::MessageManager::callAsync([this, ok, o, nm] { if (ok->load()) loadBuiltinSample(o, nm); }); } } }
    if (st.hasProperty("v") && (int) st.getProperty("v", 0) < 10 && ! st.hasProperty("fact")) // v0.8.4: stereo samples; older saves keep playing their samples in mono
        for (const char* o : { "a", "b", "c", "d", "e", "f" }) { const int ci = pidx(std::string(o) + ".sch"); if (ci >= 0) setParamValue(kParams[ci].id, 0.f); }
    if ((int) st.getProperty("v", 0) < 11) // v0.9.8: the HyperSaw engine follows the Style menu; old saves keep its own style
        for (const char* o : { "a", "b", "c", "d", "e", "f" }) { const int ei = pidx(std::string(o) + ".eng"), ui = pidx(std::string(o) + ".us"); if (ei >= 0 && ui >= 0 && (int) paramValue(ei) == 8) setParamValue(kParams[ui].id, 6.f); }
    if ((int) st.getProperty("v", 0) < 9) // v0.8.3: Classic Shape curve; old saves keep their sound
        for (const char* o : { "a", "b", "c", "d", "e", "f" }) { const int ci = pidx(std::string(o) + ".csh"); if (ci < 0) continue; const double c = paramValue(ci); if (c > 0 && c < .5) setParamValue(kParams[ci].id, (float) (std::round(std::cbrt(c * 2) / 2 * 1e6) / 1e6)); }
    if ((int) st.getProperty("v", 0) < 8) // v0.8.2: FM depth is deeper at the top; old saves keep their sound
        for (const char* o : { "a", "b", "c", "d", "e", "f" }) { const int mi = pidx(std::string(o) + ".mm"), ai = pidx(std::string(o) + ".ma"); if (mi < 0 || ai < 0) continue; const int mm = (int) paramValue(mi); const double m = paramValue(ai);
            if ((mm == 1 || mm == 4) && m > 0) { double x = m; for (int i = 0; i < 30; i++) x -= (x + 2 * x * x * x - m) / (1 + 6 * x * x); setParamValue(kParams[ai].id, (float) (std::round(x * 1e6) / 1e6)); } }
    if ((int) st.getProperty("v", 0) < 7 && po != nullptr && (double) po->getProperty("f3.type") != 0.0) // v0.8.1: filter 3 no longer follows F1/F2 on its own; old saves keep their sound (F1 becomes F1+F3 and so on)
        for (const char* k : { "a.rt", "b.rt", "c.rt", "d.rt", "e.rt", "f.rt", "s.srt", "s.rt" }) { const int pi = pidx(k); if (pi >= 0) { const float v = paramValue(pi); if (v >= 1.f && v <= 3.f) setParamValue(kParams[pi].id, v + 4.f); } }
    // modulation routes
    slots.clear();
    if (auto* a = st["slots"].getArray()) for (auto& s : *a) { SlotDesc d; d.s = s["s"].toString(); d.d = s["d"].toString(); d.a = (double) s["a"]; d.u = juce::jlimit(0, 2, (int) s["u"]); d.c = s.hasProperty("c") ? juce::jlimit(0, 3, (int) s["c"]) : 0; d.sm = s.hasProperty("sm") ? juce::jlimit(0.0, 2000.0, (double) s["sm"]) : 0.0; d.b = s.hasProperty("b") && (int) s["b"] != 0; d.v = s.hasProperty("v") ? s["v"].toString() : juce::String(); slots.push_back(d); }
    // FX chains
    for (int c = 0; c < kNChain; ++c) { chains[c].clear(); if (auto* l = st["chains"][busName(c)].getArray()) for (auto& nv : *l) if (auto n = nodeFromVar(nv)) chains[c].push_back(n); }
    if ((int) st.getProperty("v", 0) < 6) // older saves had 4 tracks (A+D, B+E, C+F, Sub+Noise): D, E, F and the noise get copies of the old track's effects and settings
        for (int a = 0; a < 4; ++a)
        {
            const int b = a + 4; chains[b].clear(); int k = 0;
            for (auto& n : chains[a]) { auto v = nodeToVar(n); std::function<void(juce::var&)> reid = [&](juce::var& x) { if (auto* o2 = x.getDynamicObject()) { o2->setProperty("id", juce::String(n->id) + "c" + juce::String(++k)); if (auto* bl = o2->getProperty("bands").getArray()) for (auto& band : *bl) if (auto* nl = band.getArray()) for (auto& nn : *nl) reid(nn); } }; reid(v); if (auto c2 = nodeFromVar(v)) chains[b].push_back(c2); }
            for (const char* k2 : { "vol", "pan", "s1", "s2", "wid", "dest" }) { const int pa = pidx(std::string("bus.t") + std::to_string(a) + "." + k2), pb = pidx(std::string("bus.t") + std::to_string(b) + "." + k2); if (pa >= 0 && pb >= 0) setParamValue(kParams[pb].id, paramValue(pa)); }
            const int pd = pidx(std::string("bus.t") + std::to_string(b) + ".dest"); if (pd >= 0 && paramValue(pd) >= 3) setParamValue(kParams[pd].id, 0.f);
        }
    if (!st["chains"].isObject()) { if (auto n = makeNode("verb")) { n->st->p[kFx[FX_verb].mixIdx] = 1.f; chains[8].push_back(n); } if (auto n = makeNode("delay")) { n->st->p[kFx[FX_delay].mixIdx] = 1.f; chains[9].push_back(n); } }
    // shapes, drawn envelopes, arp steps, macro names
    for (int j = 0; j < 20; ++j) { custom[j].clear(); for (int i = 0; i < 32; ++i) custom[j].push_back((float) std::sin(i / 32.0 * kTau)); }
    if (auto* a = st["custom"].getArray()) for (int j = 0; j < juce::jmin(20, a->size()); ++j) if (auto* r = (*a)[j].getArray()) if (r->size() >= 2) { custom[j].clear(); for (int i = 0; i < juce::jmin(1024, r->size()); ++i) custom[j].push_back((float) (double) (*r)[i]); }
    for (int j = 0; j < 16; ++j) { draw[j].clear(); for (int i = 0; i < 32; ++i) draw[j].push_back((float) (j == 3 ? i / 31.0 : std::exp(-i / 8.0))); }
    if (auto* a = st["draw"].getArray()) for (int j = 0; j < juce::jmin(16, a->size()); ++j) if (auto* r = (*a)[j].getArray()) { bool any = false; for (auto& x : *r) if ((double) x != 0) any = true; if (r->size() > 0 && any) { draw[j].clear(); for (int i = 0; i < juce::jmin(2048, r->size()); ++i) draw[j].push_back((float) (double) (*r)[i]); } }
    seq = ArpSeq();
    if (st["seq"].isObject()) { const auto& q = st["seq"]; seq.len = juce::jlimit(1, 64, (int) q["len"]); auto rd = [&](const juce::var& v, double* dst) { if (auto* a = v.getArray()) for (int i = 0; i < juce::jmin(64, a->size()); ++i) dst[i] = (double) (*a)[i]; }; rd(q["on"], seq.on); rd(q["vel"], seq.vel); rd(q["semi"], seq.semi); rd(q["rat"], seq.rat); if (auto* ln = q["lane"].getArray()) for (int l = 0; l < juce::jmin(4, ln->size()); ++l) rd((*ln)[l], seq.lane[l]); }
    envpts = st["envpts"];
    macroNames.clear(); for (int i = 0; i < 8; ++i) { juce::String nm = "Macro " + juce::String(i + 1); if (auto* a = st["mnames"].getArray()) if (i < a->size() && (*a)[i].toString().isNotEmpty()) nm = (*a)[i].toString(); macroNames.add(nm); }
    // Wave Lab tables and samples
    for (int o = 0; o < 6; ++o)
    {
        const juce::Identifier k(juce::String("abcdef").substring(o, o + 1)); userTab[o].clear(); userTabName[o].clear(); ++userTabVer[o];
        const auto ut = st["utab"][k]; if (ut.isObject()) { juce::MemoryOutputStream mo; if (juce::Base64::convertFromBase64(mo, ut["d"].toString()) && mo.getDataSize() == (size_t) kTableFrames * kTableLen * 2) { userTab[o].resize((size_t) kTableFrames * kTableLen); std::memcpy(userTab[o].data(), mo.getData(), mo.getDataSize()); userTabName[o] = ut["name"].toString(); } }
        auto sp = st["smp"][k].toString(); if (sp.isEmpty() && st["smpb"][k].toString().isNotEmpty()) sp = "builtin:" + st["smpb"][k].toString(); // smpb: a built-in sample named by a mockup preset
        if (sp.isNotEmpty() && sp != smpPath[o]) { if (!loadSamplePath(o, sp)) clearSample(o); } else if (sp.isEmpty() && smp[o]) clearSample(o);
        { const auto se = st["smpe"][k].toString(); if (smp[o] && se != smpEdit[o]) setSampleEdits(o, se); }
    }
    patchName = name; loadedOnce = true; if (!histBusy) { recent.removeString(name); recent.insert(0, name); while (recent.size() > 8) recent.remove(recent.size() - 1); }
    refreshTables(); commitShapes(); commitSlots(); wantHard = true;
    if (!histBusy) histCommit("Load " + name);
    patchChanged.sendChangeMessage();
}
juce::var WhiskerwaveProcessor::capturePatch() const
{
    auto* o = new juce::DynamicObject(); juce::var v(o); o->setProperty("v", 11);
    auto* p = new juce::DynamicObject();
    for (int i = 0; i < kNumParams; ++i) { const float val = rawP[(size_t) i]->load(); if (std::fabs(val - kParams[i].def) > 1.0e-7f) p->setProperty(kParams[i].key, (double) val); }
    o->setProperty("p", juce::var(p));
    { auto* sy = new juce::DynamicObject(); for (int k = 0; k < 6; ++k) sy->setProperty(juce::Identifier(juce::String("abcdef").substring(k, k + 1)), sayText[k]); o->setProperty("say", juce::var(sy)); }
    auto* tb = new juce::DynamicObject(); for (int k = 0; k < 6; ++k) tb->setProperty(juce::Identifier(juce::String("abcdef").substring(k, k + 1)), kTableNames[juce::jlimit(0, kNumTables - 1, (int) rawTab[k]->load())]); o->setProperty("tabs", juce::var(tb));
    juce::Array<juce::var> sl; for (auto& s : slots) { auto* so = new juce::DynamicObject(); so->setProperty("s", s.s); so->setProperty("d", s.d); so->setProperty("a", s.a); so->setProperty("u", s.u); if (s.c) so->setProperty("c", s.c); if (s.sm > 0) so->setProperty("sm", s.sm); if (s.b) so->setProperty("b", 1); if (s.v.isNotEmpty()) so->setProperty("v", s.v); sl.add(juce::var(so)); } o->setProperty("slots", sl);
    auto* ch = new juce::DynamicObject(); for (int c = 0; c < kNChain; ++c) { juce::Array<juce::var> l; for (auto& n : chains[c]) l.add(nodeToVar(n)); ch->setProperty(busName(c), l); } o->setProperty("chains", juce::var(ch));
    juce::Array<juce::var> cu; for (int j = 0; j < 20; ++j) { juce::Array<juce::var> r; for (float x : custom[j]) r.add((double) x); cu.add(r); } o->setProperty("custom", cu);
    juce::Array<juce::var> dr; for (int j = 0; j < 16; ++j) { juce::Array<juce::var> r; for (float x : draw[j]) r.add((double) x); dr.add(r); } o->setProperty("draw", dr);
    auto* sq = new juce::DynamicObject(); sq->setProperty("len", seq.len); auto arr = [&](const double* src) { juce::Array<juce::var> a; for (int i = 0; i < 64; ++i) a.add(src[i]); return juce::var(a); }; sq->setProperty("on", arr(seq.on)); sq->setProperty("vel", arr(seq.vel)); sq->setProperty("semi", arr(seq.semi)); sq->setProperty("rat", arr(seq.rat)); { juce::Array<juce::var> ln; for (auto& l : seq.lane) ln.add(arr(l)); sq->setProperty("lane", ln); } o->setProperty("seq", juce::var(sq));
    juce::Array<juce::var> mn; for (auto& s : macroNames) mn.add(s); o->setProperty("mnames", mn);
    if (!envpts.isVoid()) o->setProperty("envpts", envpts);
    auto* ut = new juce::DynamicObject(); auto* sm = new juce::DynamicObject(); auto* se = new juce::DynamicObject(); bool anyT = false, anyS = false, anyE = false;
    for (int k = 0; k < 6; ++k) { const juce::Identifier id(juce::String("abcdef").substring(k, k + 1));
        if (userTab[k].size() == (size_t) kTableFrames * kTableLen) { auto* e = new juce::DynamicObject(); e->setProperty("name", userTabName[k]); e->setProperty("d", juce::Base64::toBase64(userTab[k].data(), userTab[k].size() * 2)); ut->setProperty(id, juce::var(e)); anyT = true; }
        if (smpPath[k].isNotEmpty()) { sm->setProperty(id, smpPath[k]); anyS = true; if (smpEdit[k].isNotEmpty()) { se->setProperty(id, smpEdit[k]); anyE = true; } } }
    juce::var utv(ut), smv(sm), sev(se); if (anyT) o->setProperty("utab", utv); if (anyS) o->setProperty("smp", smv); if (anyE) o->setProperty("smpe", sev);
    return v;
}
void WhiskerwaveProcessor::loadFactory(int i)
{
    if (numFactory() == 0) { applyPatch(juce::var(new juce::DynamicObject()), "Init"); program = 0; return; }
    program = juce::jlimit(0, numFactory() - 1, i); applyPatch(factory[program], factory[program]["name"].toString());
}
juce::File WhiskerwaveProcessor::userPresetDir() const { return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Studio 87").getChildFile("WhiskerWave").getChildFile("presets"); }
bool WhiskerwaveProcessor::saveUserPreset(const juce::String& name)
{
    const auto dir = userPresetDir(); if (!dir.createDirectory()) return false;
    auto* o = new juce::DynamicObject(); juce::var v(o); o->setProperty("name", name); o->setProperty("state", capturePatch()); if (rollState.isObject()) o->setProperty("roll", rollState);
    const bool ok = dir.getChildFile(juce::File::createLegalFileName(name) + ".wwpreset").replaceWithText(juce::JSON::toString(v, true));
    if (ok) { patchName = name; patchChanged.sendChangeMessage(); } return ok;
}
bool WhiskerwaveProcessor::loadUserPreset(const juce::File& f)
{
    const auto v = juce::JSON::parse(f.loadFileAsString()); if (!v.isObject()) return false;
    const auto st = v.hasProperty("state") ? v["state"] : v; if (!st.isObject()) return false;
    applyPatch(st, v.getProperty("name", f.getFileNameWithoutExtension()).toString()); return true;
}

// ---------------------------------------------------------------- Wave Lab tables and samples
void WhiskerwaveProcessor::setUserTable(int o, std::vector<int16_t> frames, const juce::String& name)
{ if (o < 0 || o > 5 || frames.size() != (size_t) kTableFrames * kTableLen) return; userTab[o] = std::move(frames); userTabName[o] = name; ++userTabVer[o]; refreshTables(); }
void WhiskerwaveProcessor::clearUserTable(int o) { if (o < 0 || o > 5) return; userTab[o].clear(); userTabName[o].clear(); ++userTabVer[o]; refreshTables(); }
const int16_t* WhiskerwaveProcessor::tableData(int o) const { o = juce::jlimit(0, 5, o); return userTab[o].size() == (size_t) kTableFrames * kTableLen ? userTab[o].data() : tables.source((int) rawTab[o]->load()); }
juce::String WhiskerwaveProcessor::tableName(int o) const { o = juce::jlimit(0, 5, o); return userTab[o].empty() ? juce::String(kTableNames[juce::jlimit(0, kNumTables - 1, (int) rawTab[o]->load())]) : (userTabName[o].isNotEmpty() ? userTabName[o] : juce::String("My table")); }
// ---------------------------------------------------------------- sampler
// note name in a file name, scientific pitch (C4 = MIDI 60): "Piano C#3.wav" -> 49; -1 when there is none. Same rules as smpNoteFromName in the mockup.
static int smpNoteFromName(const juce::String& nm)
{
    const std::string b = nm.upToLastOccurrenceOf(".", false, false).isNotEmpty() && nm.containsChar('.') ? nm.upToLastOccurrenceOf(".", false, false).toStdString() : nm.toStdString();
    auto letter = [](char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); };
    int last = -1; size_t from = 0;
    for (size_t i = 0; i < b.size(); ++i)
    {
        if (i < from) continue; const char c = (char) std::tolower((unsigned char) b[i]); if (c < 'a' || c > 'g') continue;
        if (i > 0 && (letter(b[i - 1]) || i - 1 < from)) continue;
        size_t q = i + 1; int acc = 0; auto tryNum = [&](size_t at, int& oct, size_t& end) { size_t k = at; bool neg = false; if (k < b.size() && b[k] == '-') { neg = true; ++k; } if (k < b.size() && std::isdigit((unsigned char) b[k]) && !(k + 1 < b.size() && std::isdigit((unsigned char) b[k + 1]))) { oct = (b[k] - '0') * (neg ? -1 : 1); end = k + 1; return true; } return false; };
        int oct = 0; size_t end = 0; bool ok = false;
        if (q < b.size() && (b[q] == '#' || b[q] == 'b' || b[q] == 's') && tryNum(q + 1, oct, end)) { acc = b[q] == 'b' ? -1 : 1; ok = true; }
        else if (tryNum(q, oct, end)) ok = true;
        if (!ok) continue;
        static const int pcs[7] = { 9, 11, 0, 2, 4, 5, 7 }; const int n = (oct + 1) * 12 + pcs[c - 'a'] + acc; last = n >= 0 && n <= 127 ? n : -1; from = end; i = end - 1;
    }
    return last;
}
bool WhiskerwaveProcessor::loadSample(int o, const juce::File& f) { juce::Array<juce::File> a; a.add(f); return loadSampleFiles(o, a); }
bool WhiskerwaveProcessor::loadSampleFiles(int o, const juce::Array<juce::File>& files)
{
    if (o < 0 || o > 5) return false;
    for (const auto& f : files) if (f.hasFileExtension("sfz")) return loadSfz(o, f); // an SFZ map wins; a SoundFont needs a preset, picked in the editor
    struct Z { whisker::SZone z; juce::String name; }; std::vector<Z> zs; juce::StringArray paths;
    for (const auto& f : files)
    {
        if (zs.size() >= 64 || !f.existsAsFile() || f.hasFileExtension("sf2;sf3")) continue;
        std::unique_ptr<juce::AudioFormatReader> rd(formats.createReaderFor(f)); if (rd == nullptr || rd->lengthInSamples < 16) continue;
        const int n = (int) juce::jmin<juce::int64>(rd->lengthInSamples, (juce::int64) (rd->sampleRate * 20)); // at most 20 seconds
        juce::AudioBuffer<float> b((int) juce::jmax<unsigned>(1, rd->numChannels), n); rd->read(&b, 0, n, 0, true, true);
        Z z; z.name = f.getFileName(); z.z.sr = rd->sampleRate; z.z.d.resize((size_t) n);
        for (int i = 0; i < n; ++i) { float v = 0; for (int c = 0; c < b.getNumChannels(); ++c) v += b.getSample(c, i); z.z.d[(size_t) i] = b.getNumChannels() > 1 ? (b.getNumChannels() == 2 ? v * .5f : v / (float) b.getNumChannels()) : v; }
        if (b.getNumChannels() > 1) { z.z.sd.resize((size_t) n); for (int i = 0; i < n; ++i) z.z.sd[(size_t) i] = (b.getSample(0, i) - b.getSample(1, i)) * .5f; } // the side, for stereo playback
        { double a, b; if (sfmt::wavLoop(*rd, a, b) && b <= n) { z.z.ls = a; z.z.le = b; } } // a WAV with its own loop (smpl chunk) keeps it
        const int nm = smpNoteFromName(z.name); if (nm >= 0) z.z.root = nm; else { const double p = whisker::smpDetect(z.z.d.data(), n, z.z.sr); if (p >= 0) { z.z.root = (int) std::lround(p); z.z.tune = (double) std::lround((p - z.z.root) * 100); } }
        z.z.root = juce::jlimit(0, 127, z.z.root); zs.push_back(std::move(z)); paths.add(f.getFullPathName());
    }
    if (zs.empty()) return false;
    std::stable_sort(zs.begin(), zs.end(), [](const Z& a, const Z& b) { return a.z.root != b.z.root ? a.z.root < b.z.root : a.name.compare(b.name) < 0; });
    std::vector<int> roots; for (auto& z : zs) if (roots.empty() || roots.back() != z.z.root) roots.push_back(z.z.root);
    for (size_t i = 0; i < roots.size(); ++i) { // key ranges meet halfway between the roots; files on the same root share the velocity range
        const int r = roots[i], lo = i ? (int) std::floor((roots[i - 1] + r) / 2.0) + 1 : 0, hi = i + 1 < roots.size() ? (int) std::floor((r + roots[i + 1]) / 2.0) : 127;
        std::vector<Z*> L; for (auto& z : zs) if (z.z.root == r) L.push_back(&z);
        for (size_t j = 0; j < L.size(); ++j) { L[j]->z.lo = lo; L[j]->z.hi = hi; L[j]->z.vlo = (int) std::lround(j * 128.0 / L.size()); L[j]->z.vhi = (int) std::lround((j + 1) * 128.0 / L.size()) - 1; }
    }
    auto s = std::make_shared<whisker::Sample>(); for (auto& z : zs) s->z.push_back(std::move(z.z));
    s->name = (files.size() > 1 ? juce::String((int) s->z.size()) + " samples" : files[0].getFileNameWithoutExtension()).toStdString();
    installSample(o, s, paths.joinIntoString("\n")); return true;
}
void WhiskerwaveProcessor::installSample(int o, std::shared_ptr<whisker::Sample> s, const juce::String& path)
{
    if (path != smpPath[o]) smpEdit[o].clear(); // a new sound starts with no edits
    smpRaw[o] = s; if (smpEdit[o].isNotEmpty()) s = std::make_shared<whisker::Sample>(whisker::smpApplyEdits(*s, smpEdit[o].toStdString()));
    if (smp[o]) smpGrave.push_back({ smp[o], blockCounter.load() }); smp[o] = s; smpPath[o] = path; smpPtr[o].store(s.get()); ++smpVer;
}
void WhiskerwaveProcessor::setSampleEdits(int o, const juce::String& edits)
{
    if (o < 0 || o > 5 || !smpRaw[o]) return; smpEdit[o] = edits; auto s = std::make_shared<whisker::Sample>(whisker::smpApplyEdits(*smpRaw[o], edits.toStdString()));
    if (smp[o]) smpGrave.push_back({ smp[o], blockCounter.load() }); smp[o] = s; smpPtr[o].store(s.get()); ++smpVer;
}
juce::StringArray WhiskerwaveProcessor::builtinSampleNames() const { return { "Dance Piano", "Synth Pizz", "Aah Stab" }; }
bool WhiskerwaveProcessor::loadBuiltinSample(int o, const juce::String& name)
{
    if (o < 0 || o > 5) return false;
    const auto* bin = (const unsigned char*) WhiskerBinary::wwsamples_bin; const size_t size = (size_t) WhiskerBinary::wwsamples_binSize;
    if (size < 12 || std::memcmp(bin, "S87I", 4) != 0) return false;
    auto rd32 = [&](size_t at) { return (uint32_t) bin[at] | ((uint32_t) bin[at + 1] << 8) | ((uint32_t) bin[at + 2] << 16) | ((uint32_t) bin[at + 3] << 24); };
    const uint32_t jl = rd32(8); if (12 + (size_t) jl > size) return false;
    const auto j = juce::JSON::parse(juce::String::fromUTF8((const char*) bin + 12, (int) jl)); size_t pos = 12 + jl;
    juce::FlacAudioFormat flac;
    if (auto* ins = j["instruments"].getArray())
        for (const auto& in : *ins)
        {
            auto* zl = in["zones"].getArray(); if (zl == nullptr) continue;
            const bool mine = in["name"].toString() == name; std::shared_ptr<whisker::Sample> s; if (mine) s = std::make_shared<whisker::Sample>();
            for (const auto& z : *zl)
            {
                if (pos + 4 > size) return false; const uint32_t n = rd32(pos); const size_t at = pos + 4; pos = at + n; if (pos > size) return false;
                if (!mine) continue;
                std::unique_ptr<juce::AudioFormatReader> rd(flac.createReaderFor(new juce::MemoryInputStream(bin + at, n, false), true)); if (rd == nullptr) continue;
                const int len = (int) rd->lengthInSamples; juce::AudioBuffer<float> b(1, len); rd->read(&b, 0, len, 0, true, false);
                whisker::SZone Z; Z.sr = rd->sampleRate; Z.d.assign(b.getReadPointer(0), b.getReadPointer(0) + len); Z.root = (int) z["root"]; Z.tune = (double) z["tune"];
                Z.lo = (int) z["lo"]; Z.hi = (int) z["hi"]; Z.vlo = (int) z["vlo"]; Z.vhi = z.hasProperty("vhi") ? (int) z["vhi"] : 127; Z.ls = (double) z["ls"]; Z.le = (double) z["le"]; s->z.push_back(std::move(Z));
            }
            if (mine) { if (s->z.empty()) return false; s->name = name.toStdString(); installSample(o, s, "builtin:" + name); return true; }
        }
    return false;
}
juce::StringArray WhiskerwaveProcessor::soundFontPresets(const juce::File& f, juce::Array<int>& index) const
{
    juce::StringArray names; sfmt::SF2 F; if (!F.load(f)) return names;
    for (auto& p : F.presets) { names.add(juce::String(p.bank).paddedLeft('0', 3) + ":" + juce::String(p.prog).paddedLeft('0', 3) + "  " + p.name); index.add(p.i); }
    return names;
}
void WhiskerwaveProcessor::loopOnIfNeeded(int o, const whisker::Sample& s) // a SoundFont or SFZ with loops turns the oscillator Loop on, as the mockup does
{
    bool any = false; for (auto& z : s.z) any = any || !z.nl; const auto k = juce::String("abcdef").substring(o, o + 1);
    if (any && (int) paramValue(idx().osc[o].sloop) == 0 && juce::MessageManager::getInstance()->isThisTheMessageThread()) setParamValue(k + "_sloop", 1.f);
}
bool WhiskerwaveProcessor::loadSoundFont(int o, const juce::File& f, int preset)
{
    if (o < 0 || o > 5) return false; sfmt::SF2 F; if (!F.load(f)) return false; auto zs = F.load(preset); if (zs.empty()) return false;
    auto s = std::make_shared<whisker::Sample>(); s->z = std::move(zs); s->name = F.phdr[(size_t) preset].name.toStdString(); loopOnIfNeeded(o, *s);
    installSample(o, s, "sf2:" + juce::String(preset) + ":" + f.getFullPathName()); return true;
}
bool WhiskerwaveProcessor::loadSfz(int o, const juce::File& f)
{
    if (o < 0 || o > 5) return false; auto zs = sfmt::sfzLoad(f, formats); if (zs.empty()) return false;
    auto s = std::make_shared<whisker::Sample>(); s->z = std::move(zs); s->name = f.getFileNameWithoutExtension().toStdString(); loopOnIfNeeded(o, *s);
    installSample(o, s, f.getFullPathName()); return true;
}
bool WhiskerwaveProcessor::loadSamplePath(int o, const juce::String& spec)
{
    if (spec.startsWith("builtin:")) return loadBuiltinSample(o, spec.substring(8));
    if (spec.startsWith("sf2:")) { const auto r = spec.substring(4); return loadSoundFont(o, juce::File(r.fromFirstOccurrenceOf(":", false, false)), r.upToFirstOccurrenceOf(":", false, false).getIntValue()); }
    juce::Array<juce::File> fs; for (auto& p : juce::StringArray::fromLines(spec)) if (p.isNotEmpty()) fs.add(juce::File(p)); return loadSampleFiles(o, fs);
}
void WhiskerwaveProcessor::clearSample(int o) { if (o < 0 || o > 5) return; smpRaw[o].reset(); smpEdit[o].clear(); smpPtr[o].store(nullptr); if (smp[o]) smpGrave.push_back({ smp[o], blockCounter.load() }); smp[o].reset(); smpPath[o].clear(); ++smpVer; }

// ---------------------------------------------------------------- undo history
void WhiskerwaveProcessor::histCommit(const juce::String& label)
{
    if (histBusy) return; const auto st = capturePatch(); const auto txt = juce::JSON::toString(st, true); const juce::int64 key = txt.hashCode64();
    if (histPos >= 0 && histPos < (int) hist.size() && hist[(size_t) histPos].key == key) return;
    juce::String lab = label;
    if (lab.isEmpty())
    {
        lab = "Change";
        if (histPos >= 0 && histPos < (int) hist.size())
        {
            const auto& prev = hist[(size_t) histPos].st; auto* a = prev["p"].getDynamicObject(); auto* b = st["p"].getDynamicObject(); int nd = 0; juce::String first;
            for (int i = 0; i < kNumParams && a != nullptr && b != nullptr; ++i) { const juce::Identifier k(kParams[i].key); const double x = a->hasProperty(k) ? (double) a->getProperty(k) : (double) kParams[i].def, y = b->hasProperty(k) ? (double) b->getProperty(k) : (double) kParams[i].def; if (std::fabs(x - y) > 1.0e-7) { if (nd++ == 0) first = juce::String(kParams[i].label) + " (" + kParams[i].key + ")"; } }
            if (nd == 1) lab = first; else if (nd > 1) lab = first + " and " + juce::String(nd - 1) + " more";
            else if (juce::JSON::toString(prev["chains"], true) != juce::JSON::toString(st["chains"], true)) lab = "Effects";
            else if (juce::JSON::toString(prev["slots"], true) != juce::JSON::toString(st["slots"], true)) lab = "Modulation";
            else if (juce::JSON::toString(prev["utab"], true) != juce::JSON::toString(st["utab"], true)) lab = "Wave Lab";
            else lab = "Shape or steps";
        }
    }
    if (histPos + 1 < (int) hist.size()) hist.erase(hist.begin() + histPos + 1, hist.end());
    Hist h; h.label = lab; h.time = juce::Time::getCurrentTime().toString(false, true, true, true); h.name = patchName; h.st = st; h.key = key; hist.push_back(h);
    if (hist.size() > 60) hist.erase(hist.begin()); histPos = (int) hist.size() - 1;
}
void WhiskerwaveProcessor::histJump(int i)
{ if (i < 0 || i >= (int) hist.size()) return; histBusy = true; const auto h = hist[(size_t) i]; applyPatch(h.st, h.name); histBusy = false; histPos = i; }
bool WhiskerwaveProcessor::undo() { histCommit(); if (histPos <= 0) return false; histJump(histPos - 1); return true; }
bool WhiskerwaveProcessor::redo() { if (histPos + 1 >= (int) hist.size()) return false; histJump(histPos + 1); return true; }

// ---------------------------------------------------------------- settings (one small file next to the presets; nothing leaves the computer)
void WhiskerwaveProcessor::loadSettings() { settings = juce::JSON::parse(userPresetDir().getSiblingFile("settings.json")); if (!settings.isObject()) settings = juce::var(new juce::DynamicObject()); }
void WhiskerwaveProcessor::saveSettings() { const auto f = userPresetDir().getSiblingFile("settings.json"); if (f.getParentDirectory().createDirectory()) f.replaceWithText(juce::JSON::toString(settings, false)); }
void WhiskerwaveProcessor::setSetting(const juce::Identifier& k, const juce::var& v) { if (auto* o = settings.getDynamicObject()) { o->setProperty(k, v); saveSettings(); } }
bool WhiskerwaveProcessor::isFav(const juce::String& name) const { if (auto* a = settings["fav"].getArray()) return a->contains(juce::var(name)); return false; }
void WhiskerwaveProcessor::toggleFav(const juce::String& name)
{ juce::Array<juce::var> a; if (auto* old = settings["fav"].getArray()) a = *old; if (a.contains(juce::var(name))) a.removeAllInstancesOf(juce::var(name)); else a.add(name); setSetting("fav", a); }


// ---------------------------------------------------------------- preset library
static juce::StringArray autoTagsOf(const juce::var& f)
{
    juce::StringArray t; auto add = [&](const char* s) { t.addIfNotAlreadyThere(s); };
    juce::StringArray ty; if (auto* o = f["chains"].getDynamicObject()) for (auto& kv : o->getProperties()) if (auto* a = kv.value.getArray()) for (auto& n : *a) ty.add(n["type"].toString());
    auto has = [&](const char* s) { return ty.contains(s); };
    const auto P = f["p"]; auto pv = [&](const char* k, double d) { return P.hasProperty(k) ? (double) P[k] : d; };
    const juce::String gen = f["genre"].toString(), nm = f["name"].toString(), type = f["type"].toString();
    auto gAny = [&](std::initializer_list<const char*> l) { for (auto* s : l) if (gen.contains(s)) return true; return false; };
    if (pv("vmode", 0) == 1) add("Mono"); if (pv("a.uv", 1) >= 5 || has("image")) add("Wide");
    if (auto* sl = f["slots"].getArray()) for (auto& s : *sl) { const auto sid = s["s"].toString(), d = s["d"].toString(); if (sid.length() == 2 && sid[0] == 'l' && juce::CharacterFunctions::isDigit(sid[1]) && (d.contains("pos") || d.contains("w1a") || d.contains("w2a"))) { add("Evolving"); break; } }
    if (P.hasProperty("f1.cut")) { const double c = P["f1.cut"]; if (c > 4000) add("Bright"); if (c < 1500) add("Dark"); }
    if (has("dist") || has("crush") || gAny({ "Rawstyle", "Dubstep", "Hardstyle", "Industrial" })) add("Aggressive");
    if (pv("e1.a", 0) > 200) add("Soft"); if (type == "Pluck") add("Plucky"); if (pv("s.sub", 0) != 0) add("Sub");
    if (has("tgate") || type == "Arp") add("Rhythmic"); if (has("verb")) add("Spacey"); if (has("delay")) add("Echo");
    if (has("vowel") || gen.contains("Vocal")) add("Vocal"); if ((gen + nm).contains("Lo-Fi") || (gen + nm).contains("Vintage")) add("Lo-Fi");
    if (gen.contains("Ambient") || gen.contains("Cinematic")) add("Cinematic");
    return t;
}
std::vector<WhiskerwaveProcessor::PresetRow> WhiskerwaveProcessor::allPresets() const
{
    std::vector<PresetRow> out; const auto M = settings["meta"];
    for (int i = 0; i < numFactory(); ++i)
    {
        const auto f = factory[i]; const auto m = M[juce::Identifier(f["name"].toString())]; PresetRow r; r.name = f["name"].toString(); r.idx = i;
        r.type = m.hasProperty("type") ? m["type"].toString() : f["type"].toString(); r.genre = m.hasProperty("genre") ? m["genre"].toString() : f["genre"].toString();
        if (auto* a = m["tags"].getArray()) { for (auto& v : *a) r.tags.add(v.toString()); } else r.tags = autoTagsOf(f);
        r.rating = m.hasProperty("rating") ? (int) m["rating"] : ((r.name == "Pulse Sweep Arp" || r.name == "Simple Wonder") ? 5 : 0); r.note = m.hasProperty("note") ? m["note"].toString() : (r.name == "Simple Wonder" ? juce::String("Init with the wavetable at 26% (a little way from sine toward saw) and 3 unison voices. Simple, warm and wide. A good starting point for leads, pads and chords.") : juce::String());
        r.start = (bool) f["start"]; r.fav = isFav(r.name) || (! settings.hasProperty("fav") && (r.name == "Pulse Sweep Arp" || r.name == "Simple Wonder")); out.push_back(r);
    }
    auto files = userPresetDir().findChildFiles(juce::File::findFiles, false, "*.wwpreset"); files.sort();
    for (int i = 0; i < files.size(); ++i)
    {
        PresetRow r; r.name = files[i].getFileNameWithoutExtension(); r.user = true; r.idx = i; r.file = files[i]; r.added = files[i].getCreationTime().toMilliseconds(); const auto m = M[juce::Identifier(r.name)];
        r.type = m.hasProperty("type") ? m["type"].toString() : "Lead"; r.genre = m.hasProperty("genre") ? m["genre"].toString() : "My preset";
        if (auto* a = m["tags"].getArray()) for (auto& v : *a) r.tags.add(v.toString());
        r.rating = (int) m["rating"]; r.note = m["note"].toString(); r.fav = isFav(r.name); out.push_back(r);
    }
    return out;
}
void WhiskerwaveProcessor::setMetaProp(const juce::String& name, const juce::Identifier& key, const juce::var& v)
{
    auto* so = settings.getDynamicObject(); if (so == nullptr) return;
    juce::var meta = settings["meta"]; if (! meta.isObject()) meta = juce::var(new juce::DynamicObject());
    juce::var one = meta[juce::Identifier(name)]; auto* oo = new juce::DynamicObject(); if (auto* old = one.getDynamicObject()) for (auto& kv : old->getProperties()) oo->setProperty(kv.name, kv.value);
    oo->setProperty(key, v); meta.getDynamicObject()->setProperty(name, juce::var(oo)); setSetting("meta", meta);
}
bool WhiskerwaveProcessor::deleteUserPreset(const juce::String& name)
{
    const auto f = userPresetDir().getChildFile(juce::File::createLegalFileName(name) + ".wwpreset"); const bool ok = f.deleteFile();
    if (auto* m = settings["meta"].getDynamicObject()) { m->removeProperty(name); saveSettings(); }
    if (isFav(name)) toggleFav(name); return ok;
}
bool WhiskerwaveProcessor::renameUserPreset(const juce::String& from, const juce::String& to)
{
    const auto d = userPresetDir(); const auto f = d.getChildFile(juce::File::createLegalFileName(from) + ".wwpreset"), g2 = d.getChildFile(juce::File::createLegalFileName(to) + ".wwpreset");
    if (! f.existsAsFile() || g2.existsAsFile() || to.trim().isEmpty()) return false;
    auto v = juce::JSON::parse(f.loadFileAsString()); if (auto* o = v.getDynamicObject()) o->setProperty("name", to);
    if (! g2.replaceWithText(juce::JSON::toString(v, true))) return false; f.deleteFile();
    const auto m = settings["meta"][juce::Identifier(from)]; if (m.isObject()) { if (auto* d2 = m.getDynamicObject()) for (auto& kv : d2->getProperties()) setMetaProp(to, kv.name, kv.value); if (auto* mm = settings["meta"].getDynamicObject()) { mm->removeProperty(from); saveSettings(); } }
    if (isFav(from)) { toggleFav(from); toggleFav(to); } if (patchName == from) { patchName = to; patchChanged.sendChangeMessage(); } return true;
}
juce::String WhiskerwaveProcessor::freshUserName(const juce::String& base) const
{
    auto taken = [&](const juce::String& n) { return userPresetDir().getChildFile(juce::File::createLegalFileName(n) + ".wwpreset").existsAsFile(); };
    juce::String n = base; for (int i = 2; taken(n); ++i) n = base + " " + juce::String(i); return n;
}

// piano roll player for one block: own tempo, or Sync (DAW tempo, and while the DAW plays the roll follows its bar position); writes into blockMidi
void WhiskerwaveProcessor::rollBlock(int num)
{ // piano roll player: ticks are 1/24 beat. Own tempo, or Sync: DAW tempo, and while the DAW plays the roll follows its bar position
        double hostBpm = 0, ppq = 0; bool hostPlay = false, hasPpq = false;
        if (auto* ph = getPlayHead()) if (auto pi = ph->getPosition()) { if (auto b = pi->getBpm()) hostBpm = *b; hostPlay = pi->getIsPlaying(); if (auto q = pi->getPpqPosition()) { ppq = *q; hasPpq = true; } }
        const bool sync = rollSync.load(), drive = sync && hostPlay && hasPpq && hostBpm > 20;
        auto releaseAll = [this](int at) { for (int k = 0; k < nRollHeld; ++k) rollEmit(juce::MidiMessage::noteOff(1, rollHeld[k].n), at); nRollHeld = 0; if (rollLastLv[1] >= 0 && std::abs(rollLastLv[1] - .5f) > 1.0e-4f) rollEmit(juce::MidiMessage::pitchWheel(1, 8192), at); for (auto& x : rollLastLv) x = -1; };
        if (rollFlush.exchange(false)) { for (int k = 0; k < nRollHeld; ++k) rollEmit(juce::MidiMessage::noteOff(1, rollHeld[k].n), 0); nRollHeld = 0; } // new MIDI while playing (Keep playing)
        if (!drive && rollHostWas) { releaseAll(0); rollPos.store(0); rollHostK = -1000000; }
        const bool on = rollOn.load() && !drive;
        if (!on && rollWas) { releaseAll(0); if (!drive) rollPos.store(0); rollPend.store(-1); }
        if (drive)
        {
            if (!rollHostWas) { rollOn.store(false); releaseAll(0); rollKOff = 0; }
            const juce::SpinLock::ScopedTryLockType rl(rollLock);
            if (rl.isLocked())
            {
                const double spt = sampleRate * 60.0 / hostBpm / 24.0; const double k0 = ppq * 24.0;
                long long k = (long long) std::ceil(k0 - 1.0e-7);
                if (rollHostK > -1000000) { if (k == rollHostK) ++k; else if (k > rollHostK + 1 || k < rollHostK) { releaseAll(0); rollKOff = 0; } } // same tick again (rounding): skip it; the DAW jumped: start clean
                for (; ; ++k) { const double off = ((double) k - k0) * spt; if (std::lround(off) >= num) break; if (k >= 0) rollTick((int) k, juce::jlimit(0, num - 1, (int) std::lround(off)), true); rollHostK = (int) k; }
            }
        }
        else if (on)
        {
            if (!rollWas) { rollK = 0; rollLeft = 0; nRollHeld = 0; rollKOff = 0; for (auto& x : rollLastLv) x = -1; }
            const juce::SpinLock::ScopedTryLockType rl(rollLock);
            if (rl.isLocked())
            {
                const double bpm = juce::jlimit(20.0, 400.0, sync ? (hostBpm > 20 ? hostBpm : (double) engine->S.pv[idx().bpm]) : (double) rollBpm.load()); const double tickLen = sampleRate * 60.0 / bpm / 24.0; int at = 0; double left = rollLeft;
                while (left < (double) (num - at))
                {
                    at += (int) left; const double fr = left - (int) left;
                    if (!rollTick(rollK, at, false)) { releaseAll(at); rollOn.store(false); rollPos.store(0); left = 1.0e9; break; }
                    ++rollK; left = tickLen + fr;
                }
                rollLeft = left > 1.0e8 ? 0 : left - (num - at);
            }
        }
        rollWas = on && rollOn.load(); rollHostWas = drive; rollHost.store(drive);
    }

// Development aid (WW_ROLLTEST): plays the roll offline with a fake DAW and lists the notes it sends, so timing and sync can be checked without a host
// Development aid (WW_SMPTEST): file-name notes, then each built-in instrument played at a few keys with the pitch of the output measured
// Development aid (WW_HQTEST=<dir>): the whole plugin renders one held high note with fold warp in Normal, High and High-for-renders (live), writes raw floats for analysis, prints levels and latency
juce::String WhiskerwaveProcessor::hqSelfTest(const juce::String& dir)
{
    juce::String out;
    for (int q : { 0, 1, 2, 3 }) // 3: High-for-renders while the host renders offline
    {
        WhiskerwaveProcessor P; P.setQuality(q == 3 ? 2 : q); if (q == 3) P.setNonRealtime(true); P.prepareToPlay(48000, 512);
        for (auto kv : { std::pair<const char*, float> { "a_uv", 1.f }, { "a_w1", 9.f }, { "a_w1a", .7f }, { "a_anl", 0.f }, { "a_rnd", 0.f }, { "lim", 0.f } }) P.setParamValue(kv.first, kv.second);
        P.syncParams(true); P.timerCallback();
        juce::AudioBuffer<float> b(2, 512); std::vector<float> all; juce::MidiBuffer m;
        for (int k = 0; k < 188; ++k) { m.clear(); if (k == 0) m.addEvent(juce::MidiMessage::noteOn(1, 96, (juce::uint8) 100), 100); P.processBlock(b, m); for (int i = 0; i < 512; ++i) all.push_back(b.getSample(0, i)); }
        int first = 0; while (first < (int) all.size() && std::abs(all[(size_t) first]) < 1e-4f) ++first;
        double e = 0; for (size_t i = 24000; i < all.size(); ++i) e += (double) all[i] * all[i];
        out << "quality " << q << ": latency " << P.getLatencySamples() << ", first sound at sample " << first << ", rms " << juce::String(10 * std::log10(e / (all.size() - 24000) + 1e-30), 2) << " dB\n";
        juce::File(dir).getChildFile("hq" + juce::String(q) + ".f32").replaceWithData(all.data(), all.size() * sizeof(float));
    }
    return out;
}
// Development aid (WW_SFDUMP=<file.sf2, .sf3 or .sfz>): the zones the loaders make from any file, to compare with the mockup's loaders
juce::String WhiskerwaveProcessor::sfDump(const juce::String& path)
{
    juce::String out; const juce::File f(path);
    if (f.hasFileExtension("sfz")) return "sfz\n" + sfmt::zoneSummary(sfmt::sfzLoad(f, formats));
    sfmt::SF2 F; if (!F.load(f)) return "not read\n";
    out << "presets "; for (size_t i = 0; i < F.presets.size(); ++i) out << (i ? ", " : "") << F.presets[i].bank << ":" << F.presets[i].prog << " " << F.presets[i].name << " #" << F.presets[i].i; out << "\n";
    for (auto& p : F.presets) out << "preset " << p.name << "\n" << sfmt::zoneSummary(F.load(p.i));
    return out;
}
// Development aid (WW_SFTEST=<tests/fixtures>): the zones the loaders make, in the same form as smpZoneSummary in the mockup
juce::String WhiskerwaveProcessor::sfSelfTest(const juce::String& dir)
{
    juce::String out; const juce::File d(dir); sfmt::SF2 F;
    if (!F.load(d.getChildFile("test.sf2"))) return "test.sf2 not read\n";
    out << "presets "; for (size_t i = 0; i < F.presets.size(); ++i) out << (i ? ", " : "") << F.presets[i].bank << ":" << F.presets[i].prog << " " << F.presets[i].name << " #" << F.presets[i].i; out << "\n";
    for (auto& p : F.presets) out << "preset " << p.name << "\n" << sfmt::zoneSummary(F.load(p.i));
    out << "sfz\n" << sfmt::zoneSummary(sfmt::sfzLoad(d.getChildFile("sfz/test.sfz"), formats));
    { // play them: the pitch heard
        struct T { int src; int note; double vel; }; WhiskerwaveProcessor P;
        for (auto t : { T { 0, 69, .5 }, T { 0, 69, .95 }, T { 0, 40, .5 }, T { 1, 48, .5 }, T { 1, 60, .5 } })
        {
            const bool ok = t.src == 0 ? P.loadSoundFont(0, d.getChildFile("test.sf2"), 0) : P.loadSfz(0, d.getChildFile("sfz/test.sfz")); if (!ok) { out << "load failed\n"; continue; }
            whisker::Engine e(48000); auto sp = [&](const char* k, double v) { const int i = pidx(k); if (i >= 0) e.setParam(i, v); };
            sp("a.eng", 1); sp("a.uv", 1); sp("a.anl", 0); sp("a.rnd", 0); sp("a.sloop", 1); sp("b.on", 0); sp("c.on", 0); sp("lim", 0); e.S.smp[0] = P.smp[0].get();
            e.noteOn(t.note, t.vel); const int N = 24000; std::vector<float> L((size_t) N), R((size_t) N); for (int b = 0; b + 480 <= N; b += 480) e.process(&L[(size_t) b], &R[(size_t) b], 480);
            out << (t.src == 0 ? "sf2" : "sfz") << " key " << t.note << " vel " << t.vel << ": heard " << juce::String(whisker::smpDetect(L.data(), N, 48000), 2) << "\n";
        }
    }
    for (auto ext : { "wav", "aiff", "flac", "ogg", "mp3" }) { std::unique_ptr<juce::AudioFormatReader> rd(formats.createReaderFor(d.getChildFile("formats/t." + juce::String(ext)))); out << "format " << ext << ": " << (rd ? "ok" : "no") << "\n"; }
    return out;
}
// Development aid (WW_SEEDTEST): the seed targets, compared with seedDump in the mockup
// Development aid (WW_PMEASURE=<name filter or *>, WW_PMDIR=<dir for .f32 renders>): renders factory presets through the whole plugin
// (samples, FX chains, mixer, limiter) and prints level and balance numbers used to check that presets are mix ready.
juce::String WhiskerwaveProcessor::presetMeasure(const juce::String& filter, const juce::String& dir)
{
    juce::String out; const double sr = 48000; const int B = 512;
    struct BQ { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0; double run(double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; } };
    auto mk = [&](int t, double f, double q) { BQ b; const double w = 2 * juce::MathConstants<double>::pi * f / sr, c = std::cos(w), al = std::sin(w) / (2 * q), a0 = 1 + al;
        if (t == 0) { b.b0 = (1 - c) / 2 / a0; b.b1 = (1 - c) / a0; b.b2 = b.b0; } else { b.b0 = (1 + c) / 2 / a0; b.b1 = -(1 + c) / a0; b.b2 = b.b0; } b.a1 = -2 * c / a0; b.a2 = (1 - al) / a0; return b; };
    for (int i = 0; i < numFactory(); ++i)
    {
        const auto nm = factory[i]["name"].toString(), ty = factory[i]["type"].toString();
        if (filter != "*" && !juce::StringArray::fromTokens(filter, "|", "").contains(nm)) continue;
        WhiskerwaveProcessor P; P.prepareToPlay(sr, B); P.loadFactory(i); for (auto& kv : juce::StringArray::fromTokens(juce::SystemStats::getEnvironmentVariable("WW_PMSET", {}), ",", "")) { auto f = juce::StringArray::fromTokens(kv, "=", ""); if (f.size() == 2) P.setParamValue(f[0], f[1].getFloatValue()); } P.syncParams(true); for (int w = 0; w < 6; ++w) { P.timerCallback(); juce::Thread::sleep(100); } P.timerCallback(); // let built-in samples finish loading
        std::vector<int> notes; if (ty == "Bass") notes = { 36 }; else if (ty == "Lead") notes = { 64, 67, 72 }; else notes = { 60, 64, 67 };
        const int hold = (int) (2.0 * sr / B), total = (int) (3.5 * sr / B); juce::AudioBuffer<float> b(2, B); juce::MidiBuffer m; std::vector<float> L, R;
        // optional pattern WW_PMSEQ = "note,start ms,length ms;..." (replaces the held chord)
        struct Ev { int n; long on, off; }; std::vector<Ev> seq; for (auto& e : juce::StringArray::fromTokens(juce::SystemStats::getEnvironmentVariable("WW_PMSEQ", {}), ";", "")) { auto f = juce::StringArray::fromTokens(e, ",", ""); if (f.size() == 3) seq.push_back({ f[0].getIntValue(), (long) (f[1].getDoubleValue() * sr / 1000), (long) ((f[1].getDoubleValue() + f[2].getDoubleValue()) * sr / 1000) }); }
        for (int k = 0; k < total; ++k) { m.clear(); b.clear(); const long s0 = (long) k * B;
            if (! seq.empty()) { for (auto& e : seq) { if (e.on >= s0 && e.on < s0 + B) m.addEvent(juce::MidiMessage::noteOn(1, e.n, (juce::uint8) 100), (int) (e.on - s0)); if (e.off >= s0 && e.off < s0 + B) m.addEvent(juce::MidiMessage::noteOff(1, e.n), (int) (e.off - s0)); } }
            else for (int n : notes) { if (k == 0) m.addEvent(juce::MidiMessage::noteOn(1, n, (juce::uint8) 100), 0); if (k == hold) m.addEvent(juce::MidiMessage::noteOff(1, n), 0); }
            P.processBlock(b, m); for (int j = 0; j < B; ++j) { L.push_back(b.getSample(0, j)); R.push_back(b.getSample(1, j)); } }
        BQ lpM = mk(0, 120, .707), lpS = mk(0, 120, .707), lpM2 = mk(0, 120, .707), lpS2 = mk(0, 120, .707), lpM3 = mk(0, 120, .707), lpS3 = mk(0, 120, .707), lp80 = mk(0, 80, .707), hpH = mk(1, 10000, .707), bp1 = mk(1, 2000, .707), bp2 = mk(0, 5000, .707), hp150 = mk(1, 150, .707);
        double pk = 0, eAll = 0, eS = 0, eLowM = 0, eLowS = 0, e80 = 0, eHi = 0, eHarsh = 0, eBody = 0; int bad = 0; const size_t N = L.size();
        for (size_t j = 0; j < N; ++j) { const double l = L[j], r = R[j]; if (!std::isfinite(l) || !std::isfinite(r)) { ++bad; continue; } pk = std::max(pk, std::max(std::abs(l), std::abs(r)));
            const double M = (l + r) * .5, S = (l - r) * .5; eAll += M * M + S * S; eS += S * S; const double lm = lpM3.run(lpM2.run(lpM.run(M))), ls = lpS3.run(lpS2.run(lpS.run(S))); eLowM += lm * lm; eLowS += ls * ls;
            const double a = lp80.run(M); e80 += a * a; const double h = hpH.run(M); eHi += h * h; const double hb = bp2.run(bp1.run(M)); eHarsh += hb * hb; const double bo = hp150.run(M); eBody += bo * bo; }
        auto db = [](double x) { return juce::String(10 * std::log10(x + 1e-30), 1); };
        if (juce::SystemStats::getEnvironmentVariable("WW_PMDEBUG", {}).isNotEmpty()) for (int o = 0; o < 6; ++o) if (P.smp[o]) out << "  osc " << o << " sample " << P.smpPath[o] << "\n";
        out << nm << " [" << ty << "] peak " << juce::String(20 * std::log10(pk + 1e-30), 1) << " dBFS, rms " << db(eAll / N) << " dB, side/total " << db(eS / (eAll + 1e-30))
            << " dB, low side/mid <120 " << db(eLowS / (eLowM + 1e-30)) << " (side lows/total " << db(eLowS / (eAll + 1e-30)) << ")" << " dB, <80 share " << db(e80 / (eAll + 1e-30)) << ", 2-5k share " << db(eHarsh / (eAll + 1e-30))
            << ", >10k share " << db(eHi / (eAll + 1e-30)) << ", bad " << bad << "\n";
        if (dir.isNotEmpty()) { std::vector<float> st; st.reserve(N * 2); for (size_t j = 0; j < N; ++j) { st.push_back(L[j]); st.push_back(R[j]); } juce::File(dir).getChildFile(nm.replaceCharacters(" /", "__") + ".f32").replaceWithData(st.data(), st.size() * sizeof(float)); }
    }
    return out;
}
juce::String WhiskerwaveProcessor::seedSelfTest()
{
    juce::String o; for (uint32_t sd : { 1u, 5u, 42u, 631422u, 999999999u, 123456789u, 77u, 2026u }) o << "seed " << (int) sd << "\n" << seedgen::dump(seedgen::build(sd)); return o;
}
juce::String WhiskerwaveProcessor::smpSelfTest()
{
    juce::String out;
    for (auto nm : { "Piano C#3.wav", "Bass_A1.wav", "kick.wav", "Pad Bb4 soft.flac", "C4D4.wav", "lead-Fs2.wav", "Vox E-1.wav" }) out << "name " << nm << " -> " << smpNoteFromName(nm) << "\n";
    WhiskerwaveProcessor P; const double sr = 48000;
    struct T { const char* ins; int note; double expect; };
    for (auto t : { T { "Dance Piano", 48, 48 }, T { "Dance Piano", 60, 60 }, T { "Dance Piano", 72, 72 }, T { "Synth Pizz", 57, 57 }, T { "Synth Pizz", 69, 69 }, T { "Aah Stab", 66, 66 } })
    {
        if (!P.loadBuiltinSample(0, t.ins)) { out << t.ins << ": not found\n"; continue; }
        whisker::Engine e(sr); auto sp = [&](const char* k, double v) { const int i = pidx(k); if (i >= 0) e.setParam(i, v); };
        sp("a.eng", 1); sp("a.uv", 1); sp("a.anl", 0); sp("a.rnd", 0); sp("a.sloop", 0); sp("b.on", 0); sp("c.on", 0); sp("lim", 0); e.S.smp[0] = P.smp[0].get();
        e.noteOn(t.note, .8); const int N = 48000; std::vector<float> L((size_t) N), R((size_t) N); for (int b = 0; b + 480 <= N; b += 480) e.process(&L[(size_t) b], &R[(size_t) b], 480);
        const double p = whisker::smpDetect(L.data(), N, sr); const int zi = whisker::smpZone(P.smp[0].get(), t.note, .8); const auto& Z = P.smp[0]->z[(size_t) zi];
        out << t.ins << " key " << t.note << ": zone " << zi << " (root " << Z.root << ", " << Z.lo << ".." << Z.hi << "), heard " << juce::String(p, 2) << " (sample itself " << juce::String(whisker::smpDetect(Z.d.data(), (int) Z.d.size(), Z.sr) + t.note - Z.root, 2) << ")\n";
    }
    { std::vector<float> d(48000); for (int i = 0; i < 48000; ++i) { double v = 0; for (int h = 1; h < 12; ++h) v += std::sin(2 * juce::MathConstants<double>::pi * 220 * h * i / 48000.0) / h * std::exp(-i * h / 30000.0); d[(size_t) i] = (float) (v * .5 * std::min(1.0, i / 200.0)); }
      const auto w = whisker::wlFromAudio(d.data(), 48000, 48000); out << "audio to wavetable: " << (int) w.size() << " frames";
      for (int f : { 0, 15, 31 }) if (f < (int) w.size()) { double a = 0; for (double v : w[(size_t) f]) a += std::abs(v); out << " f" << f << " " << juce::String(a / 2048, 5) << " y100 " << juce::String(w[(size_t) f][100], 5); } out << "\n"; }
    return out;
}
juce::String WhiskerwaveProcessor::rollSelfTest()
{
    struct Fake : juce::AudioPlayHead { double bpm = 120, ppq = 0; bool play = false; juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm(bpm); p.setIsPlaying(play); p.setPpqPosition(ppq); return p; } } fk;
    WhiskerwaveProcessor P; P.setPlayHead(&fk); P.sampleRate = 48000; juce::String out; const int B = 480; int nOutEv = 0;
    auto run = [&](const juce::String& label, int blocks, bool hostPlays) {
        out << label << ":"; for (int b = 0; b < blocks; ++b) { P.blockMidi.clear(); fk.play = hostPlays; P.rollBlock(B); for (const auto m : P.blockMidi) { const auto& msg = m.getMessage(); if (msg.isNoteOn()) out << " on" << msg.getNoteNumber() << "@" << (b * B + m.samplePosition); else if (msg.isNoteOff()) out << " off" << msg.getNoteNumber() << "@" << (b * B + m.samplePosition); else if (msg.isController()) out << " cc" << msg.getControllerValue() << "@" << (b * B + m.samplePosition); } nOutEv += P.midiOutBuf.getNumEvents(); P.midiOutBuf.clear(); if (hostPlays) fk.ppq += B / 48000.0 * fk.bpm / 60.0; }
        out << "\n"; };
    auto* o = new juce::DynamicObject(); juce::var v(o); juce::Array<juce::var> a; for (int x : { 0, 12, 60, 100, 48, 24, 64, 100 }) a.add(x); o->setProperty("notes", a); o->setProperty("bars", 1); o->setProperty("bpm", 120.0); o->setProperty("sync", false); o->setProperty("loop", true);
    P.setRollState(v, true); P.rollOn.store(true); run("own 120 BPM, 1 bar loop (expect on60@0 off60@12000 on64@48000 off64@72000 on60@96000)", 210, false);
    P.rollOn.store(false); run("stop", 1, false);
    o->setProperty("sync", true); P.setRollState(v, true); fk.bpm = 150; fk.ppq = 0; run("sync, DAW at 150 BPM from bar 1 (expect on60@0 off60@9600 on64@38400 off64@57600 on60@76800)", 170, true);
    fk.ppq = 2.0; run("DAW jumps to beat 3 (expect off then on64@0)", 2, true);
    run("DAW stops (expect off64 at 0)", 1, false);
    { // slots and chain: A plays 60, B plays 72 with a mod wheel ramp; MIDI out on
        auto mk = [](std::initializer_list<int> ns, std::initializer_list<double> wheel) { auto* so = new juce::DynamicObject(); juce::var sv(so); juce::Array<juce::var> a; for (int x : ns) a.add(x); so->setProperty("notes", a); so->setProperty("bars", 1);
            auto* lo = new juce::DynamicObject(); if (wheel.size()) { juce::Array<juce::var> w; for (double x : wheel) w.add(x); lo->setProperty("wheel", w); } so->setProperty("lanes", juce::var(lo)); return sv; };
        auto* c = new juce::DynamicObject(); juce::var cv(c); juce::Array<juce::var> sl; sl.add(mk({ 0, 12, 60, 100 }, {})); sl.add(mk({ 0, 12, 72, 100 }, { 0, 0, 48, 1 })); c->setProperty("slots", sl); c->setProperty("chain", true); c->setProperty("midiOut", 1); c->setProperty("bpm", 120.0); c->setProperty("loop", true);
        nOutEv = 0; P.setRollState(cv, true); P.rollOn.store(true); run("chain A then B (expect on60@0 off60@12000 on72@96000 cc0@96000 ... cc127@144000, off72@108000, on60@192000)", 410, false); P.rollOn.store(false); run("stop", 1, false);
        out << "MIDI out events: " << nOutEv << "\n"; }
    return out;
}
// which slot and tick a running count k lands on: Chain plays the filled slots in order, each once; otherwise the slot picked (a new pick starts at the next bar)
void WhiskerwaveProcessor::rollSlotAt(int k, int& slot, int& t) const
{
    if (rollChain.load())
    {
        int tot = 0; for (auto& S : rollS) if (S.full) tot += S.bars * 96; if (tot > 0) { int r = ((k % tot) + tot) % tot; for (int i = 0; i < 8; ++i) if (rollS[i].full) { const int L = rollS[i].bars * 96; if (r < L) { slot = i; t = r; return; } r -= L; } }
    }
    slot = juce::jlimit(0, 7, rollCur.load()); const int L = juce::jmax(1, rollS[slot].bars) * 96; t = (((k - rollKOff) % L) + L) % L;
}
// one tick of the piano roll: notes that end now stop, lanes send their value, notes that start now play (a repeated key restarts). False: the roll ended (Loop off)
bool WhiskerwaveProcessor::rollTick(int k, int at, bool host)
{
    if (!rollChain.load()) { const int pd = rollPend.load(); if (pd >= 0 && ((k - rollKOff) % 96 + 96) % 96 == 0) { rollCur.store(pd); rollPend.store(-1); rollKOff = k; } }
    int s = 0, t = 0; rollSlotAt(k, s, t); const auto& S = rollS[s]; const int L = juce::jmax(1, S.bars) * 96;
    if (!host && !rollChain.load() && k - rollKOff >= L && !rollLoop.load()) return false;
    if (rollChain.load() && s != rollCur.load()) rollCur.store(s); rollPlaySlot.store(s); rollPos.store(t);
    for (int q = 0; q < nRollHeld;) { if (rollHeld[q].end <= k) { rollEmit(juce::MidiMessage::noteOff(1, rollHeld[q].n), at); rollHeld[q] = rollHeld[--nRollHeld]; } else ++q; }
    for (int li = 0; li < 5; ++li)
    {   // automation: mod wheel, pitch bend, aftertouch (played like MIDI), lanes A and B (modulation sources)
        const int n = S.nL[li]; if (n == 0) continue; const auto* P = S.lane[li]; float v = P[n - 1].v;
        if (t <= P[0].t) v = P[0].v; else for (int i = 1; i < n; ++i) if (t < P[i].t) { v = P[i - 1].v + (P[i].v - P[i - 1].v) * (float) (t - P[i - 1].t) / (float) juce::jmax(1, P[i].t - P[i - 1].t); break; }
        if (std::abs(v - rollLastLv[li]) < 1.0e-4f) continue; rollLastLv[li] = v;
        if (li == 0) rollEmit(juce::MidiMessage::controllerEvent(1, 1, juce::jlimit(0, 127, (int) std::lround(v * 127))), at);
        else if (li == 1) rollEmit(juce::MidiMessage::pitchWheel(1, juce::jlimit(0, 16383, (int) std::lround(v * 16383))), at);
        else if (li == 2) rollEmit(juce::MidiMessage::channelPressureChange(1, juce::jlimit(0, 127, (int) std::lround(v * 127))), at);
        else engine->rvT[li - 3] = v;
    }
    for (int i = 0; i < S.nN; ++i) if (S.n[i].t == t)
    {
        for (int q = 0; q < nRollHeld;) { if (rollHeld[q].n == S.n[i].n) { rollEmit(juce::MidiMessage::noteOff(1, S.n[i].n), at); rollHeld[q] = rollHeld[--nRollHeld]; } else ++q; }
        rollEmit(juce::MidiMessage::noteOn(1, juce::jlimit(0, 127, S.n[i].n), (juce::uint8) juce::jlimit(1, 127, S.n[i].v)), at); if (nRollHeld < 64) rollHeld[nRollHeld++] = { S.n[i].n, k + juce::jmax(1, S.n[i].d) };
    }
    return true;
}
void WhiskerwaveProcessor::rollEmit(const juce::MidiMessage& m, int at) { blockMidi.addEvent(m, at); if (rollMidiOut.load()) midiOutBuf.addEvent(m, at); }
// the roll as saved in the session: {slots:[{notes:[t,d,n,v,...], bars, name, lanes:{wheel,bend,at,ra,rb:[t,v,...]}} x8], cur, chain, midiOut, bpm, sync, loop, ...}
// (an older roll with notes at the top becomes slot A); the editor keeps the rest (key, scale, snap) in it too
void WhiskerwaveProcessor::setRollState(const juce::var& v, bool fromEditor)
{
    if (!v.isObject()) return; rollState = v; static const char* LN[5] = { "wheel", "bend", "at", "ra", "rb" };
    auto parse = [](const juce::var& o, RollSlotData& S) {
        S.nN = 0; if (auto* a = o["notes"].getArray()) for (int i = 0; i + 3 < a->size() && S.nN < 512; i += 4) S.n[S.nN++] = { (int) a->getReference(i), (int) a->getReference(i + 1), (int) a->getReference(i + 2), (int) a->getReference(i + 3) };
        S.bars = juce::jlimit(1, 8, o.hasProperty("bars") ? (int) o["bars"] : 2); bool any = S.nN > 0;
        for (int l = 0; l < 5; ++l) { S.nL[l] = 0; if (auto* a = o["lanes"][LN[l]].getArray()) for (int i = 0; i + 1 < a->size() && S.nL[l] < 128; i += 2) S.lane[l][S.nL[l]++] = { (int) a->getReference(i), (float) (double) a->getReference(i + 1) }; any = any || S.nL[l] > 0; }
        S.full = any; };
    {
        const juce::SpinLock::ScopedLockType l(rollLock);
        if (auto* sl = v["slots"].getArray()) { for (int i = 0; i < 8; ++i) { if (i < sl->size()) parse((*sl)[i], rollS[i]); else rollS[i] = RollSlotData(); } }
        else { parse(v, rollS[0]); for (int i = 1; i < 8; ++i) rollS[i] = RollSlotData(); }
        bool la = false, lb = false; for (auto& S : rollS) { la = la || S.nL[3] > 0; lb = lb || S.nL[4] > 0; } rollLaneHas[0] = la; rollLaneHas[1] = lb;
    }
    if (v.hasProperty("bpm")) rollBpm.store(juce::jlimit(20.f, 400.f, (float) (double) v["bpm"])); if (v.hasProperty("sync")) rollSync.store((bool) v["sync"]); if (v.hasProperty("loop")) rollLoop.store((bool) v["loop"]);
    rollChain.store((bool) v["chain"]); rollMidiOut.store((int) v["midiOut"]); if (!(rollChain.load() && (rollOn.load() || rollHost.load()))) rollCur.store(juce::jlimit(0, 7, (int) v["cur"]));
    if (!fromEditor) ++rollStateGen;
}
juce::AudioProcessorEditor* WhiskerwaveProcessor::createEditor() { return new WhiskerwaveEditor(*this); }
void WhiskerwaveProcessor::getStateInformation(juce::MemoryBlock& d)
{
    auto* o = new juce::DynamicObject(); juce::var v(o); o->setProperty("format", "whiskerwave"); o->setProperty("quality", quality.load()); o->setProperty("program", program); o->setProperty("name", patchName); o->setProperty("state", capturePatch()); if (rollState.isObject()) o->setProperty("roll", rollState);
    juce::MemoryOutputStream os(d, false); os.writeString(juce::JSON::toString(v, true));
}
void WhiskerwaveProcessor::setStateInformation(const void* d, int s)
{
    juce::MemoryInputStream is(d, (size_t) s, false); const auto v = juce::JSON::parse(is.readString());
    if (v.isObject() && v["state"].isObject())
    {
        if (v.hasProperty("quality") && (int) v["quality"] != quality.load()) { const int q = juce::jlimit(0, 2, (int) v["quality"]); if (juce::MessageManager::getInstance()->isThisTheMessageThread()) setQuality(q); else { auto ok = alive; juce::MessageManager::callAsync([this, ok, q] { if (ok->load()) setQuality(q); }); } }
        if (v["roll"].isObject()) { if (juce::MessageManager::getInstance()->isThisTheMessageThread()) setRollState(v["roll"], false); else { auto ok = alive; const auto r = v["roll"]; juce::MessageManager::callAsync([this, ok, r] { if (ok->load()) setRollState(r, false); }); } }
        // some hosts restore state from another thread: the patch model belongs to the message thread, so apply it there
        if (juce::MessageManager::getInstance()->isThisTheMessageThread()) { program = juce::jlimit(0, juce::jmax(0, numFactory() - 1), (int) v["program"]); applyPatch(v["state"], v["name"].toString()); }
        else { auto ok = alive; juce::MessageManager::callAsync([this, ok, v] { if (ok->load()) { program = juce::jlimit(0, juce::jmax(0, numFactory() - 1), (int) v["program"]); applyPatch(v["state"], v["name"].toString()); } }); }
        return;
    }
    // session saved by v0.1.0 (plain parameter tree): keep the knob values, start from Init for everything else
    if (auto xml = getXmlFromBinary(d, s)) { loadFactory(0); apvts.replaceState(juce::ValueTree::fromXml(*xml)); refreshTables(); wantHard = true; }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new WhiskerwaveProcessor(); }

// Speech: compile the words once here; old programs stay alive (they are small) so the audio thread never reads freed memory
void WhiskerwaveProcessor::setSay(int osc, const juce::String& text)
{
    if (osc < 0 || osc > 5) return; const juce::String t = text.substring(0, 200); if (t == sayText[osc] && spPtr[osc].load() != nullptr) return;
    sayText[osc] = t; auto p = std::make_unique<whisker::SpProg>(whisker::spCompile(t.toStdString())); spPtr[osc].store(p.get()); spKeep.push_back(std::move(p));
}
