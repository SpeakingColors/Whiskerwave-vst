// ================================================================= preset browser popup (same as presetBrowser() in the mockup, ui8.js and ui4b.js)
struct Ed::PresetBrowser : public juce::Component, private juce::ChangeListener, private juce::KeyListener, private juce::Timer
{
    using Row = WhiskerwaveProcessor::PresetRow;
    Ed& ed; WhiskerwaveProcessor& proc;
    struct Hit { juce::Rectangle<float> r; std::function<void()> fn; bool inList = false; };
    std::vector<Hit> hits; std::vector<Row> all, vis;
    juce::TextEditor search, nameE, genreE, tagE, noteE, genE, seedE; juce::ComboBox typeC; juce::Slider amt;
    juce::String fType, fGenre, fTag, fShow, status; int minR = 0, sortI = 0; bool favOnly = false; std::map<juce::String, bool> more; float scroll = 0, contentH = 0, scroll2 = 0, midH = 0, midTop = 0; // scroll2: the filter column (type, genre, tags...) scrolls with the wheel when it is taller than the window
    int mask = (1 << kNumSeedSections) - 1; uint32_t lastSeed = 0; juce::var undoState; juce::String undoName; std::unique_ptr<juce::FileChooser> fc; // mask: the sections Randomize may change (any mix); lastSeed: the last seed sound
    const juce::StringArray kTypes { "Lead", "Pluck", "Bass", "Keys", "Pad", "Arp", "FX" };
    const juce::StringArray kTagList { "Bright", "Dark", "Warm", "Wide", "Mono", "Soft", "Aggressive", "Evolving", "Plucky", "Sub", "Rhythmic", "Spacey", "Echo", "Vocal", "Lo-Fi", "Cinematic", "Vintage", "Digital", "Metallic", "Punchy", "Clean", "Gritty" };

    juce::Rectangle<float> box() const { return rc((kW - 1180) / 2, 120, 1180, 720); }
    juce::Rectangle<float> R(float x, float y, float w, float h) const { return rc(box().getX() + x, box().getY() + y, w, h); }
    juce::Rectangle<float> listR() const { return R(25, 77, 340, 579); }
    static float tw(const juce::String& s, const juce::Font& f) { juce::GlyphArrangement ga; ga.addLineOfText(f, s, 0, 0); return ga.getBoundingBox(0, -1, true).getWidth(); }
    void say(const juce::String& s) { status = s; startTimer(3500); repaint(); }
    void timerCallback() override { stopTimer(); status = {}; repaint(); }
    void styleEd(juce::TextEditor& t, bool multi = false)
    {
        t.setFont(font(13)); t.setColour(juce::TextEditor::backgroundColourId, cDisp); t.setColour(juce::TextEditor::textColourId, cText); t.setColour(juce::TextEditor::outlineColourId, cLine);
        t.setColour(juce::TextEditor::focusedOutlineColourId, cAcc); t.setColour(juce::CaretComponent::caretColourId, cAcc); t.setMultiLine(multi, multi); t.setReturnKeyStartsNewLine(false); t.setIndents(8, multi ? 6 : 0); if (! multi) t.setJustification(juce::Justification::centredLeft); addChildComponent(t);
        t.onEscapeKey = [this] { close(); }; t.addKeyListener(this);
    }
    explicit PresetBrowser(Ed& e) : ed(e), proc(e.proc)
    {
        setBounds(0, 0, (int) kW, (int) kH); setVisible(false); setWantsKeyboardFocus(true);
        styleEd(search); styleEd(nameE); styleEd(genreE); styleEd(tagE); styleEd(noteE, true); styleEd(genE); styleEd(seedE); seedE.setInputRestrictions(9, "0123456789"); seedE.setTextToShowWhenEmpty("Seed: 1 to 999999999", cDim); seedE.onReturnKey = [this] { seedMake((uint32_t) seedE.getText().getLargeIntValue()); };
        search.setFont(font(15)); search.setTextToShowWhenEmpty("name, type, genre or tag", cDim); tagE.setTextToShowWhenEmpty("Add a tag: type, pick a suggestion or press Enter", cDim); genreE.setTooltip("Genre: type one and press Enter. Upper or lower case does not matter: an existing genre keeps its spelling."); tagE.setTooltip("Type a tag and press Enter, or click a suggestion below. Click a tag above to remove it. Upper or lower case does not matter."); noteE.setTextToShowWhenEmpty("Notes: what it is for, how to play it", cDim); genE.setTextToShowWhenEmpty("Describe it: dark wobble bass", cDim);
        search.onTextChange = [this] { scroll = 0; repaint(); };
        search.setBounds(R(387, 97, 446, 40).toNearestInt()); nameE.setBounds(R(855, 111, 300, 28).toNearestInt()); typeC.setBounds(R(855, 145, 140, 28).toNearestInt()); genreE.setBounds(R(1003, 145, 152, 28).toNearestInt());
        tagE.setBounds(R(855, 284, 300, 28).toNearestInt()); noteE.setBounds(R(855, 346, 300, 40).toNearestInt()); genE.setBounds(R(855, 614, 220, 28).toNearestInt()); seedE.setBounds(R(855, 546, 160, 28).toNearestInt());
        for (auto& t : kTypes) typeC.addItem(t, typeC.getNumItems() + 1); typeC.setColour(juce::ComboBox::backgroundColourId, cDisp); typeC.setColour(juce::ComboBox::textColourId, cText); typeC.setColour(juce::ComboBox::outlineColourId, cLine); typeC.setColour(juce::ComboBox::arrowColourId, cDim); addChildComponent(typeC);
        amt.setSliderStyle(juce::Slider::LinearHorizontal); amt.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0); amt.setRange(5, 100, 1); amt.setValue(50, juce::dontSendNotification); amt.setColour(juce::Slider::trackColourId, cAcc); amt.setColour(juce::Slider::thumbColourId, cAcc); amt.setColour(juce::Slider::backgroundColourId, cLine);
        amt.setBounds(R(995, 466, 128, 20).toNearestInt()); amt.onValueChange = [this] { repaint(); }; addChildComponent(amt);
        nameE.onReturnKey = nameE.onFocusLost = [this] { if (auto* c = cur(); c != nullptr && c->user) { const auto n = nameE.getText().trim(); if (n.isNotEmpty() && n != c->name) { if (proc.renameUserPreset(c->name, n)) refresh(); else say("Could not rename (name taken)"); } } };
        genreE.onReturnKey = genreE.onFocusLost = [this] { if (auto* c = cur()) { const auto v = canon(genreE.getText().trim(), false); if (v.isNotEmpty() && v != c->genre) { proc.setMetaProp(c->name, "genre", v); refresh(); } } };
        typeC.onChange = [this] { if (auto* c = cur()) { const auto v = typeC.getText(); if (v.isNotEmpty() && v != c->type) { proc.setMetaProp(c->name, "type", v); refresh(); } } };
        noteE.onFocusLost = noteE.onEscapeKey = [this] { if (auto* c = cur()) if (noteE.getText() != c->note) proc.setMetaProp(c->name, "note", noteE.getText()); };
        tagE.onReturnKey = [this] { if (auto* c = cur()) { auto t = c->tags; const auto sug = tagSuggest(); const auto v = sug.isEmpty() ? canon(tagE.getText().trim(), true) : sug[0]; if (v.isNotEmpty() && ! t.contains(v, true)) { t.add(v); setTags(*c, t); } tagE.clear(); } };
        tagE.onTextChange = [this] { repaint(); };
        genE.onReturnKey = [this] { generateFromText(genE.getText()); };
        proc.patchChanged.addChangeListener(this);
    }
    ~PresetBrowser() override { proc.patchChanged.removeChangeListener(this); }
    void changeListenerCallback(juce::ChangeBroadcaster*) override { if (isVisible()) refresh(); }
    // ------------------------------------------------------------ data
    const Row* cur() const { const Row* f = nullptr; for (auto& r : all) if (r.name == proc.patchName) { if (r.user) return &r; if (f == nullptr) f = &r; } return f; }
    void refresh() { all = proc.allPresets(); syncDetail(); repaint(); }
    juce::String canon(const juce::String& v, bool tag) const // an existing spelling wins, so Hardstyle and hardstyle stay one; a new one starts with a capital
    { if (v.isEmpty()) return v; for (auto& r : all) { if (tag) { for (auto& t : r.tags) if (t.equalsIgnoreCase(v)) return t; } else if (r.genre.equalsIgnoreCase(v)) return r.genre; } return v.substring(0, 1).toUpperCase() + v.substring(1); }
    juce::StringArray tagSuggest() const // tags already used that start with (or contain) what is typed, best first, not already on this preset
    { const auto q = tagE.getText().trim().toLowerCase(); juce::StringArray a, b; if (q.isEmpty()) return a; const auto* c = cur(); for (auto& r : all) for (auto& t : r.tags) { if (a.contains(t, true) || b.contains(t, true) || (c && c->tags.contains(t, true))) continue; const auto l = t.toLowerCase(); if (l.startsWith(q)) a.add(t); else if (l.contains(q)) b.add(t); } a.sortNatural(); b.sortNatural(); a.addArray(b); a.removeRange(4, a.size()); return a; }
    void setTags(const Row& r, const juce::StringArray& t) { juce::Array<juce::var> a; for (auto& s : t) a.add(s); proc.setMetaProp(r.name, "tags", a); refresh(); }
    void setRating(const Row& r, int n) { proc.setMetaProp(r.name, "rating", r.rating == n ? 0 : n); refresh(); }
    void syncDetail()
    {
        const auto* c = cur(); const bool on = isVisible() && c != nullptr;
        for (auto* w : std::initializer_list<juce::Component*> { &nameE, &typeC, &genreE, &tagE, &noteE }) w->setVisible(on);
        amt.setVisible(isVisible()); genE.setVisible(isVisible()); seedE.setVisible(isVisible()); search.setVisible(isVisible());
        if (c == nullptr) return;
        nameE.setText(c->name, false); nameE.setReadOnly(! c->user); typeC.setText(c->type, juce::dontSendNotification); if (typeC.getText() != c->type) typeC.setSelectedId(0, juce::dontSendNotification);
        genreE.setText(c->genre, false); noteE.setText(c->note, false);
    }
    static bool wordsIn(const juce::String& q, const juce::String& hay) { for (auto& w : juce::StringArray::fromTokens(q.toLowerCase(), " ", "")) if (w.isNotEmpty() && ! hay.contains(w)) return false; return true; }
    bool match(const Row& r) const
    {
        const auto q = search.getText(); if (q.isNotEmpty() && ! wordsIn(q, (r.name + " " + r.type + " " + r.genre + " " + r.tags.joinIntoString(" ") + " " + r.note).toLowerCase())) return false;
        if (fType.isNotEmpty() && r.type != fType) return false; if (fGenre.isNotEmpty() && ! r.genre.equalsIgnoreCase(fGenre)) return false; if (fTag.isNotEmpty() && ! r.tags.contains(fTag, true)) return false;
        if (r.rating < minR) return false; if (fShow == "My presets" && ! r.user) return false; if (fShow == "Factory" && r.user) return false; if (favOnly && ! r.fav) return false; return true;
    }
    struct Item { bool header = false; juce::String text; Row r; };
    mutable std::vector<Row> visM;
    std::vector<Item> items()
    {
        std::vector<Item> out; vis.clear(); std::vector<Row> m; for (auto& r : all) if (match(r)) m.push_back(r);
        auto byName = [](const Row& a, const Row& b) { return a.name.compareIgnoreCase(b.name) < 0; };
        auto add = [&](const juce::String& h, std::vector<Row> v) { if (v.empty()) return; if (h.isNotEmpty()) out.push_back({ true, h, {} }); for (auto& r : v) { out.push_back({ false, {}, r }); vis.push_back(r); } };
        if (sortI == 0)
        {
            std::vector<Row> mine, st; for (auto& r : m) { if (r.user) mine.push_back(r); else if (r.start) st.push_back(r); } std::sort(mine.begin(), mine.end(), byName); std::sort(st.begin(), st.end(), byName);
            add("MY PRESETS", mine); add("START HERE", st);
            static const char* lab[] = { "LEADS", "PLUCKS", "BASSES", "KEYS", "PADS", "ARPS", "FX" };
            for (int t = 0; t < kTypes.size(); ++t) { std::vector<Row> v; for (auto& r : m) if (! r.user && ! r.start && r.type == kTypes[t]) v.push_back(r); std::sort(v.begin(), v.end(), byName); add(lab[t], v); }
            std::vector<Row> oth; for (auto& r : m) if (! r.user && ! r.start && ! kTypes.contains(r.type)) oth.push_back(r); std::sort(oth.begin(), oth.end(), byName); add("OTHER", oth);
        }
        else
        {
            if (sortI == 1) std::sort(m.begin(), m.end(), byName);
            else if (sortI == 2) std::sort(m.begin(), m.end(), [&](const Row& a, const Row& b) { return a.rating != b.rating ? a.rating > b.rating : byName(a, b); });
            else std::sort(m.begin(), m.end(), [&](const Row& a, const Row& b) { return a.added != b.added ? a.added > b.added : byName(a, b); });
            add(juce::StringArray { "", "NAME", "RATING", "NEWEST" }[sortI], m);
        }
        return out;
    }
    void load(const Row& r) { if (r.user) proc.loadUserPreset(r.file); else proc.setCurrentProgram(r.idx); refresh(); }
    // ------------------------------------------------------------ actions
    void open() { all = proc.allPresets(); scroll = 0; setVisible(true); toFront(false); syncDetail(); grabKeyboardFocus(); search.grabKeyboardFocus(); search.selectAll(); repaint(); }
    void close() { setVisible(false); syncDetail(); ed.rebindAll(); }
    bool keyPressed(const juce::KeyPress& k, juce::Component*) override
    {
        if (k == juce::KeyPress::escapeKey) { close(); return true; } if (k == juce::KeyPress::returnKey && search.hasKeyboardFocus(true)) { close(); return true; }
        if (! (search.hasKeyboardFocus(true)) || (k != juce::KeyPress::downKey && k != juce::KeyPress::upKey)) return false;
        items(); if (vis.empty()) return true; int i = -1; for (int j = 0; j < (int) vis.size(); ++j) if (vis[(size_t) j].name == proc.patchName) i = j;
        i = k == juce::KeyPress::downKey ? juce::jmin((int) vis.size() - 1, i + 1) : juce::jmax(0, i < 0 ? 0 : i - 1); load(vis[(size_t) i]); return true;
    }
    bool keyPressed(const juce::KeyPress& k) override
    {
        const auto ch = k.getTextCharacter(); /* typing anywhere in the browser goes to the search box */
        if (juce::Component::getCurrentlyFocusedComponent() == this && ch > 32 && ch != 127 && ! k.getModifiers().isCommandDown() && ! k.getModifiers().isCtrlDown() && ! k.getModifiers().isAltDown()) { search.grabKeyboardFocus(); search.selectAll(); search.insertTextAtCaret(juce::String::charToString(ch)); return true; }
        return keyPressed(k, this);
    }
    void savePrompt(const juce::String& title, std::function<void(const juce::String&)> done)
    {
        auto* aw = new juce::AlertWindow(title, "Name of your preset:", juce::MessageBoxIconType::NoIcon, &ed); aw->addTextEditor("n", proc.freshUserName(proc.patchName)); aw->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey)); aw->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
        juce::Component::SafePointer<PresetBrowser> self(this); aw->enterModalState(true, juce::ModalCallbackFunction::create([self, aw, done](int r) { if (r == 1 && self != nullptr) { const auto n = aw->getTextEditorContents("n").trim(); if (n.isNotEmpty()) done(n); } }), true);
    }
    void saveAsNew(const juce::String& nm)
    {
        const auto* c = cur(); const juce::String ty = c ? c->type : "Lead", ge = c ? c->genre : "My preset", note = c ? c->note : juce::String(); const auto tags = c ? c->tags : juce::StringArray(); const bool existed = proc.userPresetDir().getChildFile(juce::File::createLegalFileName(nm) + ".wwpreset").existsAsFile();
        if (! proc.saveUserPreset(nm)) { say("Could not save"); return; }
        if (! existed) { proc.setMetaProp(nm, "type", ty); proc.setMetaProp(nm, "genre", ge); proc.setMetaProp(nm, "note", note); juce::Array<juce::var> a; for (auto& s : tags) a.add(s); proc.setMetaProp(nm, "tags", a); }
        refresh(); say("Saved " + nm);
    }
    void saveSound() { const auto* c = cur(); if (c != nullptr && c->user) { proc.saveUserPreset(c->name); refresh(); say("Saved " + c->name); } else savePrompt("Save preset", [this](const juce::String& n) { saveAsNew(n); }); }
    void duplicate() { const auto* c = cur(); saveAsNew(proc.freshUserName((c ? c->name : proc.patchName) + " copy")); }
    void deleteCur()
    {
        const auto* c = cur(); if (c == nullptr || ! c->user) return; const auto nm = c->name; juce::Component::SafePointer<PresetBrowser> self(this);
        juce::AlertWindow::showAsync(juce::MessageBoxOptions().withIconType(juce::MessageBoxIconType::NoIcon).withTitle("Delete preset").withMessage("Delete \"" + nm + "\"? The file is removed.").withButton("Delete").withButton("Keep"), [self, nm](int r) { if (r == 1 && self != nullptr) { self->proc.deleteUserPreset(nm); self->refresh(); self->say("Deleted " + nm); } });
    }
    void exportCur()
    {
        const auto* c = cur(); const juce::String nm = c ? c->name : proc.patchName; auto* o = new juce::DynamicObject(); juce::var v(o); o->setProperty("ww", 1); o->setProperty("name", nm); o->setProperty("type", c ? c->type : "Lead"); o->setProperty("genre", c ? c->genre : "");
        juce::Array<juce::var> a; if (c) for (auto& s : c->tags) a.add(s); o->setProperty("tags", a); o->setProperty("note", c ? c->note : ""); o->setProperty("state", proc.capturePatch()); const auto text = juce::JSON::toString(v, true);
        fc = std::make_unique<juce::FileChooser>("Export preset", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(juce::File::createLegalFileName(nm) + ".json"), "*.json");
        juce::Component::SafePointer<PresetBrowser> self(this); fc->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [self, text](const juce::FileChooser& f) { if (self != nullptr && f.getResult() != juce::File() && f.getResult().replaceWithText(text)) self->say("Exported"); });
    }
    void importFile()
    {
        fc = std::make_unique<juce::FileChooser>("Import preset", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.json;*.wwpreset");
        juce::Component::SafePointer<PresetBrowser> self(this); fc->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [self](const juce::FileChooser& f)
        {
            if (self == nullptr || f.getResult() == juce::File()) return; const auto v = juce::JSON::parse(f.getResult()); const auto st = v["state"]; if (! v.isObject() || ! st.isObject() || ! st["p"].isObject()) { self->say("That is not a WhiskerWave preset"); return; }
            auto& P = self->proc; const auto nm = P.freshUserName(v["name"].toString().isNotEmpty() ? v["name"].toString() : f.getResult().getFileNameWithoutExtension()); P.applyPatch(st, nm); P.saveUserPreset(nm);
            P.setMetaProp(nm, "type", v["type"].toString().isNotEmpty() ? v["type"].toString() : "Lead"); P.setMetaProp(nm, "genre", v["genre"].toString().isNotEmpty() ? v["genre"].toString() : "Imported"); P.setMetaProp(nm, "note", v["note"].toString());
            if (v["tags"].isArray()) P.setMetaProp(nm, "tags", v["tags"]); self->refresh(); self->say("Imported " + nm);
        });
    }
    // ------------------------------------------------------------ randomize, mutate, generate (same rules as ui4b.js)
    juce::AudioProcessorParameter* P(const juce::String& k) const { const int j = pidx(k.toStdString()); return j < 0 ? nullptr : proc.apvts.getParameter(kParams[j].id); }
    float getV(const juce::String& k, float d) const { const int j = pidx(k.toStdString()); return j < 0 ? d : proc.paramValue(j); }
    void setV(const juce::String& k, float v) { if (auto* p = dynamic_cast<juce::RangedAudioParameter*>(P(k))) p->setValueNotifyingHost(p->convertTo0to1(v)); }
    void mulV(const juce::String& k, float f, float lo, float hi) { setV(k, juce::jlimit(lo, hi, getV(k, 0) * f)); }
    void rndAround(const juce::String& k, float a)
    {
        auto* p = dynamic_cast<juce::RangedAudioParameter*>(P(k)); if (p == nullptr) return; auto& r = juce::Random::getSystemRandom(); const float old = p->convertFrom0to1(p->getValue());
        float v = p->convertFrom0to1(juce::jlimit(0.f, 1.f, p->getValue() + (r.nextFloat() * 2 - 1) * a));
        if (k == "e1.a" && v > 800 && old <= 800) v = 800; if (k == "e1.r" && v > 3000 && old <= 3000) v = 3000; if (k == "f1.cut" && v < 120) v = 120; if (k == "f1.res" && v > .85f) v = .85f; if (k == "e1.s" && v < .05f) v = .05f;
        p->setValueNotifyingHost(p->convertTo0to1(v));
    }
    void snap() { undoState = proc.capturePatch(); undoName = proc.patchName; }
    void finishGen(const juce::String& name, const juce::String& msg) { proc.patchName = name; proc.commitChains(); proc.commitSlots(); proc.histCommit("Generate"); proc.patchChanged.sendChangeMessage(); ed.rebindAll(); say(msg); }
    int ft(const char* n) const { for (int i = 0; i < kNumFilterTypes; ++i) if (juce::String(kFilterNames[i]) == n) return i; return -1; }
    void addFx(const char* type) { if (auto n = proc.makeNode(type)) proc.chains[0].push_back(n); }
    // seed sounds and the section randomizer: the same rules and random numbers as the mockup (SeedGen.h)
    juce::var seedPatch(uint32_t seed) const
    {
        const auto g = seedgen::build(seed); auto* o = new juce::DynamicObject(); juce::var v(o); o->setProperty("v", 10);
        auto* p = new juce::DynamicObject(); for (auto& kv : g.p) p->setProperty(juce::Identifier(kv.first), kv.second); o->setProperty("p", juce::var(p));
        auto* tb = new juce::DynamicObject(); for (auto k : { "a", "b", "c", "d", "e", "f" }) tb->setProperty(k, "Sine to Saw"); for (auto& kv : g.tabs) tb->setProperty(juce::Identifier(kv.first), kv.second); o->setProperty("tabs", juce::var(tb));
        auto* sb = new juce::DynamicObject(); for (auto& kv : g.smpb) sb->setProperty(juce::Identifier(kv.first), kv.second); o->setProperty("smpb", juce::var(sb));
        auto* ch = new juce::DynamicObject(); for (auto& kv : g.chains) { juce::Array<juce::var> l; for (auto& n : kv.second) l.add(seedgen::nodeVar(n)); ch->setProperty(juce::Identifier(kv.first), l); } o->setProperty("chains", juce::var(ch));
        o->setProperty("slots", seedgen::slotsVar(g)); o->setProperty("type", g.cat); return v;
    }
    void seedMake(uint32_t seed)
    {
        if (seed < 1 || seed > 999999999u) { say("A seed is a whole number from 1 to 999999999"); return; }
        snap(); const auto pv = seedPatch(seed); proc.applyPatch(pv, "Seed " + juce::String((int) seed)); lastSeed = seed; seedE.setText(juce::String((int) seed), false);
        finishGen("Seed " + juce::String((int) seed), "Seed " + juce::String((int) seed) + ": " + pv["type"].toString());
    }
    void randomize(bool mutate)
    {
        const uint32_t seed = 1u + (uint32_t) juce::Random::getSystemRandom().nextInt(999999999); const double a = mutate ? juce::jmin(amt.getValue() / 100.0, .35) * .6 : amt.getValue() / 100.0;
        if (mask == (1 << kNumSeedSections) - 1 && a >= 1) { seedMake(seed); return; }
        snap(); const auto* c = cur(); const auto g = seedgen::build(seed, c != nullptr ? c->type : juce::String()); const auto merged = seedgen::merge(proc.capturePatch(), g, mask, a);
        proc.applyPatch(merged, "Random " + juce::String((int) seed)); lastSeed = seed;
        juce::StringArray on; for (int i = 0; i < kNumSeedSections; ++i) if (mask & (1 << i)) on.add(kSeedSections[i]);
        finishGen("Random " + juce::String((int) seed), (mutate ? "Mutated (" : "Randomized (") + on.joinIntoString(", ") + ")");
    }
    void undoGen() { if (! undoState.isObject()) { say("Nothing to undo"); return; } const auto s = undoState; const auto n = undoName; undoState = juce::var(); proc.applyPatch(s, n); refresh(); say("Restored"); }
    void generateFromText(const juce::String& txt)
    {
        const auto w = juce::StringArray::fromTokens(txt.toLowerCase().retainCharacters("abcdefghijklmnopqrstuvwxyz0123456789 "), " ", ""); if (w.isEmpty()) { say("Describe the sound first, for example: dark wobble bass"); return; }
        snap(); auto& rn = juce::Random::getSystemRandom(); auto has = [&](const char* s) { return w.contains(s); };
        static const std::pair<const char*, const char*> cats[] = { { "lead", "Lead" }, { "leads", "Lead" }, { "pluck", "Pluck" }, { "plucks", "Pluck" }, { "stab", "Pluck" }, { "bass", "Bass" }, { "sub", "Bass" }, { "keys", "Keys" }, { "piano", "Keys" }, { "organ", "Keys" }, { "pad", "Pad" }, { "pads", "Pad" }, { "strings", "Pad" }, { "arp", "Arp" }, { "arpeggio", "Arp" }, { "fx", "FX" }, { "riser", "FX" }, { "impact", "FX" }, { "sweep", "FX" } };
        juce::String cat; for (auto& x : w) { for (auto& c : cats) if (x == c.first) { cat = c.second; break; } if (cat.isNotEmpty()) break; }
        std::vector<Row> pool, pg; for (auto& r : all) if (! r.user && (cat.isEmpty() || r.type == cat)) { pool.push_back(r); bool g = false; for (auto& x : w) if (r.genre.toLowerCase().contains(x) || r.name.toLowerCase().contains(x) || r.tags.contains(x, true)) g = true; if (g) pg.push_back(r); }
        if (! pg.empty()) pool = pg; if (pool.empty()) for (auto& r : all) if (! r.user) { pool.push_back(r); break; } if (pool.empty()) return;
        const auto base = pool[(size_t) rn.nextInt((int) pool.size())]; proc.setCurrentProgram(base.idx);
        if (has("dark") || has("deep") || has("dull")) mulV("f1.cut", .4f, 60, 20000); if (has("bright") || has("airy") || has("shiny")) mulV("f1.cut", 2.4f, 60, 18000);
        if (has("warm")) { if (ft("Warm Diode") >= 0) setV("f1.type", (float) ft("Warm Diode")); mulV("f1.cut", .8f, 60, 20000); }
        if (has("soft") || has("smooth") || has("slow") || has("gentle")) { setV("e1.a", juce::jmax(getV("e1.a", 0), 140.f)); setV("e1.r", juce::jmax(getV("e1.r", 0), 700.f)); }
        if (has("hard") || has("aggressive") || has("angry") || has("harsh") || has("growl") || has("dirty")) { addFx("dist"); setV("f1.res", juce::jmin(.8f, getV("f1.res", 0) + .15f)); }
        if (has("wobble") || has("wub") || has("dubstep")) { SlotDesc s; s.s = "l1"; s.d = "f1.cut"; s.a = .6; proc.slots.push_back(s); setV("l1.rate", 2.6f); setV("l1.sync", 0); setV("f1.res", juce::jmax(getV("f1.res", 0), .35f)); }
        if (has("acid") || has("squelch")) { if (ft("Acid 18") >= 0) setV("f1.type", (float) ft("Acid 18")); setV("f1.res", .75f); setV("f1.env", juce::jmax(getV("f1.env", 0), .55f)); }
        if (has("wide") || has("huge") || has("big") || has("thick")) { setV("a.uv", juce::jmax(getV("a.uv", 0), 6.f)); setV("a.ud", juce::jmax(getV("a.ud", 0), .35f)); setV("a.us", 1); addFx("image"); }
        if (has("mono") || has("solo")) setV("vmode", 1);
        if (has("evolving") || has("moving") || has("morph") || has("morphing")) { SlotDesc s; s.s = "l3"; s.d = "a.pos"; s.a = .5; proc.slots.push_back(s); setV("l3.rate", .15f); }
        if ((has("vowel") || has("vocal") || has("choir") || has("voice")) && ft("Vowel AEIOU") >= 0) setV("f1.type", (float) ft("Vowel AEIOU"));
        if (has("lofi") || has("crunchy") || has("crushed")) addFx("crush");
        if (has("space") || has("spacey") || has("ambient") || has("huge") || has("reverb")) addFx("verb"); if (has("delay") || has("echo")) addFx("delay");
        if (has("sub")) setV("s.sub", 1); if (has("noisy") || has("breath") || has("air")) { setV("s.nz", 1); setV("s.nl", .25f); }
        juce::String nm; for (auto& x : w) nm += (nm.isEmpty() ? "" : " ") + x.substring(0, 1).toUpperCase() + x.substring(1); nm = nm.substring(0, 28);
        finishGen(nm, "Generated \"" + nm + "\" from " + base.name + ". Save it if you like it.");
    }
    // ------------------------------------------------------------ painting
    float chips(juce::Graphics& g, float x, float y, float w, const juce::StringArray& labels, std::function<bool(int)> on, std::function<void(int)> fn)
    {
        float cx = x, cy = y; const auto f = font(10.5f, 500, false, 1.f);
        for (int i = 0; i < labels.size(); ++i)
        {
            const float cw = tw(labels[i].toUpperCase(), f) + 26; if (cx + cw > x + w) { cx = x; cy += 36; } const auto r = rc(cx, cy, cw, 28); const bool o = on(i);
            paintBox(g, r, o ? cSelBg : cBtn, o ? cGold : cLine, 14); paintText(g, labels[i].toUpperCase(), r, o ? cGold : cText, f); hits.push_back({ r, [fn, i] { fn(i); }, false }); cx += cw + 8;
        }
        return cy + 28;
    }
    void stars(juce::Graphics& g, juce::Rectangle<float> r, int n, float sz, std::function<void(int)> fn, bool inList)
    {
        const float s = r.getWidth() / 5.f; for (int i = 0; i < 5; ++i) { const auto c = rc(r.getX() + i * s, r.getY(), s, r.getHeight()); paintText(g, i < n ? juce::String(juce::CharPointer_UTF8("\xe2\x98\x85")) : juce::String(juce::CharPointer_UTF8("\xe2\x98\x86")), c, i < n ? cGold : cDim, font(sz)); hits.push_back({ c, [fn, i] { fn(i + 1); }, inList }); }
    }
    void paint(juce::Graphics& g) override
    {
        hits.clear(); g.fillAll(juce::Colour(0xb0000000)); const auto B = box(); paintBox(g, B, cPanel, cLilac, 10);
        paintText(g, "PRESET BROWSER", R(24, 14, 500, 34), cGold, font(26, 700, false, 2.5f), juce::Justification::centredLeft); g.setColour(cLine); g.fillRect(R(0, 60, 1180, 1));
        const auto its = items(); const auto L = listR(); paintBox(g, L, cDisp, cLine, 8);
        // list
        { juce::Graphics::ScopedSaveState ss(g); g.reduceClipRegion(L.toNearestInt()); float y = L.getY() + 8 - scroll; const int curRow = -1; juce::ignoreUnused(curRow);
          for (auto& it : its)
          {
              if (it.header) { paintText(g, it.text, rc(L.getX() + 14, y, 300, 24), cGold, font(10.5f, 700, false, 2.f), juce::Justification::centredLeft); y += 26; continue; }
              const auto rr = rc(L.getX() + 8, y, L.getWidth() - 16, 37); const bool on = it.r.name == proc.patchName; const Row r = it.r;
              if (rr.getBottom() > L.getY() && rr.getY() < L.getBottom())
              {
                  paintBox(g, rr, on ? cSelBg : cBtn, on ? cLilac : cLine, 6); hits.push_back({ rr, [this, r] { load(r); }, true });
                  const auto hr = rc(rr.getX() + 6, rr.getY(), 28, rr.getHeight()); paintText(g, r.fav ? juce::String(juce::CharPointer_UTF8("\xe2\x99\xa5")) : juce::String(juce::CharPointer_UTF8("\xe2\x99\xa1")), hr, r.fav ? cPink : cDim, font(16)); hits.push_back({ hr, [this, r] { proc.toggleFav(r.name); refresh(); }, true });
                  paintText(g, r.name, rc(rr.getX() + 38, rr.getY(), 150, rr.getHeight()), cText, font(14, 700), juce::Justification::centredLeft);
                  paintText(g, r.type.toUpperCase(), rc(rr.getRight() - 150, rr.getY(), 50, rr.getHeight()), cDim, font(9.5f, 500, false, 1.5f), juce::Justification::centredRight);
                  stars(g, rc(rr.getRight() - 94, rr.getY(), 90, rr.getHeight()), r.rating, 11, [this, r](int n) { setRating(r, n); }, true);
              }
              y += 41;
          }
          if (its.empty()) paintText(g, "Nothing matches. Clear the search or a filter.", L.reduced(10), cDim, font(12));
          contentH = y + scroll - L.getY(); }
        scroll = juce::jlimit(0.f, juce::jmax(0.f, contentH - L.getHeight()), scroll);
        // right column
        const float X = 387, W = 446; float y = 77;
        auto cap = [&](const juce::String& t) { paintText(g, t, R(X, y, W, 14), cAcc, font(10, 700, false, 2.f), juce::Justification::centredLeft); y += 20; };
        cap("SEARCH"); y += 40 + 16;
        cap("SORT"); { const auto ab = R(X, y, 0, 0).getTopLeft(); y = chips(g, ab.x, ab.y, W, { "Groups", "Name", "Rating", "Newest" }, [this](int i) { return sortI == i; }, [this](int i) { sortI = i; scroll = 0; repaint(); }) - box().getY() + 16; }
        const float midTop0 = y; midTop = midTop0; g.saveState(); g.reduceClipRegion(R(X - 4, midTop0 - 2, W + 8, 662 - midTop0).toNearestInt()); y -= scroll2; const size_t h0 = hits.size();
        auto countOf = [&](std::function<juce::StringArray(const Row&)> f) { std::map<juce::String, int> m; std::map<juce::String, std::map<juce::String, int>> sp; for (auto& r : all) for (auto& v : f(r)) { const auto k = v.trim().toLowerCase(); if (k.isEmpty()) continue; ++m[k]; ++sp[k][v.trim()]; } // upper and lower case count as one
            std::vector<std::pair<juce::String, int>> v; for (auto& kv : m) { juce::String best; int bn = -1; for (auto& s2 : sp[kv.first]) if (s2.second > bn || (s2.second == bn && s2.first < best)) { best = s2.first; bn = s2.second; } v.push_back({ best, kv.second }); } std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.second != b.second ? a.second > b.second : a.first.compareIgnoreCase(b.first) < 0; }); return v; };
        auto row = [&](const juce::String& label, juce::StringArray vals, const juce::String& key, juce::String* sel, int lim, bool favChip)
        {
            if (vals.isEmpty() || (vals.size() < 2 && ! favChip)) { if (! favChip) return; }
            juce::StringArray shown = vals; const bool ex = more[key]; if (! ex && vals.size() > lim) shown.removeRange(lim, vals.size() - lim); const int nFav = favChip ? 1 : 0; const int nMore = vals.size() > lim ? 1 : 0; juce::StringArray labs;
            if (favChip) labs.add(juce::String(juce::CharPointer_UTF8("\xe2\x99\xa5")) + " Favorites"); labs.addArray(shown); if (nMore) labs.add(ex ? "Less" : "+" + juce::String(vals.size() - lim) + " more");
            cap(label); const auto o = R(X, y, 0, 0).getTopLeft();
            y = chips(g, o.x, o.y, W, labs, [&, shown, nFav](int i) { if (i < nFav) return favOnly; if (i - nFav < shown.size()) return *sel == shown[i - nFav]; return false; },
                      [this, shown, nFav, key, sel, ex](int i) { if (i < nFav) favOnly = ! favOnly; else if (i - nFav < shown.size()) *sel = (*sel == shown[i - nFav]) ? juce::String() : shown[i - nFav]; else more[key] = ! ex; scroll = 0; repaint(); }) - box().getY() + 16;
        };
        { juce::StringArray tv; auto tc = countOf([](const Row& r) { return juce::StringArray(r.type); }); for (auto& t : kTypes) for (auto& c : tc) if (c.first == t) tv.add(t); for (auto& c : tc) if (! kTypes.contains(c.first)) tv.add(c.first); row("TYPE", tv, "t", &fType, 99, false); }
        { juce::StringArray v; for (auto& c : countOf([](const Row& r) { return juce::StringArray(r.genre); })) v.add(c.first); row("GENRE", v, "g", &fGenre, 10, false); }
        { juce::StringArray v; for (auto& c : countOf([](const Row& r) { return r.tags; })) v.add(c.first); row("TAGS", v, "tg", &fTag, 10, false); }
        { bool any = false; for (auto& r : all) any = any || r.rating >= 3; if (any) { cap("MIN RATING"); const auto o = R(X, y, 0, 0).getTopLeft(); y = chips(g, o.x, o.y, W, { juce::String(juce::CharPointer_UTF8("\xe2\x98\x85")) + "3+", juce::String(juce::CharPointer_UTF8("\xe2\x98\x85")) + "4+", juce::String(juce::CharPointer_UTF8("\xe2\x98\x85")) + "5" }, [this](int i) { return minR == i + 3; }, [this](int i) { minR = minR == i + 3 ? 0 : i + 3; scroll = 0; repaint(); }) - box().getY() + 16; } }
        { juce::StringArray v; bool u = false, f = false; for (auto& r : all) { u = u || r.user; f = f || ! r.user; } if (u) v.add("My presets"); if (f) v.add("Factory"); row("SHOW", v, "s", &fShow, 99, true); }
        if (! proc.recent.isEmpty()) { cap("HISTORY (CLICK TO GO BACK)"); const auto o = R(X, y, 0, 0).getTopLeft(); const auto rec = proc.recent; y = chips(g, o.x, o.y, W, rec, [](int) { return false; }, [this, rec](int i) { for (auto& r : all) if (r.name == rec[i]) { load(r); break; } }) - box().getY() + 16; }
        if (y + 52 < 660) { g.setColour(cDim); g.setFont(font(11)); g.drawFittedText("Click a sound to load it, use the arrow keys to step through the list, Enter to close. The heart marks your favorites. At the right: rate, tag, note, duplicate or delete the loaded preset, and Generate new sounds.", R(X, y, W, 52).toNearestInt(), juce::Justification::topLeft, 4, 1.f); }
        midH = y + scroll2 - midTop0; g.restoreState(); { const auto clipR = R(X - 4, midTop0 - 2, W + 8, 662 - midTop0); hits.erase(std::remove_if(hits.begin() + (long) h0, hits.end(), [&](const Hit& h) { return ! clipR.intersects(h.r); }), hits.end()); }
        if (midH > 662 - midTop0) { g.setColour(cDim); g.setFont(font(10)); g.drawText(scroll2 + 662 - midTop0 < midH ? juce::String(juce::CharPointer_UTF8("\xe2\x96\xbc more below (wheel)")) : juce::String(juce::CharPointer_UTF8("\xe2\x96\xb2 top above")), R(X + W - 140, 662, 140, 12), juce::Justification::centredRight, false); }
        // divider and details
        g.setColour(cLine); g.fillRect(R(843, 77, 1, 579)); const float X3 = 855; const auto* c = cur();
        paintText(g, "DETAILS", R(X3, 77, 300, 22), cText, font(15, 700, false, .5f), juce::Justification::centredLeft);
        if (c == nullptr) { g.setColour(cDim); g.setFont(font(12)); g.drawFittedText("\"" + proc.patchName + "\" is not saved yet. Save it to give it a category, genre, tags, rating and notes.", R(X3, 111, 300, 60).toNearestInt(), juce::Justification::topLeft, 3, 1.f); }
        else
        {
            const Row r = *c; stars(g, R(X3, 185, 150, 26), r.rating, 22, [this, r](int n) { setRating(r, n); }, false);
            const auto hr = R(X3 + 170, 185, 30, 26); paintText(g, r.fav ? juce::String(juce::CharPointer_UTF8("\xe2\x99\xa5")) : juce::String(juce::CharPointer_UTF8("\xe2\x99\xa1")), hr, r.fav ? cPink : cDim, font(22)); hits.push_back({ hr, [this, r] { proc.toggleFav(r.name); refresh(); }, false });
            { const auto o = R(X3, 222, 0, 0).getTopLeft(); chips(g, o.x, o.y, 300, [&] { juce::StringArray t; for (auto& s : r.tags) t.add(s + " x"); return t; }(), [](int) { return true; }, [this, r](int i) { auto t = r.tags; t.remove(i); setTags(r, t); }); }
            { const auto sug = tagSuggest(); if (sug.isEmpty() && r.tags.size() > 0 && tagE.getText().isEmpty()) paintText(g, "Click a tag to remove it.", R(X3, 314, 300, 26), cDim, font(10.5f), juce::Justification::centredLeft);
              else if (! sug.isEmpty()) { const auto o = R(X3, 316, 0, 0).getTopLeft(); juce::StringArray lab; for (auto& t : sug) lab.add("+ " + t); chips(g, o.x, o.y, 300, lab, [](int) { return false; }, [this, r, sug](int i) { auto t = r.tags; if (! t.contains(sug[i], true)) { t.add(sug[i]); setTags(r, t); } tagE.clear(); }); } }
        }
        // buttons
        auto btn = [&](const juce::String& t, juce::Rectangle<float> rr, bool on, std::function<void()> fn) { paintBox(g, rr, on ? cSelBg : cBtn, on ? cLilac : cLine); paintText(g, t, rr, on ? cMist : cText, font(11.5f)); hits.push_back({ rr, fn, false }); };
        const bool usr = c != nullptr && c->user; float bx = X3; auto place = [&](const juce::String& t, bool on, std::function<void()> fn, float yy) { const float w2 = tw(t, font(11.5f)) + 22; btn(t, R(bx, yy, w2, 26), on, fn); bx += w2 + 6; };
        place(usr ? "Save sound" : "Save as new", true, [this] { saveSound(); }, 392); if (usr) place("Save as new", false, [this] { savePrompt("Save preset", [this](const juce::String& n) { saveAsNew(n); }); }, 392); place("Duplicate", false, [this] { duplicate(); }, 392);
        bx = X3; if (usr) place("Delete", false, [this] { deleteCur(); }, 424); place("Export", false, [this] { exportCur(); }, 424); place("Import", false, [this] { importFile(); }, 424);
        // generate
        paintText(g, "GENERATE", R(X3, 462, 120, 22), cText, font(15, 700, false, .5f), juce::Justification::centredLeft);
        paintText(g, "AMOUNT", R(X3 + 84, 462, 56, 22), cDim, font(10, 600, false, 1.f), juce::Justification::centredRight); paintText(g, juce::String((int) amt.getValue()) + "%", R(1124, 462, 40, 22), cText, font(12), juce::Justification::centredRight);
        { // the sections, any mix (same chips as the mockup)
            bx = X3; float yy = 490; auto chip = [&](const juce::String& t, bool on, std::function<void()> fn) { const float w2 = tw(t, font(10.5f)) + 14; if (bx + w2 > X3 + 300) { bx = X3; yy += 25; } const auto rr = R(bx, yy, w2, 22); paintBox(g, rr, on ? cSelBg : cBtn, on ? cLilac : cLine); paintText(g, t, rr, on ? cMist : cText, font(10.5f)); hits.push_back({ rr, fn, false }); bx += w2 + 3; };
            for (int i = 0; i < kNumSeedSections; ++i) chip(kSeedSections[i], (mask & (1 << i)) != 0, [this, i] { mask ^= 1 << i; repaint(); });
            chip("All / none", false, [this] { mask = mask ? 0 : (1 << kNumSeedSections) - 1; repaint(); });
        }
        btn("Randomize", R(X3, 582, 90, 26), true, [this] { randomize(false); }); btn("Mutate", R(X3 + 96, 582, 70, 26), false, [this] { randomize(true); }); btn("Undo", R(X3 + 172, 582, 60, 26), false, [this] { undoGen(); });
        btn("Make", R(X3 + 166, 546, 60, 28), true, [this] { seedMake((uint32_t) seedE.getText().getLargeIntValue()); }); btn("Copy", R(X3 + 232, 546, 68, 28), false, [this] { if (lastSeed) { juce::SystemClipboard::copyTextToClipboard(juce::String((int) lastSeed)); say("Seed " + juce::String((int) lastSeed) + " copied"); } });
        btn("Generate", R(X3 + 226, 614, 74, 28), true, [this] { generateFromText(genE.getText()); });
        // footer
        g.setColour(cLine); g.fillRect(R(0, 672, 1180, 1)); paintText(g, juce::String((int) vis.size()) + " sounds", R(24, 684, 200, 24), cDim, font(12, 500, false, 1.f), juce::Justification::centredLeft);
        if (status.isNotEmpty()) paintText(g, status, R(200, 684, 520, 24), cAcc, font(12), juce::Justification::centredLeft);
        float fx = 1180 - 24; auto foot = [&](const juce::String& t, bool on, std::function<void()> fn) { const float w2 = tw(t, font(12)) + 28; fx -= w2; btn(t, R(fx, 683, w2, 26), on, fn); fx -= 8; };
        foot("Close", true, [this] { close(); }); foot("Save current", false, [this] { savePrompt("Save preset", [this](const juce::String& n) { saveAsNew(n); }); }); foot("Export", false, [this] { exportCur(); }); foot("Import", false, [this] { importFile(); });
        foot("Random preset", false, [this] { items(); if (! vis.empty()) load(vis[(size_t) juce::Random::getSystemRandom().nextInt((int) vis.size())]); });
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        if (! box().contains(e.position)) { close(); return; }
        for (int i = (int) hits.size() - 1; i >= 0; --i) if (hits[(size_t) i].r.contains(e.position) && (! hits[(size_t) i].inList || listR().contains(e.position))) { auto fn = hits[(size_t) i].fn; if (fn) fn(); return; }
        grabKeyboardFocus();
    }
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { if (R(383, midTop, 454, 662 - midTop).contains(e.position)) { scroll2 = juce::jlimit(0.f, juce::jmax(0.f, midH - (662 - midTop)), scroll2 - w.deltaY * 220.f); repaint(); return; } if (listR().contains(e.position)) { scroll = juce::jlimit(0.f, juce::jmax(0.f, contentH - listR().getHeight()), scroll - w.deltaY * 220.f); repaint(); } }
};
