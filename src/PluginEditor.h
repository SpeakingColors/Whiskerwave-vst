#pragma once
#include "Ui.h"
#include "Layout.h"
#include <catui/CatLookAndFeel.h>
#include "FilterInfo.h"
#include <map>

// The real window: the approved mockup, drawn natively from the layout read out of the mockup itself (src/Layout.h).
class WhiskerwaveEditor : public juce::AudioProcessorEditor, private juce::Timer, private juce::ChangeListener
{
public:
    explicit WhiskerwaveEditor(WhiskerwaveProcessor&);
    ~WhiskerwaveEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    struct Stage; struct Widget; struct FxPage; struct MatrixPage; struct PresetBrowser; struct RollPanel; struct SeqPanel; struct WavePage; struct Keyboard; struct Overlay; struct ShapeEdit;
    void mouseDoubleClick(const juce::MouseEvent&) override; bool keyPressed(const juce::KeyPress&) override; bool keyStateChanged(bool isKeyDown) override;
    void focusLost(FocusChangeType) override { for (int c = 0; c < 128; ++c) if (qDown[c] >= 0) { proc.noteFromUi(qDown[c], 0, false); qDown[c] = -1; } } // no stuck notes when the window loses focus
    int qOct = 4; float qVel = .8f; int qDown[128]; // computer keys as a keyboard, same map as the mockup: A W S E D F T G Y H U J K O L P ; '
    int shapeVer = 0, varSig = -1, onSig = -1, histTick = 0; float cutLast[6] = { -1, -1, -1, -1, -1, -1 }; void cutAuto(bool apply); // HP and LP cut of filters 1 to 3
    bool varOn(int var, int grp) const; // is this variant of a panel showing right now (see Ctl::var in Layout.h)
    // Zoom: one panel (or a quarter of a page) fills the window
    juce::Rectangle<float> zoomR; int zoomI = 0; std::unique_ptr<juce::Component> zoomBar; std::vector<std::pair<juce::String, juce::Rectangle<float>>> zoomList() const; void zoomTo(int i); void zoomOut(); void zoomAt(juce::Point<float> stagePos);
    void setTheme(const juce::String& id); void defaultSize(); void showGuide(); void showShapeEditor(const juce::String& key); void historyMenu(juce::Component* at); void loadIntoOsc(int o, const juce::Array<juce::File>& fs, bool choice); void soundFontMenu(int o, const juce::File& f); void engOn(int o, int eng);
    void settingsMenu(juce::Component* at); void shapesMenu(juce::Component* at, const juce::String& key);
    void sampleMenu(juce::Component* at, int osc); void sampleOp(int osc, const juce::String& op); void showSampleEditor(int osc); // sample right-click menu and editor (SampleEdit.h)
    int envMode() const;
    WhiskerwaveProcessor& proc;
    int page = 0, oscSel[3] = {0, 0, 0}, envSel = 1, padSel = 0, fSel = 1; bool fLink = false, matrixList = true; // fSel: filter edited in the FILTER module; fLink: ALL moves all three filters; matrixList: Matrix page shows route rows (else the grid)
    juce::String dragSrc; juce::Point<float> dragPos; // a modulation source being dragged onto a knob
    void dragMove(const juce::String& src, juce::Point<float> stagePos); void dragEnd(juce::Point<float> stagePos);
    void addRoute(const juce::String& src, const juce::String& dest, double amt = .5);
    int useCount(const juce::String& src) const;
    juce::PopupMenu destMenu(juce::StringArray& fxIds, int onlyRow = -1) const; static int rowOf(const juce::String& destKey);
    juce::String destName(const juce::String& d) const;
    const std::vector<float>& filterResp(int type, double cut, double res, double sh, int w); const std::vector<float>& filterRespFull(int fi, int w);
    void setPage(int p); void rebindAll(); void action(int id, int grp);
    juce::String keyFor(const char* key, int grp) const;
    int oscOf(int grp) const { return grp >= 1 && grp <= 3 ? (grp - 1) + (oscSel[grp - 1] ? 3 : 0) : 0; }
    void showPresetBrowser();
private:
    void timerCallback() override; void changeListenerCallback(juce::ChangeBroadcaster*) override;
    catui::CatLookAndFeel laf; std::unique_ptr<Stage> stage; juce::TooltipWindow tip { this, 500 };
    juce::ComponentBoundsConstrainer limits; std::map<juce::String, std::vector<float>> respCache;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WhiskerwaveEditor)
};
