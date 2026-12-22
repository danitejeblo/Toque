#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// L'element viu de Veu: la cadena com un collaret de nodes; cada node s'il·lumina quan treballa
class ChainView : public juce::Component
{
public:
    ChainView (VeuProcessor& p, champin::Palette pal) : proc (p), pal (pal) {}
    std::function<void (int)> onPick;
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent& e) override { int h = hit (e.position); if (h != hover) { hover = h; repaint(); } }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    int selected = -1;
    float wave[96] {}; int wpos = 0;
private:
    int hit (juce::Point<float>) const;
    juce::Point<float> nodePos (int i) const;
    VeuProcessor& proc; champin::Palette pal; int hover = -1;
};

class VeuEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VeuEditor (VeuProcessor&);
    ~VeuEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void showDetail (int m) { module = m; showMore = true; buildDetail (m); refreshTexts(); resized(); repaint(); }
private:
    void timerCallback() override;
    void setLanguage (champin::Lang);
    void refreshTexts();
    void buildDetail (int module);
    void fillPresetMenu();

    VeuProcessor& proc;
    champin::Palette pal = champin::palettes::veu();
    champin::Look look { pal };
    champin::Header header { "veu", pal };
    ChainView chain { proc, pal };
    juce::TextButton listenBtn, moreBtn;
    juce::String listenStatus;
    juce::Slider macro[4], outGain;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> macroAtt[4], outAtt;
    juce::OwnedArray<juce::TextButton> moduleChips;
    juce::OwnedArray<juce::Component> detail;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sAtt;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> bAtt;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> cAtt;
    std::vector<juce::String> detailLabels;
    bool showMore = false; int module = veu::mComp;
    float inDb = -90, outDb = -90;
    juce::TooltipWindow tips { this, 600 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VeuEditor)
};
