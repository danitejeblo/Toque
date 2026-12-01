#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

namespace toque
{
juce::Colour techColour (int t);

class ToqueLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ToqueLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getLabelFont (juce::Label&) override;
};

class Timeline : public juce::Component
{
public:
    explicit Timeline (ToqueProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    int lang = 0;
private:
    ToqueProcessor& proc;
};
} // namespace toque

class ToqueEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ToqueEditor (ToqueProcessor&);
    ~ToqueEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void applyLanguage();
    void setupKnob (juce::Slider&);

    ToqueProcessor& proc;
    toque::ToqueLookAndFeel lnf;
    toque::Timeline timeline;
    juce::TooltipWindow tooltips { this, 500 };

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::array<std::array<juce::Slider, toque::NumLaneParams>, toque::NumTechniques> laneKnobs;
    juce::Slider sensKnob, roomKnob, mixKnob, outKnob;
    juce::ComboBox listenBox, langBox, presetBox;
    std::array<juce::Label, toque::NumTechniques> techLabels;
    std::vector<std::unique_ptr<SliderAtt>> sliderAtts;
    std::unique_ptr<ComboAtt> listenAtt, langAtt;

    std::array<float, toque::NumTechniques> ledLevel {};
    int lang = -1;
    int lastDecisionCount = 0;
    float flash = 0.0f;
    int flashTech = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ToqueEditor)
};
