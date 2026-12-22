#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "GenetStrings.h"
#include "../../ChampinShared/ChampinLook.h"
#include <map>

namespace genet
{
// colors de la família ChampinAudio (paleta de Genet: menta, verd bosc i coral)
namespace col
{
    const juce::Colour bg      { 0xffddf2e4 };
    const juce::Colour panel   { 0xffeef8f1 };
    const juce::Colour line    { 0x2a0f3322 };
    const juce::Colour amber   { 0xffe2683c };   // la corba de guany (coral)
    const juce::Colour leather { 0xff1c7a4a };   // verd de Genet
    const juce::Colour cream   { 0xff0f3322 };   // tinta
    const juce::Colour dim     { 0x9e0f3322 };
    const juce::Colour breath  { 0xff3d7fc2 };
    const juce::Colour sib     { 0xffc79a00 };
    const juce::Colour sil     { 0x260f3322 };
    const juce::Colour voice   { 0x8c0f3322 };
}

class GenetLookAndFeel : public champin::Look
{
public:
    GenetLookAndFeel();
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool hl, bool down) override;
};

// Vista del timeline: passat i futur al voltant del capçal, i edició de la corba
class TimelineView : public juce::Component
{
public:
    explicit TimelineView (GenetProcessor& p) : proc (p) { setRepaintsOnMouseActivity (true); }
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hoverF = -1; repaint(); }
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    int lang = 0;

private:
    double frameAtX (float x) const { return viewStart + (x - lvArea.getX()) / std::max (1.f, lvArea.getWidth()) * span; }
    float xAtFrame (double f) const { return lvArea.getX() + (float) ((f - viewStart) / span) * lvArea.getWidth(); }
    float gainToY (float db) const;
    float yToGain (float y) const;
    float baseGain (int f) const;
    bool phraseAt (int f, int& lo, int& hi) const;
    void touchEdit (int f, float db);
    void finishRecord();
    void interacted() { lastInteractMs = juce::Time::getMillisecondCounter(); }

    GenetProcessor& proc;
    juce::Rectangle<float> lvArea, gainArea;
    double viewStart = 0; double span = 800; bool viewInit = false;
    juce::uint32 lastInteractMs = 0;

    enum Drag { none, draw, erase, pan } drag = none;
    int lastF = -1; float lastDb = 0;
    double panStartView = 0; float panStartX = 0;
    std::map<int, float> record;
    int wheelLo = -1, wheelHi = -1; juce::uint32 wheelMs = 0; float wheelAcc = 0;
    int hoverF = -1; float hoverY = 0;
};

struct Knob
{
    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    const Tr* name = nullptr;
};
} // namespace genet

class GenetEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit GenetEditor (GenetProcessor&);
    ~GenetEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void retranslate();
    void setupKnob (genet::Knob&, const char* id, const genet::Tr& name);

    GenetProcessor& proc;
    genet::GenetLookAndFeel lnf;
    champin::Header header { "genet", champin::palettes::genet() };
    genet::TimelineView timeline;
    juce::Label status, gainReadout, sibReadout;
    juce::ComboBox modeBox;
    juce::ToggleButton autoBtn;
    juce::TextButton forgetBtn, undoBtn, clearEditsBtn;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoAtt;
    std::array<genet::Knob, 9> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GenetEditor)
};
