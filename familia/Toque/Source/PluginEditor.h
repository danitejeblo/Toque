#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ChampinLook.h"

namespace toque
{
juce::Colour moduleColour (int m);

class ToqueLookAndFeel : public champin::Look
{
public:
    ToqueLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getLabelFont (juce::Label&) override;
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
    struct Card  { juce::Rectangle<int> r; toque::TextId title, help; int colour; };
    struct KnobL { juce::Slider* s; toque::TextId label; };

    void timerCallback() override;
    void applyLanguage();
    juce::Slider& knob (juce::Slider&, const char* paramId, int colour, toque::TextId label, toque::TextId help);
    void combo (juce::ComboBox&, const char* paramId, int numItems);

    ToqueProcessor& proc;
    toque::ToqueLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 400 };

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    juce::Slider attackK, sustainK, nailK, squeezeK, heatK, shineK, sympK, spaceK, breathK, duendeK, outK, journeyS;
    juce::ComboBox eraBox, toqueBox, roomABox, roomBBox, langBox, presetBox;
    juce::TextButton langBtn[3];

    std::vector<Card> cards;
    std::vector<KnobL> knobLabels;
    std::vector<std::pair<juce::Slider*, toque::TextId>> tips;
    std::vector<std::unique_ptr<SliderAtt>> sliderAtts;
    std::vector<std::unique_ptr<ComboAtt>> comboAtts;

    float gr = 0.0f, duck = 0.0f, sympGlow = 0.0f;
    int lang = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ToqueEditor)
};
