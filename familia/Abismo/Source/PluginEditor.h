#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "ChampinLook.h"
#include "PluginProcessor.h"

// -----------------------------------------------------------------------------
class AbismoLookAndFeel : public champin::Look
{
public:
    AbismoLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;

    juce::Label* createSliderTextBox (juce::Slider&) override;
};

// -----------------------------------------------------------------------------
// El "horizonte": disco negro con anillo de acreción que reacciona al sonido
class HorizonView : public juce::Component, private juce::Timer
{
public:
    explicit HorizonView (AbismoProcessor&);
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    AbismoProcessor& proc;
    float level = 0.0f, rot = 0.0f;
};

// -----------------------------------------------------------------------------
struct Knob
{
    juce::Slider slider;
    juce::Label  label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

class AbismoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit AbismoEditor (AbismoProcessor&);
    ~AbismoEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void setupKnob (Knob&, const juce::String& paramId, const juce::String& title, bool big, bool bipolar = false);

    AbismoProcessor& proc;
    AbismoLookAndFeel lnf;

    HorizonView horizon;

    Knob gravity, size, feedback, mix;
    Knob predelay, modDepth, modRate, lowCut, highCut, width, marea, output;
    juce::ComboBox period;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> periodAtt;
    int shownLang = -1;
    int language() const;
    void refreshTexts();
    void timerCallback() override;

    juce::ToggleButton freeze { "INFINITO" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> freezeAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AbismoEditor)
};
