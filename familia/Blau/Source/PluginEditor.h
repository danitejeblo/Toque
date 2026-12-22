#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// la cadena en petit: onze pedals, encesos o apagats. Clic = obre aquell pedal a «Més»
class ChainStrip : public juce::Component, public juce::SettableTooltipClient
{
public:
    ChainStrip (BlauProcessor& p, champin::Palette pal) : proc (p), pal (pal) {}
    std::function<void (int)> onOpen;
    int selected = -1;   // pedal obert a «Més»
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    juce::Rectangle<float> cell (int i) const;
    BlauProcessor& proc; champin::Palette pal;
};

class BlauEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BlauEditor (BlauProcessor&);
    ~BlauEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void openModule (int m) { selModule = m; showMore = true; buildDetail(); refreshTexts(); resized(); repaint(); }
private:
    void timerCallback() override;
    void refreshTexts();
    void syncPreset();
    void buildDetail();
    void stepGuitarist (int d);
    int who() const { return blau::presets()[(size_t) proc.getCurrentProgram()].who; }

    BlauProcessor& proc;
    champin::Palette pal = champin::palettes::blau();
    champin::Look look { pal };
    champin::Header header { "blau", pal };
    juce::TextButton prevBtn { juce::String::fromUTF8 ("‹") }, nextBtn { juce::String::fromUTF8 ("›") }, moreBtn, powerBtn;
    juce::ComboBox whoBox;
    juce::OwnedArray<juce::TextButton> variantBtn;
    ChainStrip chain { proc, pal };
    juce::Slider macroK[3], volume;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> macroAtt[3], volumeAtt;
    juce::OwnedArray<juce::Component> detail; std::vector<juce::String> detailLabels;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sAtt;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> cAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerAtt;
    bool showMore = false, modified = false; int selModule = blau::mAmp, shownPreset = -1, tick = 0;
    float inDb = -100, outDb = -100;
    juce::TooltipWindow tips { this, 600 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlauEditor)
};
