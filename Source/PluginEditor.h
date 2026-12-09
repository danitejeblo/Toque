// ChampinAudio Traca - interfaz
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "Strings.h"

namespace traca
{
namespace col
{
    const juce::Colour bg      { 0xff0e0e10 };
    const juce::Colour panel   { 0xff17171b };
    const juce::Colour line    { 0xff2a2a31 };
    const juce::Colour text    { 0xffe9e6df };
    const juce::Colour dim     { 0xff8a8790 };
    const juce::Colour gold    { 0xffe8c26a }; // cava
    const juce::Colour coral   { 0xffef6f5a }; // traca
    const juce::Colour zoneChar  { 0xff7b5cd6 };
    const juce::Colour zoneChord { 0xffe8c26a };
    const juce::Colour zonePhr   { 0xffef6f5a };
    const juce::Colour zoneDir   { 0xff4fb3a5 };
}

class TracaLook : public juce::LookAndFeel_V4
{
public:
    TracaLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
};
}

class TracaEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TracaEditor (TracaProcessor&);
    ~TracaEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void refreshTexts();
    void drawPads (juce::Graphics&);
    void drawPhrase (juce::Graphics&);
    void drawKeyboard (juce::Graphics&);
    juce::Rectangle<int> padRect (int i) const;

    TracaProcessor& proc;
    traca::TracaLook look;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;

    juce::Slider macro[4], swing, volume;
    juce::Label macroLabel[4], swingLabel, volumeLabel;
    std::unique_ptr<SA> macroAtt[4], swingAtt, volumeAtt;

    juce::ComboBox presetBox, styleBox, langBox;
    std::unique_ptr<CA> styleAtt;
    juce::Label presetLabel, styleLabel;

    juce::TextButton energyBtn[4], latchBtn;
    juce::ToggleButton keysToggle;
    std::unique_ptr<BA> keysAtt;

    juce::Rectangle<int> padArea, phraseArea, keyArea, chordArea;
    int lastProgramChange = -1, lang = 0;
};
