#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "FxFactory.h"
#include "Params.h"

// One modulation route as the mockup stores it: source id, destination (parameter key or "fx:<node id>:<param key>"), amount, unipolar.
struct SlotDesc { juce::String s, d; double a = 0; int u = 0, c = 0; double sm = 0; bool b = false; juce::String v; }; // v: Via source id (empty = none) // u: 0 both ways, 1 up only, 2 down only; c: curve; sm: smoothing ms

class WhiskerwaveProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    WhiskerwaveProcessor();
    ~WhiskerwaveProcessor() override { alive->store(false); stopTimer(); }
    void prepareToPlay(double sr, int bs) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override { if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false; if (l.outputBuses.size() > 1 && ! l.outputBuses[1].isDisabled() && l.outputBuses[1] != juce::AudioChannelSet::stereo()) return false; const auto in = l.getMainInputChannelSet(); return in.isDisabled() || in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono(); } // the audio input (Input follower, Input modulation) is optional
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "WhiskerWave"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; } // MIDI out: the piano roll and the arp, when MIDI out is on
    double getTailLengthSeconds() const override { return 12.0; }
    int getNumPrograms() override { return juce::jmax(1, numFactory()); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int i) override { if (i != program || !loadedOnce) loadFactory(i); }
    const juce::String getProgramName(int i) override { return factoryName(i); }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // ---- patches (the mockup's own preset format, so presets move between the web mockup and the plugin)
    int numFactory() const { return factory.isArray() ? factory.size() : 0; }
    juce::String factoryName(int i) const { return i >= 0 && i < numFactory() ? factory[i]["name"].toString() : juce::String("Init"); }
    juce::var factoryInfo(int i) const { return i >= 0 && i < numFactory() ? factory[i] : juce::var(); }
    void loadFactory(int i);
    void applyPatch(const juce::var& st, const juce::String& name);
    juce::var capturePatch() const;
    juce::File userPresetDir() const;
    bool saveUserPreset(const juce::String& name);
    bool loadUserPreset(const juce::File& f);
    juce::String patchName { "Init" };

    // ---- modulation and FX model (message thread). Call commitSlots()/commitChains() after editing.
    std::vector<SlotDesc> slots; std::vector<whisker::NodeP> chains[whisker::kNChain]; juce::StringArray macroNames;
    std::vector<float> custom[20]; std::vector<float> draw[16]; whisker::ArpSeq seq; juce::var envpts;
    // ---- Wave Lab: a table the user made for an oscillator (32 frames of 2048 samples, empty = the factory table), and a sample for the Sample and Granular modes
    std::vector<int16_t> userTab[6]; juce::String userTabName[6]; int userTabVer[6] {};
    // ---- Speech: the words each oscillator says (Algorithm Speech). Compiled here on the message thread; the audio thread only reads the pointer.
    juce::String sayText[6] { "hello world", "hello world", "hello world", "hello world", "hello world", "hello world" };
    std::vector<std::unique_ptr<whisker::SpProg>> spKeep; std::atomic<const whisker::SpProg*> spPtr[6] {};
    void setSay(int osc, const juce::String& text);
    void setUserTable(int osc, std::vector<int16_t> frames, const juce::String& name); void clearUserTable(int osc);
    const int16_t* tableData(int osc) const; juce::String tableName(int osc) const;
    std::shared_ptr<whisker::Sample> smp[6]; juce::String smpPath[6]; std::shared_ptr<whisker::Sample> smpRaw[6]; juce::String smpEdit[6]; // smpRaw: the sound as loaded; smpEdit: its edits (SampleEdit.h), applied to make smp
    void setSampleEdits(int osc, const juce::String& edits);
    bool loadSample(int osc, const juce::File& f); void clearSample(int osc); bool loadSampleFiles(int osc, const juce::Array<juce::File>& files); bool loadBuiltinSample(int osc, const juce::String& name);
    bool loadSamplePath(int osc, const juce::String& spec); bool loadSoundFont(int osc, const juce::File& f, int preset); bool loadSfz(int osc, const juce::File& f);
    juce::StringArray soundFontPresets(const juce::File& f, juce::Array<int>& index) const; void loopOnIfNeeded(int osc, const whisker::Sample& s); juce::String sfSelfTest(const juce::String& dir); juce::String sfDump(const juce::String& path); juce::StringArray builtinSampleNames() const; void installSample(int osc, std::shared_ptr<whisker::Sample> s, const juce::String& path); std::atomic<int> smpVer { 0 };
    // ---- mixer mute and solo (not part of a preset, like on a mixing desk)
    std::atomic<bool> muted[11], solo[whisker::kNTk]; bool busSilent(int b) const { bool any = false; for (auto& s : solo) any = any || s.load(); return muted[b].load() || (any && b < whisker::kNTk && !solo[b].load()); } // b: t0..t7, x1, x2, fx
    // ---- demo player: plays a pattern on the sound that is loaded. It never touches the preset.
    struct Demo { juce::String name; double bpm = 120; int len = 64; struct Ev { int step, dur, n; float vel; int notes[8]; }; std::vector<Ev> ev; };
    std::vector<Demo> demos; std::atomic<int> demoSel { 0 }; std::atomic<bool> demoOn { false };
    // ---- piano roll (ARP page): notes in 24 ticks per beat, played sample-timed at the Tempo of the ARP page; the notes go to the sound like played keys
    struct RollNote { int t = 0, d = 6, n = 60, v = 100; };
    std::atomic<bool> rollOn { false }, rollLoop { true }, rollFlush { false }; std::atomic<int> rollPos { 0 }; // rollPos: the tick being played, for the playhead
    // own tempo, or Sync: the DAW tempo, and while the DAW plays the roll plays locked to its bars (rollHost tells the editor)
    std::atomic<float> rollBpm { 140.f }; std::atomic<bool> rollLaneHas[2] {}; /* roll lanes A and B have points (then they show as sources) */ std::atomic<bool> rollSync { false }, rollHost { false };
    juce::var rollState; std::atomic<int> rollStateGen { 0 }; // the whole roll (notes, bars, tempo, key, scale...) saved with the session; message thread
    void setRollState(const juce::var& v, bool fromEditor); // message thread
    std::atomic<int> seqStepUi { -1 }, laneStepUi { -1 }; std::atomic<int> rollCur { 0 }, rollPend { -1 }, rollPlaySlot { 0 }, rollMidiOut { 0 }; std::atomic<bool> rollChain { false }; // slot shown and played, slot to start at the next bar, slot sounding now; MIDI out on
    // ---- undo history (message thread)
    struct Hist { juce::String label, time, name; juce::var st; juce::int64 key = 0; };
    std::vector<Hist> hist; int histPos = -1;
    void histCommit(const juce::String& label = {}); bool undo(); bool redo(); void histJump(int i);
    // ---- settings shared by every instance: favourites, colour theme, info bubbles, window size
    juce::var settings; void loadSettings(); void saveSettings();
    bool isFav(const juce::String& name) const; void toggleFav(const juce::String& name);
    // ---- preset library: factory and own presets with type, genre, tags, rating and notes (kept in settings.json by name, like the web mockup)
    struct PresetRow { juce::String name, type, genre, note; juce::StringArray tags; int rating = 0; bool fav = false, start = false, user = false; int idx = -1; juce::File file; juce::int64 added = 0; };
    std::vector<PresetRow> allPresets() const;
    void setMetaProp(const juce::String& name, const juce::Identifier& key, const juce::var& v);
    bool deleteUserPreset(const juce::String& name); bool renameUserPreset(const juce::String& from, const juce::String& to);
    juce::String freshUserName(const juce::String& base) const;
    juce::StringArray recent; // names of presets loaded in this session, newest first
    juce::String theme() const { return settings.getProperty("theme", "b").toString(); } void setSetting(const juce::Identifier& k, const juce::var& v);
    int textSize() const { return juce::jlimit(0, 2, (int) settings.getProperty("text", 1)); } // 0 Small, 1 Large, 2 Extra large
    bool tipsOn() const { return (bool) settings.getProperty("tips", true); }
    bool qwertyOn() const { return (bool) settings.getProperty("qwerty", true); } // computer keys play notes while the window has focus
    int editorW = 0, editorH = 0;
    void commitSlots(); void commitChains(); void commitShapes();
    whisker::NodeP makeNode(const juce::String& type, const juce::String& id = {});
    whisker::NodeP nodeFromVar(const juce::var&); juce::var nodeToVar(const whisker::NodeP&) const;
    juce::String freshNodeId();
    void noteFromUi(int note, float vel, bool on) { const juce::SpinLock::ScopedLockType l(uiLock); uiNotes.addEvent(on ? juce::MidiMessage::noteOn(1, note, vel) : juce::MidiMessage::noteOff(1, note), 0); }
    void midiFromUi(const juce::MidiMessage& m) { const juce::SpinLock::ScopedLockType l(uiLock); uiNotes.addEvent(m, 0); }
    void panicFromUi() { wantPanic = true; }
    float paramValue(int i) const { return rawP[(size_t) i]->load(); }
    int tableOf(int osc) const { return (int) rawTab[osc]->load(); }
    const whisker::Table* clsTabs[3] = {};
    const whisker::Table* tablePtr(int osc) const { return tabPtr[osc].load(); } // the table that is playing (factory or made in the Wave Lab)

    juce::AudioProcessorValueTreeState apvts;
    whisker::TableCache tables;
    std::unique_ptr<whisker::Engine> engine; std::unique_ptr<whisker::FxHost> fx;
    std::atomic<uint64_t> blockCounter { 0 };
    std::atomic<float> outL { 0.f }, outR { 0.f }, limGr { 0.f }; std::atomic<int> voicesOn { 0 };
    juce::ChangeBroadcaster patchChanged;
    static const char* busName(int c) { static const char* n[whisker::kNChain] = {"t0", "t1", "t2", "t3", "t4", "t5", "t6", "t7", "x1", "x2", "mst"}; return n[c]; }
private:
    void timerCallback() override;
    void refreshTables();
    void syncParams(bool all);
    void applyPendingConfig();
    struct Config { std::vector<whisker::Slot> slots; float custom[20][256] {}; int customN[20] {}; float draw[16][512] {}; int drawN[16] {}; whisker::ArpSeq seq; };
    void setParamValue(const juce::String& id, float v);

    juce::var factory; int program = 0; bool loadedOnce = false; int nodeCounter = 0;
    std::vector<std::atomic<float>*> rawP; std::vector<float> lastP;
    std::atomic<float>* rawTab[6] {};
    std::atomic<const whisker::Table*> tabPtr[6] {}; int tabIdx[6] { -1, -1, -1, -1, -1, -1 }; double tabSw[6] {}, tabSk[6] {};
    juce::CriticalSection cfgLock; Config cfg; std::atomic<bool> cfgDirty { false }, wantHard { false }, wantPanic { false };
    juce::MidiBuffer uiNotes; juce::SpinLock uiLock;
    double sampleRate = 44100.0; int lastLatency = -1;
public: // sound quality: 0 Normal (same as the mockup), 1 High (the synth runs at twice the rate, then a half-band filter), 2 High only when the DAW renders offline
    std::atomic<int> quality { 0 }; void setQuality(int q);
private:
    int osNow = 1, maxBlock = 0; whisker::HalfbandDown dec; std::vector<float> hiL, hiR, inCL, inCR, inHL, inHR; /* inC: a copy of the audio input; inH: the same at the 2x rate */ float dlyL[16] = {}, dlyR[16] = {}; int dlyP = 0; void applyRate();
    bool sustain = false, keyDown[128] = {}, keySus[128] = {}; // sustain pedal (CC 64)
    std::atomic<const whisker::Sample*> smpPtr[6] {}; std::vector<std::pair<std::shared_ptr<whisker::Sample>, uint64_t>> smpGrave;
    int busOfParam[whisker::kNumParams]; juce::MidiBuffer blockMidi; juce::AudioFormatManager formats;
    struct RollPt { int t = 0; float v = 0; };
    struct RollSlotData { RollNote n[512]; int nN = 0, bars = 2; RollPt lane[5][128]; int nL[5] = {}; bool full = false; };
    juce::SpinLock rollLock; RollSlotData rollS[8]; int rollKOff = 0; float rollLastLv[5] = { -1, -1, -1, -1, -1 }; // written by the message thread under the lock, read by the audio thread
    juce::MidiBuffer midiOutBuf; void rollEmit(const juce::MidiMessage& m, int at); void rollSlotAt(int k, int& slot, int& t) const;
    bool rollWas = false, rollHostWas = false; int rollK = 0, nRollHeld = 0, rollHostK = -1000000; double rollLeft = 0; bool rollTick(int k, int at, bool host); void rollBlock(int num);
public: juce::String rollSelfTest(); juce::String smpSelfTest(); juce::String seedSelfTest(); juce::String presetMeasure(const juce::String& filter, const juce::String& dir); juce::String hqSelfTest(const juce::String& dir); private: struct RollHeld { int n, end; } rollHeld[64];
    bool demoWas = false; int demoStep = 0, demoCur = -1, nDemoHeld = 0; double demoLeft = 0; struct DemoHeld { int n, end; } demoHeld[64];
    bool histBusy = false;
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>>(true);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WhiskerwaveProcessor)
};
